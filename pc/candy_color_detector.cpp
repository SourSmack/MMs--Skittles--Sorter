/* Camera program ( PC ): recognises the colour of a candy and sends its name to the sorter ( ESP32 ) over USB.
 *
 *     candy_color_detector [camera] [ESP32 port]
 *
 * Needed only when main/config/HardwareConfig.hpp has COLOR_SENSOR = ColorSensor::camera.
 *
 * Defaults: /dev/video0 and /dev/ttyUSB0. The 'q' key in the preview window ends the program. */
#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>
#include <vector>

#include <fcntl.h>

#include <termios.h>
#include <unistd.h>
#include <cstdio>



//#include <x86intrin.h> // Required on x86/x64 processors

struct string_int_t 
{
    std::string color;
    int mask_idx ;
};

/* Smallest part of the picture a colour has to cover, below it the result is "unknown" ( noise, empty chamber ). */
constexpr double MIN_COLOR_FRACTION = 0.01;

/* Square with the candy only ( x, y, width, height in pixels of a 640x480 frame ). The colour is
 * measured only here, without the lamp and the walls of the chamber. The "Camera preview" window shows
 * it in green. */
const cv::Rect CANDY_ROI { 260, 200, 110, 110 };

string_int_t  getColorName(const std::vector<int> &tab, int min_pixels) ;

/* Receives the console output of the ESP32 ( logs, bootloader, panic ) and prints it line by line. */
void printEspOutput(int fd, std::string &pending) ;

int main(int argc, char **argv)
{
    const std::string camera_path = argc > 1 ? argv[1] : "/dev/video0";
    const std::string esp_port    = argc > 2 ? argv[2] : "/dev/ttyUSB0";

    cv::VideoCapture cap(camera_path, cv::CAP_V4L2);
    if (!cap.isOpened())
    {
        std::cerr << "Could not open the camera " << camera_path << std::endl;
        return -1;
    }

    cv::namedWindow("Camera preview", cv::WINDOW_AUTOSIZE);

    cv::Mat frame , hsv_frame, color_mask;

    std::vector<int> colors_occurrence(6) ; 

    cv::Scalar colors_scope[6][2] =  {
    // [0] Red (the hue of red wraps around at 180/0, this is the main, upper range)
    {cv::Scalar(165, 100, 100), cv::Scalar(180, 255, 255)}, 
    // [1] Orange
    {cv::Scalar(5, 150, 150),   cv::Scalar(15, 255, 255)},  
    // [2] Yellow
    {cv::Scalar(20, 120, 120),  cv::Scalar(32, 255, 255)},  
    // [3] Green
    {cv::Scalar(35, 80, 60),    cv::Scalar(85, 255, 255)},  
    // [4] Blue
    {cv::Scalar(90, 100, 60),   cv::Scalar(130, 255, 255)}, 
    // [5] Brown (hue from red to orange, low brightness)
    {cv::Scalar(0, 70, 40),     cv::Scalar(18, 255, 120)}   

    };

    /* ESP32 of the sorter: the camera's UART ( GPIO1/3 ) is connected to USB through a CP2102 bridge. */
    int  fd = open(esp_port.c_str() ,O_RDWR);
    if (fd == -1 ) std::cerr << "Failed to connect to ESP32 on " << esp_port << std::endl;

    struct termios tty;
    if (tcgetattr(fd, &tty) != 0) {
        perror("Could not read the port settings (tcgetattr)");
        close(fd);
        return -1;
    }

    // Baud rate (115200 bps)
    cfsetospeed(&tty, B115200); // Output speed
    cfsetispeed(&tty, B115200); // Input speed

    // Frame format (8N1)
    tty.c_cflag &= ~PARENB; // No parity bit
    tty.c_cflag &= ~CSTOPB; // 1 stop bit (instead of 2)
    tty.c_cflag &= ~CSIZE;  // Clears the current data size
    tty.c_cflag |= CS8;     // 8 data bits in a frame

    // Additional hardware flags
    tty.c_cflag &= ~CRTSCTS;       // No hardware flow control (RTS/CTS)
    tty.c_cflag |= CREAD | CLOCAL; // Receiver on (CREAD), modem signals ignored (CLOCAL)

    // Raw mode: the operating system does not change the transferred bytes
    tty.c_lflag &= ~( ECHO | ECHOE | ISIG); // No echo, no signal characters
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);         // No software flow control (XON/XOFF)
    tty.c_iflag &= ~(IGNBRK|BRKINT|PARMRK|ISTRIP|INLCR|IGNCR|ICRNL); // Special characters unchanged on input
    tty.c_oflag &= ~OPOST;                          // Special characters unchanged on output

    /* Non-canonical, non-blocking reads: read() returns at once with the received bytes ( also 0 ). */
    tty.c_lflag &= ~ICANON;
    tty.c_cc[VMIN]  = 0;
    tty.c_cc[VTIME] = 0;



    // Applies the new settings at once (TCSANOW)
    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        perror("Could not write the port settings (tcsetattr)");
        close(fd);
        return -1;
    }

    std::string esp_pending;   // incomplete line from the ESP32
    std::string last_color;    // a colour is printed only when it changes

    cv::Mat colors_masks[6];
    while (true)
    {


        cap >> frame;
        if (frame.empty()) { std::cerr << "Empty frame from the camera" << std::endl; continue; }

        /* Only the square with the candy, cut to the size of the frame. */
        const cv::Rect roi = CANDY_ROI & cv::Rect(0, 0, frame.cols, frame.rows);
        cv::Mat candy = frame(roi);
        cv::cvtColor(candy, hsv_frame, cv::COLOR_BGR2HSV) ;





        for (int i = 0 ; i < 6 ; i++)
        {
            cv::inRange(hsv_frame , colors_scope[i][0] , colors_scope[i][1] , color_mask);
            colors_occurrence[i] = cv::countNonZero(color_mask);
            colors_masks[i] = color_mask;
        }



        const int min_pixels = static_cast<int>(candy.total() * MIN_COLOR_FRACTION);
        const auto& [color , mask_idx] = getColorName(colors_occurrence, min_pixels);
        /* No colour: an empty mask with the text "unknown". */
        cv::Mat unknown_mask = cv::Mat::zeros(hsv_frame.size(), CV_8UC1);
        cv::Mat& dominant_color_mask = mask_idx >= 0 ? colors_masks[mask_idx] : unknown_mask;
        const std::string payload = color + '\n';
        auto written_bytes =  write(fd , payload.data() , payload.length() ) ;
        if (written_bytes < 0 )
            std::cout << "Could not send the colour to the ESP32" << std::endl;
        else if (color != last_color)
        {
            std::cout << "[PC ] colour -> " << color << std::endl;
            last_color = color;
        }

        printEspOutput(fd, esp_pending);

        cv::putText(
            dominant_color_mask,           // Image to draw on
            color,              // Text to show (std::string)
            cv::Point(5, 25),          // Position (X, Y) where the text starts
            cv::FONT_HERSHEY_SIMPLEX,  // Font (built into OpenCV)
            0.7,                       // Scale of the text
            cv::Scalar(55, 255, 0),     // Brightness of the text (first value, the mask has one channel)
            2                          // Thickness of the lines (in pixels)
        );
        cv::imshow("Colour mask",   dominant_color_mask) ;

        /* The whole frame with the square marked, for setting CANDY_ROI. */
        cv::Mat preview = frame.clone();
        cv::rectangle(preview, roi, cv::Scalar(0, 255, 0), 2);
        cv::putText(preview, color, roi.tl() + cv::Point(0, -6), cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 255, 0), 2);
        cv::imshow("Camera preview", preview) ;



        char c = (char)cv::waitKey(1);
        if (c =='q') break;
    }

}



string_int_t getColorName(const std::vector<int>  &tab, int min_pixels) {

    /* Starts from the threshold and "no colour", so a picture without colours gives "unknown". */
    int max = min_pixels - 1;
    int idx = -1;
    for (int i = 0 ; i< 6 ; i ++)
    {
        if (tab[i] > max) 
        {
            max = tab[i];
            idx = i ;
        }
    }

    switch (idx) 
    {
        case 0 : 
            return string_int_t{"red", 0} ;

        case 1 : 
            return string_int_t{"orange", 1 } ;

        case 2 : 
            return string_int_t{"yellow", 2 } ;

        case 3 : 
            return string_int_t{"green", 3 } ;
        case 4 : 
            return string_int_t{"blue", 4 } ;;
;
        case 5 :
            return string_int_t{"Brown ",5} ;

        default:
            return string_int_t{"unknown", -1 };
    }


    return string_int_t{"unknown", -1 };
}


void printEspOutput(int fd, std::string &pending)
{
    static const bool colored = isatty(STDOUT_FILENO);
    char buff[256];
    ssize_t n;
    while ((n = read(fd, buff, sizeof(buff))) > 0)
        pending.append(buff, static_cast<size_t>(n));

    size_t end;
    while ((end = pending.find('\n')) != std::string::npos)
    {
        std::string line = pending.substr(0, end);
        pending.erase(0, end + 1);

        /* Lines from the ESP32 end with "\r\n". Lines with ANSI colours of their own ( ESP-IDF logs ) keep them. */
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        const char *paint = "";
        if (colored && line.find("\033[") == std::string::npos)
        {
            if (line.rfind("E (", 0) == 0 || line.find("Guru Meditation") != std::string::npos
                || line.find("abort()") != std::string::npos || line.rfind("Backtrace", 0) == 0)
                paint = "\033[31m";                         // errors: red
            else if (line.rfind("W (", 0) == 0)
                paint = "\033[33m";                         // warnings: yellow
            else if (line.rfind("I (", 0) == 0)
                paint = "\033[32m";                         // information: green
            else if (line.rfind("rst:", 0) == 0 || line.rfind("ets ", 0) == 0)
                paint = "\033[36m";                         // restart of the board: cyan
        }
        std::cout << "[ESP] " << paint << line << (colored && *paint ? "\033[0m" : "") << std::endl;
    }

    /* A long part without an end of line is printed as it is, so the buffer stays small. */
    if (pending.size() > 512)
    {
        std::cout << "[ESP] " << pending << std::endl;
        pending.clear();
    }
}

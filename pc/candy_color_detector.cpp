/* Program kamery ( PC ): rozpoznaje kolor cukierka i wysyła jego nazwę do sortera ( ESP32 ) przez USB.
 *
 *     candy_color_detector [kamera] [port ESP32]
 *
 * Potrzebny tylko, gdy w main/HardwareConfig.hpp jest COLOR_SENSOR = ColorSensor::camera.
 *
 * Domyślnie /dev/video0 i /dev/ttyUSB0. Klawisz 'q' w oknie podglądu kończy program. */
#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>
#include <vector>

#include <fcntl.h>

#include <termios.h>
#include <unistd.h>
#include <cstdio>



//#include <x86intrin.h> // Wymagane dla procesorów x86/x64

struct string_int_t 
{
    std::string color;
    int mask_idx ;
};

/* Kolor musi zajmować co najmniej tyle klatki, inaczej to "unknown" ( szum, pusty podajnik ). */
constexpr double MIN_COLOR_FRACTION = 0.01;

/* Kwadrat z samym cukierkiem ( x, y, szerokość, wysokość w pikselach klatki 640x480 ) - kolor
 * liczony tylko tutaj, bez lampy i ścian komory. Okno "Podglad kamerki" pokazuje go na zielono. */
const cv::Rect CANDY_ROI { 260, 280, 110, 110 };

string_int_t  getColorName(const std::vector<int> &tab, int min_pixels) ;

/* Odbiera to, co ESP wypisał na konsolę ( logi, bootloader, panic ) i wypisuje całe linie. */
void printEspOutput(int fd, std::string &pending) ;

int main(int argc, char **argv)
{
    const std::string camera_path = argc > 1 ? argv[1] : "/dev/video0";
    const std::string esp_port    = argc > 2 ? argv[2] : "/dev/ttyUSB0";

    cv::VideoCapture cap(camera_path, cv::CAP_V4L2);
    if (!cap.isOpened())
    {
        std::cerr << "Nie można otworzyć kamerki " << camera_path << std::endl;
        return -1;
    }

    cv::namedWindow("Podglad kamerki", cv::WINDOW_AUTOSIZE);

    cv::Mat frame , hsv_frame, color_mask;

    std::vector<int> colors_occurrence(6) ; 

    cv::Scalar colors_scope[6][2] =  {
    // [0] Czerwony (Uwaga: Czerwień przechodzi przez próg 180/0, to jest główny zakres wyższy)
    {cv::Scalar(165, 100, 100), cv::Scalar(180, 255, 255)}, 
    // [1] Pomarańczowy
    {cv::Scalar(5, 150, 150),   cv::Scalar(15, 255, 255)},  
    // [2] Żółty
    {cv::Scalar(20, 120, 120),  cv::Scalar(32, 255, 255)},  
    // [3] Zielony
    {cv::Scalar(35, 80, 60),    cv::Scalar(85, 255, 255)},  
    // [4] Niebieski
    {cv::Scalar(90, 100, 60),   cv::Scalar(130, 255, 255)}, 
    // [5] Brązowy (Niski odcień pomarańczowego/żółtego z niską jasnością i nasyceniem)
    {cv::Scalar(0, 70, 40),     cv::Scalar(18, 255, 120)}   

    };

    /* ESP32 sortera: UART kamery ( GPIO1/3 ) to mostek CP2102 na USB. */
    int  fd = open(esp_port.c_str() ,O_RDWR);
    if (fd == -1 ) std::cerr << "Failed to connect to ESP32 on " << esp_port << std::endl;

    struct termios tty;
    if (tcgetattr(fd, &tty) != 0) {
        perror("Błąd pobierania ustawień portu (tcgetattr)");
        close(fd);
        return -1;
    }

    // 3. Ustawienie Baud Rate (np. 115200 bps)
    cfsetospeed(&tty, B115200); // Prędkość nadawania (Output)
    cfsetispeed(&tty, B115200); // Prędkość odbierania (Input)

    // 4. Konfiguracja struktury ramki (najczęstszy standard: 8N1)
    tty.c_cflag &= ~PARENB; // Wyłącz bit parzystości (No parity)
    tty.c_cflag &= ~CSTOPB; // 1 bit stopu (zamiast 2)
    tty.c_cflag &= ~CSIZE;  // Wyczyść obecną maskę rozmiaru danych
    tty.c_cflag |= CS8;     // 8 bitów danych w ramce

    // Dodatkowe, wymagane flagi sprzętowe
    tty.c_cflag &= ~CRTSCTS;       // Włącz sprzętowe sterowanie przepływem (RTS/CTS)
    tty.c_cflag |= CREAD | CLOCAL; // Włącz odbiornik (CREAD) i ignoruj sygnały modemu (CLOCAL)

    // Tryb "Raw" (surowy) - zapobiega ingerencji systemu operacyjnego w przesyłane bajty
    tty.c_lflag &= ~( ECHO | ECHOE | ISIG); // Tryb niekanoniczny, brak echa
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);         // Wyłącz programowe sterowanie przepływem (XON/XOFF)
    tty.c_iflag &= ~(IGNBRK|BRKINT|PARMRK|ISTRIP|INLCR|IGNCR|ICRNL); // Brak modyfikacji znaków specjalnych na wejściu
    tty.c_oflag &= ~OPOST;                          // Brak modyfikacji znaków specjalnych na wyjściu

    /* Odczyt bez blokowania: read() zwraca od razu to, co przyszło ( także 0 bajtów ). */
    tty.c_lflag &= ~ICANON;
    tty.c_cc[VMIN]  = 0;
    tty.c_cc[VTIME] = 0;



    // 5. Zastosowanie nowych ustawień portu natychmiast (TCSANOW)
    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        perror("Błąd zapisywania ustawień portu (tcsetattr)");
        close(fd);
        return -1;
    }

    std::string esp_pending;   // niepełna linia z ESP
    std::string last_color;    // wypisuj "Wysłano" tylko przy zmianie koloru

    cv::Mat colors_masks[6];
    while (true)
    {


        cap >> frame;
        if (frame.empty()) { std::cerr << "pustak klatka!" << std::endl; continue; }

        /* Tylko kwadrat z cukierkiem ( przycięty do klatki, gdyby wystawał ). */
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
        /* Brak koloru: pokaż pustą maskę z napisem "unknown". */
        cv::Mat unknown_mask = cv::Mat::zeros(hsv_frame.size(), CV_8UC1);
        cv::Mat& dominant_color_mask = mask_idx >= 0 ? colors_masks[mask_idx] : unknown_mask;
        const std::string payload = color + '\n';
        auto written_bytes =  write(fd , payload.data() , payload.length() ) ;
        if (written_bytes < 0 )
            std::cout << "Nie udało sie wyslac bajty na plytke" << std::endl;
        else if (color != last_color)
        {
            std::cout << "[PC ] kolor -> " << color << std::endl;
            last_color = color;
        }

        printEspOutput(fd, esp_pending);

        cv::putText(
            dominant_color_mask,           // Obraz, na którym rysujemy
            color,              // Tekst do wyświetlenia (std::string)
            cv::Point(5, 25),          // Współrzędne (X, Y) początku tekstu
            cv::FONT_HERSHEY_SIMPLEX,  // Rodzaj czcionki (wbudowana w OpenCV)
            0.7,                       // Skala/Rozmiar tekstu
            cv::Scalar(55, 255, 0),     // Kolor tekstu w formacie BGR (tutaj: zielony)
            2                          // Grubość linii tekstu (w pikselach)
        );
        cv::imshow(" kamerki",   dominant_color_mask) ;

        /* Cała klatka z zaznaczonym kwadratem - do ustawienia CANDY_ROI. */
        cv::Mat preview = frame.clone();
        cv::rectangle(preview, roi, cv::Scalar(0, 255, 0), 2);
        cv::putText(preview, color, roi.tl() + cv::Point(0, -6), cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 255, 0), 2);
        cv::imshow("Podglad kamerki", preview) ;



        char c = (char)cv::waitKey(1);
        if (c =='q') break;
    }

}



string_int_t getColorName(const std::vector<int>  &tab, int min_pixels) {

    /* Startujemy od progu i "brak koloru" - inaczej pusta klatka wychodzi jako czerwony ( idx 0 ). */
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

        /* ESP kończy linie "\r\n", logi ESP-IDF mają już własne kolory ANSI - zostawiamy je. */
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        const char *paint = "";
        if (colored && line.find("\033[") == std::string::npos)
        {
            if (line.rfind("E (", 0) == 0 || line.find("Guru Meditation") != std::string::npos
                || line.find("abort()") != std::string::npos || line.rfind("Backtrace", 0) == 0)
                paint = "\033[31m";                         // błędy: czerwony
            else if (line.rfind("W (", 0) == 0)
                paint = "\033[33m";                         // ostrzeżenia: żółty
            else if (line.rfind("I (", 0) == 0)
                paint = "\033[32m";                         // informacje: zielony
            else if (line.rfind("rst:", 0) == 0 || line.rfind("ets ", 0) == 0)
                paint = "\033[36m";                         // restart płytki: cyjan
        }
        std::cout << "[ESP] " << paint << line << (colored && *paint ? "\033[0m" : "") << std::endl;
    }

    /* Długi kawałek bez końca linii ( np. śmieci po przejęciu pinu ) - wypisz, żeby nie rosło. */
    if (pending.size() > 512)
    {
        std::cout << "[ESP] " << pending << std::endl;
        pending.clear();
    }
}

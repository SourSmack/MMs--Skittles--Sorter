#include "Sorter.hpp"
#include "Mission.hpp"
#include "EventGroup.hpp"
#include "Nema.hpp"
#include "ScurvePlanner.hpp"
#include "FastAccelWrapper.hpp"
#include "Transoptor.hpp"
#include "TransoptorStub.hpp"
#include "Camera.hpp"
#include "SynchEsp.hpp"
#include "esp_log.h"

/* Disks engine ( top ). */
#define TOP_STEP_PIN GPIO_NUM_14
#define TOP_DIR_PIN GPIO_NUM_27

/* Slide engine ( bottom , cups ). GPIO12 is a strapping pin: if the ESP doesn't boot with the
 * driver powered, its DIR input pulls the pin high. */
#define BOT_STEP_PIN GPIO_NUM_13
#define BOT_DIR_PIN GPIO_NUM_12

/* The transoptor isn't connected yet - TransoptorStub stands in for it, see SlideSensorType.
 * Its pins must not be 14 / 27 ( disks engine ).
#define PHOTO_PIN GPIO_NUM_27
#define EMITTER_PIN GPIO_NUM_14
*/

/* Cups 60° apart, angles from the slide position after homing ( pointing at red ). */
constexpr CupsLayout cupsLayout {
    .stepsPerRevolution = 200 ,      /* JK42HS34-0404: 1.8° , full step , no gear */
    .cups = {{ { "red" , 0 } , { "orange" , 60 } , { "yellow" , 120 } , { "purple" , 180 } , { "green" , 240 } }} ,
    .unknownDegrees = 300 ,
};

#define UART0_TX GPIO_NUM_1
#define UART0_RX GPIO_NUM_3

//using SlideSensorType = Transoptor< FreeRTOSEventGroup , 1u << 0 >;
using SlideSensorType = TransoptorStub;
using TaskType       = Mission< DefaultMissionPlatformBundle , DefaultMissionBehaviourBundle >;
using EventFlagsType = FreeRTOSEventGroup;
using PlannerType    = ScurvePlanner<moveBlock_t, TaskType>;
using StepperType    = FastAccelWrapper;

/**
 * Behaviour bundle of Nema's task. Only FromMission differs from the default: it has Nema's own
 * bit `plannersQueueFull`.
 */
struct NemaBehaviour : DefaultMissionBehaviourBundle { using FromMission = NemaFromMissionEvent ; } ;
using NemaTaskType   = Mission< DefaultMissionPlatformBundle , NemaBehaviour >;
using EngineType     = Nema<PlannerType, StepperType, NemaTaskType>;

/**
 * Behaviour bundle of the camera's UART. Only FromExecution differs from the default: it has
 * Camera's own bit `inputDetected`.
 */
struct CameraBehaviour : Sync::DefaultBehaviourBundle { using FromExecution = CameraFromExecutionEvent ; } ;
using CameraUart     = Sync::EspUart< CameraMessage , 32 , Sync::DefaultPlatformBundle , CameraBehaviour >;
using CameraType     = Camera< CameraUart >;

using genericSorter = Sorter<
    EventFlagsType,
    TaskType,
    EngineType,
    SlideSensorType,
    EngineType,
    CameraType
>;

/**
 * All peripherals of the sorter. They are created by peripheralsCreation() and must outlive the
 * sorter.
 */
struct UserHardwareConfiguration
{
    etl::optional< EventFlagsType > eventFlags;

    etl::optional< SlideSensorType > slideSensor;
    etl::optional< StepperType > slideStepper;
    etl::optional< PlannerType > slidePlanner;
    etl::optional< EngineType > slideEngine;

    etl::optional< CameraType > disksSensor;
    etl::optional< StepperType > disksStepper;
    etl::optional< PlannerType > disksPlanner;
    etl::optional< EngineType > disksEngine;
};

/**
 * Creates all peripherals and the sorter using them.
 *
 * @param peripherals The peripherals are created here.
 * @param sorter The sorter is created here.
 *
 * @return true if everything was created, false if a peripheral failed.
 */
bool peripheralsCreation( UserHardwareConfiguration &peripherals , etl::optional< genericSorter > &sorter );

/* TEMPORARY hardware test: 1 = only spins the slide engine forever ( FastAccelStepper's own
 * ramp, no planner / Nema / Sorter ), 0 = normal sorter. Remove after the test. */
#define MOTOR_TEST 1

#if MOTOR_TEST
static void motorTest()
{
    static FastAccelStepperEngine engine {};
    engine.init();
    FastAccelStepper *stepper = engine.stepperConnectToPin( BOT_STEP_PIN, DRIVER_MCPWM_PCNT );
    if ( !stepper ){
        ESP_LOGE("MOTOR_TEST", "stepperConnectToPin failed");
        while ( true ) vTaskDelay( pdMS_TO_TICKS(1000) );
    }
    stepper->setDirectionPin( BOT_DIR_PIN );
    stepper->setSpeedInHz( 100 );       /* 100 full steps/s = 0.5 rev/s */
    stepper->setAcceleration( 200 );
    stepper->runForward();
    ESP_LOGI("MOTOR_TEST", "slide engine running forward: step %d dir %d", BOT_STEP_PIN, BOT_DIR_PIN);
    while ( true ) vTaskDelay( pdMS_TO_TICKS(1000) );
}
#endif

extern "C" void app_main(void)
{
#if MOTOR_TEST
    motorTest();
#endif
    static UserHardwareConfiguration peripherals;
    static etl::optional< genericSorter > opt_sorter;

    if ( !peripheralsCreation( peripherals , opt_sorter ) ){
        ESP_LOGE("CONFIG", "Peripherals configuration accured error");
        return;
    }
    auto &sorter = *opt_sorter;

    sorter.startSorting();
    auto status{ sorterErrFlags{} };
    while (true){
        status = sorter.getStatus();
        if ( status == ErrCode::OK || status == ErrCode::busy ){
            continue;
        }

        ESP_LOGE("ERROR", "Peripherals error accured: %u", static_cast<unsigned>(static_cast<uint16_t>(status.rawMask)));
        sorter.stopSorting();
        /*
         whole device reset routine
         either hand reset or automatic routine for reset
         */
        break;
    }

    while (true){
        /* MAIN LOOP SOMEHOW ESCAPED */
        ESP_LOGE("APP_MAIN", "Program somehow run away");
        vTaskDelay( pdMS_TO_TICKS(1000) );
    }
}

bool peripheralsCreation( UserHardwareConfiguration &peripherals , etl::optional< genericSorter > &sorter )
{
    auto& [ eventFlags,
            slideSensor, slideStepper, slidePlanner, slideEngine,
            disksSensor, disksStepper, disksPlanner, disksEngine ] = peripherals;

    /* EventGroup owns its kernel object (static buffer inside) - construct it in place. */
    eventFlags.emplace();

    /* Transoptor: the interrupt holds the address of the sensor and the sensor owns its event group -
     * construct it in place ( slideSensor.emplace( PHOTO_PIN, EMITTER_PIN ) ). The emitter must be
     * on: the sensor signals a blocked beam. */
    slideSensor.emplace();
    if ( !slideSensor->turnOn() )
        return false;

    if ( slideStepper = StepperType::create( BOT_STEP_PIN, BOT_DIR_PIN );
         slideStepper == etl::nullopt )
        return false;

    /* Objects owning a task are non-movable (the task holds `this`) - construct them in place. */
    slidePlanner.emplace();

    slideEngine.emplace( BOT_STEP_PIN, BOT_DIR_PIN, *slidePlanner, *slideStepper );

    /* Camera owns its EspUart (and its task) - construct in place , the arguments go to EspUart. */
    uart_config_t cameraUartCfg {};
    cameraUartCfg.baud_rate  = 115200;
    cameraUartCfg.data_bits  = UART_DATA_8_BITS;
    cameraUartCfg.parity     = UART_PARITY_DISABLE;
    cameraUartCfg.stop_bits  = UART_STOP_BITS_1;
    cameraUartCfg.flow_ctrl  = UART_HW_FLOWCTRL_DISABLE;
    cameraUartCfg.source_clk = UART_SCLK_DEFAULT;
    disksSensor.emplace( cameraUartCfg, UART_NUM_1, UART0_RX, UART0_TX );

    if ( disksStepper = StepperType::create( TOP_STEP_PIN, TOP_DIR_PIN );
         disksStepper == etl::nullopt )
        return false;

    disksPlanner.emplace();

    disksEngine.emplace( TOP_STEP_PIN, TOP_DIR_PIN, *disksPlanner, *disksStepper );

    sorter.emplace( *eventFlags, *slideEngine, *slideSensor, *disksEngine, *disksSensor, cupsLayout );

    return true;
}

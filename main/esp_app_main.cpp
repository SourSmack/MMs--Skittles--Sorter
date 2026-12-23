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
#include "HardwareConfig.hpp"

/* Cups 60° apart, angles from the slide position after homing ( pointing at red ). */
constexpr CupsLayout cupsLayout {
    .stepsPerRevolution = Hardware::STEPS_PER_REV ,
    .cups = {{ { "red" , 0 } , { "orange" , 60 } , { "yellow" , 120 } , { "purple" , 180 } , { "green" , 240 } }} ,
    .unknownDegrees = 300 ,
};

/* 10 holes in each disk, 18° from the chamber to the chute. */
constexpr DisksLayout disksLayout {
    .stepsPerRevolution = Hardware::STEPS_PER_REV ,
    .holes = 10 ,
};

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

/* TEMPORARY hardware test: 1 = only turns the top engine 200 pulses at a time ( FastAccelStepper's own
 * ramp, no planner / Nema / Sorter ), 0 = normal sorter. Remove after the test. */
#define MOTOR_TEST 1

#if MOTOR_TEST
/* Endless run at full step. Low speed = most torque ( a stepper's torque drops as speed rises ). */
static constexpr uint32_t TEST_SPEED { 100 };          /* pulses/s - one turn takes about 2 s */
static constexpr uint32_t TEST_ACCELERATION { 150 };   /* pulses/s² */
static constexpr uint32_t LOG_PERIOD_MS { 1000 };

/* Connects one engine straight through FastAccelStepper ( no planner / Nema / Sorter ). */
static FastAccelStepper *connectEngine( FastAccelStepperEngine &engine, Hardware::StepperPins pins )
{
    /* A floating step pin can crash FastAccelStepper's init ( see FastAccelWrapper.cpp ). */
    gpio_reset_pin( pins.step );
    gpio_set_direction( pins.step , GPIO_MODE_OUTPUT );
    gpio_set_level( pins.step , 0 );
    FastAccelStepper *stepper = engine.stepperConnectToPin( pins.step, Hardware::STEP_GENERATOR );
    if ( !stepper ){
        ESP_LOGE("MOTOR_TEST", "stepperConnectToPin( %d ) failed", pins.step);
        return nullptr;
    }
    stepper->setDirectionPin( pins.dir );
    stepper->setSpeedInHz( TEST_SPEED );
    stepper->setAcceleration( TEST_ACCELERATION );
    return stepper;
}

/* Runs the disks engine ( top ) forward without end, logs the position once per LOG_PERIOD_MS. */
static void motorTest()
{
    static FastAccelStepperEngine engine {};
    engine.init();
    FastAccelStepper *stepper = connectEngine( engine, Hardware::DISKS_ENGINE );
    if ( !stepper ) while ( true ) vTaskDelay( pdMS_TO_TICKS(1000) );

    stepper->runForward();
    while ( true ){
        vTaskDelay( pdMS_TO_TICKS(LOG_PERIOD_MS) );
        ESP_LOGI("MOTOR_TEST", "top ( step %d dir %d ) running: %ld pulses in total",
                 Hardware::DISKS_ENGINE.step, Hardware::DISKS_ENGINE.dir,
                 static_cast<long>(stepper->getCurrentPosition()));
    }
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
     * construct it in place ( slideSensor.emplace( Hardware::SLIDE_PHOTO_PIN,
     * Hardware::SLIDE_EMITTER_PIN ) ). The emitter must be on: the sensor signals a blocked beam. */
    slideSensor.emplace();
    if ( !slideSensor->turnOn() )
        return false;

    if ( slideStepper = StepperType::create( Hardware::SLIDE_ENGINE.step, Hardware::SLIDE_ENGINE.dir, Hardware::STEP_GENERATOR );
         slideStepper == etl::nullopt )
        return false;

    /* Objects owning a task are non-movable (the task holds `this`) - construct them in place. */
    slidePlanner.emplace();

    slideEngine.emplace( Hardware::SLIDE_ENGINE.step, Hardware::SLIDE_ENGINE.dir, *slidePlanner, *slideStepper );

    /* Camera owns its EspUart (and its task) - construct in place , the arguments go to EspUart. */
    disksSensor.emplace( Hardware::cameraUartConfig(), Hardware::CAMERA_UART, Hardware::CAMERA_RX, Hardware::CAMERA_TX );

    if ( disksStepper = StepperType::create( Hardware::DISKS_ENGINE.step, Hardware::DISKS_ENGINE.dir, Hardware::STEP_GENERATOR );
         disksStepper == etl::nullopt )
        return false;

    disksPlanner.emplace();

    disksEngine.emplace( Hardware::DISKS_ENGINE.step, Hardware::DISKS_ENGINE.dir, *disksPlanner, *disksStepper );

    sorter.emplace( *eventFlags, *slideEngine, *slideSensor, *disksEngine, *disksSensor, cupsLayout, disksLayout );

    return true;
}

#include "Mission.hpp"
#include "NemaFromMissionEvent.hpp"      /* custom layout */
#include "TaskConcept.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

class MockFreeRTOS {
public:
    MOCK_METHOD(BaseType_t, xTaskGenericNotify, (TaskHandle_t, UBaseType_t, uint32_t, eNotifyAction, uint32_t*));
    
    MOCK_METHOD(BaseType_t, xTaskCreatePinnedToCore, (TaskFunction_t, const char*, const configSTACK_DEPTH_TYPE, void*, UBaseType_t, TaskHandle_t*, const BaseType_t));
    
    MOCK_METHOD(void, vTaskDelay, (const TickType_t));
    
    MOCK_METHOD(BaseType_t, xTaskGenericNotifyWait, (UBaseType_t, uint32_t, uint32_t, uint32_t*, TickType_t));

    MOCK_METHOD(void , myTaskYield , () );

    MOCK_METHOD(eTaskState, eTaskGetState, (TaskHandle_t));

    MOCK_METHOD(void, vTaskDelete, (TaskHandle_t));
};

MockFreeRTOS* g_freeRTOS = nullptr;
TaskHandle_t g_testTaskHandle = nullptr; 

extern "C" {

BaseType_t __real_xTaskGenericNotify(TaskHandle_t xTaskToNotify, UBaseType_t uxIndexToNotify, uint32_t ulValue, eNotifyAction eAction, uint32_t *pulPreviousNotificationValue);
BaseType_t __real_xTaskCreatePinnedToCore(TaskFunction_t pxTaskCode, const char * const pcName, const configSTACK_DEPTH_TYPE usStackDepth, void * const pvParameters, UBaseType_t uxPriority, TaskHandle_t * const pxCreatedTask, const BaseType_t xCoreID);
void __real_vTaskDelay(const TickType_t xTicksToDelay);
BaseType_t __real_xTaskGenericNotifyWait(UBaseType_t uxIndexToWaitOn, uint32_t ulBitsToClearOnEntry, uint32_t ulBitsToClearOnExit, uint32_t *pulNotificationValue, TickType_t xTicksToWait);
void __real_vPortYield(void);
eTaskState __real_eTaskGetState(TaskHandle_t xTask);
void __real_vTaskDelete(TaskHandle_t xTaskToDelete);

BaseType_t __wrap_xTaskGenericNotify(TaskHandle_t xTaskToNotify, UBaseType_t uxIndexToNotify, uint32_t ulValue, eNotifyAction eAction, uint32_t *pulPreviousNotificationValue) {
    if(g_freeRTOS && xTaskGetCurrentTaskHandle() == g_testTaskHandle) {
        return g_freeRTOS->xTaskGenericNotify(xTaskToNotify, uxIndexToNotify, ulValue, eAction, pulPreviousNotificationValue);
    }
    return __real_xTaskGenericNotify(xTaskToNotify, uxIndexToNotify, ulValue, eAction, pulPreviousNotificationValue);
}

BaseType_t __wrap_xTaskCreatePinnedToCore(TaskFunction_t pxTaskCode, const char * const pcName, const configSTACK_DEPTH_TYPE usStackDepth, void * const pvParameters, UBaseType_t uxPriority, TaskHandle_t * const pxCreatedTask, const BaseType_t xCoreID) {
    if(g_freeRTOS && xTaskGetCurrentTaskHandle() == g_testTaskHandle) {
        return g_freeRTOS->xTaskCreatePinnedToCore(pxTaskCode, pcName, usStackDepth, pvParameters, uxPriority, pxCreatedTask, xCoreID);
    }
    return __real_xTaskCreatePinnedToCore(pxTaskCode, pcName, usStackDepth, pvParameters, uxPriority, pxCreatedTask, xCoreID);
}

void __wrap_vTaskDelay(const TickType_t xTicksToDelay) {
    if(g_freeRTOS && xTaskGetCurrentTaskHandle() == g_testTaskHandle) {
        g_freeRTOS->vTaskDelay(xTicksToDelay);
    } else {
        __real_vTaskDelay(xTicksToDelay);
    }
}

BaseType_t __wrap_xTaskGenericNotifyWait(UBaseType_t uxIndexToWaitOn, uint32_t ulBitsToClearOnEntry, uint32_t ulBitsToClearOnExit, uint32_t *pulNotificationValue, TickType_t xTicksToWait) {
    if(g_freeRTOS && xTaskGetCurrentTaskHandle() == g_testTaskHandle) {
        return g_freeRTOS->xTaskGenericNotifyWait(uxIndexToWaitOn, ulBitsToClearOnEntry, ulBitsToClearOnExit, pulNotificationValue, xTicksToWait);
    }
    return __real_xTaskGenericNotifyWait(uxIndexToWaitOn, ulBitsToClearOnEntry, ulBitsToClearOnExit, pulNotificationValue, xTicksToWait);
}

void __wrap_vPortYield(void) {
    if (g_freeRTOS && xTaskGetCurrentTaskHandle() == g_testTaskHandle) {
        g_freeRTOS->myTaskYield();
        return; 
    }
    __real_vPortYield();
}

eTaskState __wrap_eTaskGetState(TaskHandle_t xTask) {
    if (g_freeRTOS && xTaskGetCurrentTaskHandle() == g_testTaskHandle) {
        return g_freeRTOS->eTaskGetState(xTask);
    }
    return __real_eTaskGetState(xTask);
}

void __wrap_vTaskDelete(TaskHandle_t xTaskToDelete) {
    if (g_freeRTOS && xTaskGetCurrentTaskHandle() == g_testTaskHandle) {
        g_freeRTOS->vTaskDelete(xTaskToDelete);
        return;
    }
    __real_vTaskDelete(xTaskToDelete);
}
}

/* alias - a comma in the type would break the gtest macros */
using DefaultMission = Mission< DefaultMissionPlatformBundle , DefaultMissionBehaviourBundle > ;

void dummyFunction( DefaultMission::Execution &execution , void * arg){
    while ( !execution.stopRequested() ){
        std::cout << "doing something ..." << std::endl ;
    }
    std::cout << "stopRequested() called , exiting dummyFunction" << std::endl ;

}

class FREERTOSTest : public ::testing::Test {
protected:
    MockFreeRTOS rtosMock;
    DefaultMission dummyTask{ dummyFunction, nullptr, 2048, 5 };

    void SetUp() override {
        g_freeRTOS = &rtosMock;
        
        g_testTaskHandle = xTaskGetCurrentTaskHandle(); 
        
        dummyTask.taskHandle = (TaskHandle_t)1;
    }

    void TearDown() override {
        /* Notifications sent with notifySelf() must not reach the next test. */
        ulTaskNotifyValueClear( nullptr , UINT32_MAX ) ;
        xTaskNotifyStateClear( nullptr ) ;
        g_freeRTOS = nullptr;
    }
    /* Sends real events to the task that runs the tests, it plays the execution. */
    static void notifySelf( uint32_t bits ) {
        __real_xTaskGenericNotify( g_testTaskHandle , tskDEFAULT_INDEX_TO_NOTIFY , bits , eSetBits , nullptr ) ;
    }
    void setTaskRunning(bool state) {
        dummyTask.taskRunning = state;
    }
    void setJoinable(bool state) {
        dummyTask.joinable = state;
    }
    bool isJoinable() { return dummyTask.joinable; }
    /* Leaves the Mission as never started, so its destructor doesn't wait for a task. */
    void resetTask() {
        setTaskRunning(false);
        setJoinable(false);
    }
    /* Execution's view of dummyTask (private member - the fixture is a friend of Mission). */
    DefaultMission::Execution &execution() { return dummyTask.execution; }
    EventGroupHandle_t fromExecutionHandle() { return dummyTask.fromExecutionEvents.handle(); }

    /* Execution's mailbox (TCB notification) bit names. */
    static uint32_t stopBits()   { return DefaultMission::fromMissionEvent::stopMission.bits; }
    static uint32_t pauseBits()  { return DefaultMission::fromMissionEvent::pauseMission.bits; }
    static uint32_t resumeBits() { return DefaultMission::fromMissionEvent::resumeMission.bits; }
    /* Mission's mailbox (event group) bit names. */
    static uint32_t finishedBit()   { return DefaultMission::fromExecutionEvent::missionFinished.bits; }
    static uint32_t fromExecutionFreeBits(){ return DefaultMission::fromExecutionEvent::freeEventBits.bits; }

    /* Sets the (private) task handle of any Mission specialization - the fixture is its friend. */
    template< class M > static void setTaskHandle( M &mission , TaskHandle_t handle ) { mission.taskHandle = handle ; }

    /* Raw bits -> typed events (the API takes the layout types, not uint32_t). */
    static DefaultMission::fromMissionEvent toExecution( uint32_t raw )  { return DefaultMission::fromMissionEvent{ raw }; }
    static DefaultMission::fromExecutionEvent toMission( uint32_t raw ) { return DefaultMission::fromExecutionEvent{ raw }; }
};
using  FREERTOS_notify_test = FREERTOSTest ; 
using  FREERTOS_requestStop_test = FREERTOSTest ; 
using  FREERTOS_join_test = FREERTOSTest ; 
using  FREERTOS_start_test = FREERTOSTest ; 
using  FREERTOS_stopRequested_test = FREERTOSTest ; 
using  FREERTOS_waitForMissionEvents_test = FREERTOSTest ;
using  FREERTOS_waitMs_test = FREERTOSTest ;
using  FREERTOS_parentMailbox_test = FREERTOSTest ;

using testing::_; 
using ::testing::Return;
using ::testing::DoAll;
using ::testing::SetArgPointee;

TEST_F(FREERTOS_notify_test, ReturnsTrueWhenNotifySucceeds) {
    EXPECT_CALL(rtosMock, xTaskGenericNotify(testing::_, testing::_, testing::_, eSetBits, testing::_))
        .Times(1)
        .WillOnce(testing::Return(pdPASS)); 

    bool result = dummyTask.notifyExecution(toExecution(0x01));

    EXPECT_TRUE(result);
}


TEST_F(FREERTOS_notify_test, ReturnsFalseWhenNotifyFails) {
    EXPECT_CALL(rtosMock, xTaskGenericNotify(testing::_, testing::_, testing::_, eSetBits, testing::_))
        .Times(1)
        .WillOnce(testing::Return(0)); 

    bool result = dummyTask.notifyExecution(toExecution(0x01));

    EXPECT_FALSE(result);
}
/*
bool Mission<TaskHandle_t>::notify( const uint32_t message )   {
    auto result = xTaskNotify( taskHandle , message , eSetBits ) ;
    if ( result != pdPASS) return false ; 
    return true ;
}*/
TEST_F( FREERTOS_requestStop_test , notifiedSuccess){
    /* Exactly the stop bit of the event union is sent. */
    EXPECT_CALL( rtosMock , xTaskGenericNotify( testing::_, testing::_, stopBits(), eSetBits, testing::_ )).Times(1).WillOnce( testing::Return(pdPASS));
    
    auto result = dummyTask.requestExecutionStop() ; 
    EXPECT_TRUE( result ) ;
}

TEST_F( FREERTOS_requestStop_test , notifiedNOTSuccess){
    EXPECT_CALL( rtosMock , xTaskGenericNotify( testing::_, testing::_, testing::_, eSetBits, testing::_ )).Times(1).WillOnce( testing::Return(pdFAIL));
    
    auto result = dummyTask.requestExecutionStop() ; 
    EXPECT_FALSE( result ) ;
}
/*
bool Mission<TaskHandle_t>::requestStop()  {
    auto result = xTaskNotify( taskHandle , stopBit , eSetBits  ) ;
    if ( result != pdPASS) return false ; 
    return true ;
}*/

TEST_F( FREERTOS_join_test , happyPath){
    setTaskRunning( true ) ;
    setJoinable( true ) ;

    /* join() sends stop to the child... */
    EXPECT_CALL(rtosMock, xTaskGenericNotify(testing::_, testing::_, stopBits(), eSetBits, testing::_))
        .WillOnce(testing::Return( pdPASS )); 

    /* ...and waits for the bit `missionFinished` in the parent's mailbox (the task has already finished). */
    xEventGroupSetBits( fromExecutionHandle() , finishedBit() ) ;

    /* The finished task suspends itself, join() deletes it only then. */
    testing::InSequence seq ;
    EXPECT_CALL( rtosMock , eTaskGetState( (TaskHandle_t)1 ) ).Times( testing::AtLeast( 1 ) ).WillRepeatedly( Return( eSuspended ) ) ;
    EXPECT_CALL( rtosMock , vTaskDelete( (TaskHandle_t)1 ) ).Times( 1 ) ;

    EXPECT_TRUE( dummyTask.join( 0 ) );
    EXPECT_FALSE( isJoinable() ) ;
    /* The task is gone, so nothing may be sent to it any more. */
    EXPECT_FALSE( dummyTask.notifyExecution( toExecution( 0x01 ) ) ) ;

    resetTask() ;
}

TEST_F( FREERTOS_join_test , requestStopFAIL){
    setTaskRunning( true ) ;
    setJoinable( true ) ;

    EXPECT_CALL(rtosMock, xTaskGenericNotify(testing::_, testing::_, testing::_, testing::_, testing::_))
        .WillOnce(testing::Return( pdFAIL )); 

    EXPECT_FALSE( dummyTask.join() );

    resetTask() ;
}

TEST_F( FREERTOS_join_test , neverStartedReturnsImmediately){
    EXPECT_CALL(rtosMock, xTaskGenericNotify(_, _, _, _, _)).Times(0);
    EXPECT_TRUE( dummyTask.join( 0 ) );
}

TEST_F( FREERTOS_join_test , timesOutWithoutFinished){
    /* The task no longer runs (without stop), but `missionFinished` hasn't arrived yet. */
    setJoinable( true ) ;
    EXPECT_CALL(rtosMock, xTaskGenericNotify(_, _, _, _, _)).Times(0);

    EXPECT_FALSE( dummyTask.join( 0 ) );

    resetTask() ;
}
/*
bool Mission<TaskHandle_t>::join(){
    if ( !taskRunning ) return true ;
    if ( !requestStop() ) return false ;
    while ( taskRunning ){ taskYIELD(); }
    return true  ;
}
*/
TEST_F( FREERTOS_start_test, happyPath ){
    /* _trampolineTask must get the pointer to the Mission (this), not to the user's arg. */
    EXPECT_CALL( rtosMock , xTaskCreatePinnedToCore( _  , _ , _ , static_cast<void*>( &dummyTask ) , _ , _ , _))
        .Times(1).WillOnce( testing::Return( pdPASS));
    EXPECT_TRUE( dummyTask.start() ) ;
    /* The flag is set before the task is created, so join() right after start() doesn't miss the task. */
    EXPECT_TRUE( dummyTask.isRunning() ) ;

    resetTask() ; /* the mock doesn't run the task, so the destructor must not wait */
}

TEST_F( FREERTOS_start_test, clearsFinishedFromPreviousRun ){
    xEventGroupSetBits( fromExecutionHandle() , finishedBit() ) ;
    EXPECT_CALL( rtosMock , xTaskCreatePinnedToCore( _  , _ , _ , _ , _ , _ , _)).WillOnce( testing::Return( pdPASS));

    EXPECT_TRUE( dummyTask.start() ) ;
    EXPECT_EQ( xEventGroupGetBits( fromExecutionHandle() ) & finishedBit() , 0u ) ;

    resetTask() ;
}

TEST_F( FREERTOS_start_test, xTaskCreateFAIL ){
    EXPECT_CALL( rtosMock , xTaskCreatePinnedToCore( _  , _ , _ , _ , _ , _ , _)).Times(1).WillOnce( testing::Return( pdFAIL ));
    EXPECT_FALSE( dummyTask.start() ) ;
    EXPECT_FALSE( dummyTask.isRunning() ) ;
    EXPECT_FALSE( isJoinable() ) ;
}

TEST_F( FREERTOS_start_test, nullTaskFunctionFails ){
    DefaultMission emptyTask{ nullptr, nullptr, 2048, 5 };
    EXPECT_CALL( rtosMock , xTaskCreatePinnedToCore( _  , _ , _ , _ , _ , _ , _)).Times(0);
    EXPECT_FALSE( emptyTask.start() ) ;
}

using FREERTOS_event_test = FREERTOSTest ;

TEST_F( FREERTOS_event_test, flagsAreDistinctNonZeroMasks ){
    EXPECT_NE( stopBits() , 0u ) ;
    EXPECT_NE( pauseBits() , 0u ) ;
    EXPECT_NE( resumeBits() , 0u ) ;
    EXPECT_EQ( stopBits() & pauseBits() , 0u ) ;
    EXPECT_EQ( stopBits() & resumeBits() , 0u ) ;
    EXPECT_EQ( pauseBits() & resumeBits() , 0u ) ;
}

TEST_F( FREERTOS_event_test, reservedBitsAreTheLastThree ){
    /* The first 29 bits (freeEventBits) are free for the user, the last 3 belong to Mission. */
    const uint32_t reserved = stopBits() | pauseBits() | resumeBits() ;
    EXPECT_EQ( reserved , ~( ( 1u << 29 ) - 1u ) ) ;
}

TEST_F( FREERTOS_event_test, parentMailboxLayout ){
    /* 23 bits for the child, `missionFinished` right above them, the top 8 bits belong to FreeRTOS. */
    EXPECT_EQ( fromExecutionFreeBits() , ( 1u << 23 ) - 1u ) ;
    EXPECT_EQ( finishedBit() , 1u << 23 ) ;
}

/*-----------------------------------------------------------*/

/* the parent's mailbox (event group) */

TEST_F( FREERTOS_parentMailbox_test, notifyMissionThenWaitForChild ){
    EXPECT_TRUE( execution().notifyMission( toMission( 1u << 3 ) ) ) ;
    EXPECT_TRUE( dummyTask.waitForExecutionEvents( toMission( 1u << 3 ) , 0 ) ) ;
    /* the received bits are cleared */
    EXPECT_FALSE( dummyTask.waitForExecutionEvents( toMission( 1u << 3 ) , 0 ) ) ;
}

TEST_F( FREERTOS_parentMailbox_test, waitForExecutionTimesOutWithoutBits ){
    EXPECT_FALSE( dummyTask.waitForExecutionEvents( toMission( 1u << 2 ) , 0 ) ) ;
}

TEST_F( FREERTOS_parentMailbox_test, takeExecutionEventsReturnsAndClears ){
    execution().notifyMission( toMission( ( 1u << 1 ) | ( 1u << 2 ) ) ) ;
    EXPECT_EQ( dummyTask.takeExecutionEvents().bits , ( 1u << 1 ) | ( 1u << 2 ) ) ;
    EXPECT_EQ( dummyTask.takeExecutionEvents().bits , 0u ) ;
}

TEST_F( FREERTOS_parentMailbox_test, childCantSetReservedBits ){
    /* `missionFinished` and the bits of FreeRTOS are out of the child's reach. */
    EXPECT_FALSE( execution().notifyMission( toMission( finishedBit() ) ) ) ;
    EXPECT_FALSE( execution().notifyMission( toMission( 1u << 30 ) ) ) ;
    EXPECT_EQ( xEventGroupGetBits( fromExecutionHandle() ) , 0u ) ;
    EXPECT_FALSE( dummyTask.waitForExecutionEvents( toMission( finishedBit() ) , 0 ) ) ;
}
/*
bool Mission<TaskHandle_t>::start() {
    auto result  = xTaskCreate( task , "task" , stackSize , arg  , priority , &taskHandle ) ;
    if ( !pdPASS ) return false ; 
    return true; 
} 
*/
/* The result is checked, not which kernel function reads it: the events are really sent to this task. */
TEST_F( FREERTOS_stopRequested_test , noNotificationAvaiable ){
    EXPECT_FALSE( execution().stopRequested() );
}

TEST_F( FREERTOS_stopRequested_test , incorrectSignal ){
    notifySelf( pauseBits() | 0x01 ) ;

    EXPECT_FALSE( execution().stopRequested() );
    /* the other events are still there */
    EXPECT_TRUE( execution().waitForMissionEvents( toExecution( pauseBits() ) , 0 ) );
}
TEST_F( FREERTOS_stopRequested_test , happyPath ){
    notifySelf( stopBits() ) ;

    EXPECT_TRUE( execution().stopRequested() );
    /* reported only once */
    EXPECT_FALSE( execution().stopRequested() );
}
/*
bool Mission<TaskHandle_t>::stopRequested(   ){
    uint32_t result { 0 } ;
    if ( !xTaskNotifyWait( 0 , stopBit ,  &result , 0  )) return false ;
    if ( result & stopBitMask ) return true ;
    return false ;
}
bool Mission<TaskHandle_t>::waitForNotify( const uint32_t waitBitMask , const uint32_t p_delay ){
    uint32_t result { 0 } ;
    auto delay = ( p_delay == MAX_DELAY ) ? (  portMAX_DELAY ) : pdMS_TO_TICKS( p_delay ) ;
    if ( !xTaskNotifyWait( 0 ,  waitBitMask , &result , delay )) return false ;

    if ( result & waitBitMask )  return true ;

    return false  ;

}

void Mission<TaskHandle_t>::waitMs( const uint32_t ms ) {
    vTaskDelay( pdMS_TO_TICKS( ms ) ) ;
}

*/

TEST_F(FREERTOS_waitForMissionEvents_test, returnsFalseOnTimeout) {
    EXPECT_CALL(rtosMock, xTaskGenericNotifyWait(_, _, _, _, _))
        .WillOnce(Return(pdFAIL));

    EXPECT_FALSE( execution().waitForMissionEvents(toExecution(0x01), 1000) );
}

TEST_F(FREERTOS_waitForMissionEvents_test, returnsFalseOnIncorrectBit) {
    uint32_t expectedBit = 0x01;
    uint32_t receivedBit = 0x02;

    EXPECT_CALL(rtosMock, xTaskGenericNotifyWait(_, _, _, _, _))
        .WillOnce(DoAll(
            SetArgPointee<3>(receivedBit), 
            Return(pdPASS)                 
        ));

    EXPECT_FALSE( execution().waitForMissionEvents(toExecution(expectedBit), 1000) );
}

TEST_F(FREERTOS_waitForMissionEvents_test, returnsTrueOnCorrectBit) {
    uint32_t expectedBit = 0x08;
    
    EXPECT_CALL(rtosMock, xTaskGenericNotifyWait(_, _, _, _, _))
        .WillOnce(DoAll(
            SetArgPointee<3>(expectedBit),
            Return(pdPASS)
        ));

    EXPECT_TRUE( execution().waitForMissionEvents(toExecution(expectedBit), 1000) );
}

TEST_F(FREERTOS_waitMs_test, callsVTaskDelayWithCorrectTicks) {
    uint32_t msToWait = 500;
    TickType_t expectedTicks = pdMS_TO_TICKS(msToWait);

    EXPECT_CALL(rtosMock, vTaskDelay(expectedTicks))
        .Times(1);

    dummyTask.waitMS(msToWait);
}


/*-----------------------------------------------------------*/

/* custom event layouts (template parameters) */

namespace {
struct NoStopEvent : BitMaskOperations< NoStopEvent > {
    using BitMaskOperations::BitMaskOperations ;
    static const NoStopEvent other ;
};
inline constexpr NoStopEvent NoStopEvent::other { 1u } ;

struct NoFinishedEvent : BitMaskOperations< NoFinishedEvent > {
    using BitMaskOperations::BitMaskOperations ;
    static const NoFinishedEvent reservedEventBits ;
};
inline constexpr NoFinishedEvent NoFinishedEvent::reservedEventBits { 0xFF000000u } ;

/* `missionFinished` in the bits reserved by FreeRTOS is rejected at compile time. */
struct FinishedInReservedEvent : BitMaskOperations< FinishedInReservedEvent > {
    using BitMaskOperations::BitMaskOperations ;
    static const FinishedInReservedEvent missionFinished , reservedEventBits ;
};
inline constexpr FinishedInReservedEvent FinishedInReservedEvent::missionFinished   { 1u << 24 } ;
inline constexpr FinishedInReservedEvent FinishedInReservedEvent::reservedEventBits { 0xFF000000u } ;

/* Has `stopMission`, but doesn't derive from BitMaskOperations. */
struct NotABitMask {
    uint32_t bits ;
    static const NotABitMask stopMission ;
};
inline constexpr NotABitMask NotABitMask::stopMission { 1u } ;
}

static_assert(  Concept::FromMissionEventLayout< fromMissionEvent > ) ;
static_assert(  Concept::FromMissionEventLayout< NemaFromMissionEvent > ) ;
static_assert(  Concept::FromExecutionEventLayout< fromExecutionEvent > ) ;
static_assert( !Concept::FromMissionEventLayout< uint32_t > ) ;
static_assert( !Concept::FromMissionEventLayout< NoStopEvent > ) ;
static_assert( !Concept::FromExecutionEventLayout< NoFinishedEvent > ) ;
static_assert( !Concept::FromExecutionEventLayout< fromMissionEvent > ) ;
static_assert( !Concept::FromExecutionEventLayout< FinishedInReservedEvent > ) ;
static_assert( !Concept::FromMissionEventLayout< NotABitMask > ) ;

/* The operators of BitMaskOperations are constexpr. */
static_assert( ( fromMissionEvent::pauseMission | fromMissionEvent::resumeMission ).bits == 0xC0000000u ) ;
static_assert( ( fromMissionEvent::pauseMission & fromMissionEvent::resumeMission ) == fromMissionEvent{} ) ;
static_assert( static_cast< bool >( fromMissionEvent::stopMission ) ) ;

TEST_F( FREERTOS_event_test, customLayoutRequestStopSendsItsStopBit ){
    /* Custom layout: `stopMission` in another place than in the default one, Mission takes it from the given type. */
    struct NemaTestBehaviour : DefaultMissionBehaviourBundle { using FromMission = NemaFromMissionEvent ; } ;
    Mission< DefaultMissionPlatformBundle , NemaTestBehaviour > nemaTask{ nullptr , nullptr , 2048 , 5 } ;
    setTaskHandle( nemaTask , (TaskHandle_t)1 ) ;

    EXPECT_CALL( rtosMock , xTaskGenericNotify( _ , _ , NemaFromMissionEvent::stopMission.bits , eSetBits , _ ) ).WillOnce( Return( pdPASS ) ) ;

    EXPECT_TRUE( nemaTask.requestExecutionStop() ) ;
}

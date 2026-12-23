#include "gtest/gtest.h"
#include "RetryPolicy.hpp"

using Policy = Sync::RetryPolicy<>;
using Action = Policy::Action;

/* Failures 1-3: retry, 4: reinstall the driver ( last try ), then: give up. */
TEST( RetryPolicyTest , retriesThreeTimesThenReinstallsThenGivesUp ){
    Policy policy ;
    EXPECT_EQ( policy.onFailure() , Action::retry ) ;
    EXPECT_EQ( policy.onFailure() , Action::retry ) ;
    EXPECT_EQ( policy.onFailure() , Action::retry ) ;
    EXPECT_EQ( policy.onFailure() , Action::reinstall ) ;
    EXPECT_EQ( policy.onFailure() , Action::giveUp ) ;
    EXPECT_EQ( policy.onFailure() , Action::giveUp ) << "No reinstall after giving up" ;
}

/* A successful message between failures starts the count again, the failures are not in a row. */
TEST( RetryPolicyTest , successStartsCountAgain ){
    Policy policy ;
    policy.onFailure() ;
    policy.onFailure() ;
    policy.onFailure() ;
    policy.onSuccess() ;
    EXPECT_EQ( policy.onFailure() , Action::retry ) ;
}

/* Success after a reinstall: the next series may reinstall again. */
TEST( RetryPolicyTest , successAfterReinstallAllowsAnotherReinstall ){
    Policy policy ;
    for ( int i = 0 ; i < 3 ; ++i ) policy.onFailure() ;
    EXPECT_EQ( policy.onFailure() , Action::reinstall ) ;
    policy.onSuccess() ;
    for ( int i = 0 ; i < 3 ; ++i ) EXPECT_EQ( policy.onFailure() , Action::retry ) ;
    EXPECT_EQ( policy.onFailure() , Action::reinstall ) ;
}

/* reset() after giving up ( the owner restarts by hand ) starts everything over. */
TEST( RetryPolicyTest , resetAfterGiveUpStartsOver ){
    Policy policy ;
    for ( int i = 0 ; i < 5 ; ++i ) policy.onFailure() ;
    policy.reset() ;
    EXPECT_EQ( policy.onFailure() , Action::retry ) ;
}

/* Another number of retries as a template parameter. */
TEST( RetryPolicyTest , maxRetriesIsConfigurable ){
    Sync::RetryPolicy< 1 > policy ;
    EXPECT_EQ( policy.onFailure() , Sync::RetryPolicy< 1 >::Action::retry ) ;
    EXPECT_EQ( policy.onFailure() , Sync::RetryPolicy< 1 >::Action::reinstall ) ;
    EXPECT_EQ( policy.onFailure() , Sync::RetryPolicy< 1 >::Action::giveUp ) ;
}

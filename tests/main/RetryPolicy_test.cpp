#include "gtest/gtest.h"
#include "RetryPolicy.hpp"

using Policy = Sync::RetryPolicy<>;
using Action = Policy::Action;

/* Błędy 1-3: ponów, 4: przeinstaluj sterownik ( ostatnia próba ), potem: poddaj się. */
TEST( RetryPolicyTest , retriesThreeTimesThenReinstallsThenGivesUp ){
    Policy policy ;
    EXPECT_EQ( policy.onFailure() , Action::retry ) ;
    EXPECT_EQ( policy.onFailure() , Action::retry ) ;
    EXPECT_EQ( policy.onFailure() , Action::retry ) ;
    EXPECT_EQ( policy.onFailure() , Action::reinstall ) ;
    EXPECT_EQ( policy.onFailure() , Action::giveUp ) ;
    EXPECT_EQ( policy.onFailure() , Action::giveUp ) << "Po poddaniu się bez ponownej instalacji" ;
}

/* Udana wiadomość pomiędzy błędami: licznik od zera, błędy nie są "pod rząd". */
TEST( RetryPolicyTest , successStartsCountAgain ){
    Policy policy ;
    policy.onFailure() ;
    policy.onFailure() ;
    policy.onFailure() ;
    policy.onSuccess() ;
    EXPECT_EQ( policy.onFailure() , Action::retry ) ;
}

/* Sukces po przeinstalowaniu: kolejna seria może znów przeinstalować. */
TEST( RetryPolicyTest , successAfterReinstallAllowsAnotherReinstall ){
    Policy policy ;
    for ( int i = 0 ; i < 3 ; ++i ) policy.onFailure() ;
    EXPECT_EQ( policy.onFailure() , Action::reinstall ) ;
    policy.onSuccess() ;
    for ( int i = 0 ; i < 3 ; ++i ) EXPECT_EQ( policy.onFailure() , Action::retry ) ;
    EXPECT_EQ( policy.onFailure() , Action::reinstall ) ;
}

/* reset() po poddaniu się ( właściciel wznawia ręcznie ) - wszystko od początku. */
TEST( RetryPolicyTest , resetAfterGiveUpStartsOver ){
    Policy policy ;
    for ( int i = 0 ; i < 5 ; ++i ) policy.onFailure() ;
    policy.reset() ;
    EXPECT_EQ( policy.onFailure() , Action::retry ) ;
}

/* Inna liczba ponowień jako parametr szablonu. */
TEST( RetryPolicyTest , maxRetriesIsConfigurable ){
    Sync::RetryPolicy< 1 > policy ;
    EXPECT_EQ( policy.onFailure() , Sync::RetryPolicy< 1 >::Action::retry ) ;
    EXPECT_EQ( policy.onFailure() , Sync::RetryPolicy< 1 >::Action::reinstall ) ;
    EXPECT_EQ( policy.onFailure() , Sync::RetryPolicy< 1 >::Action::giveUp ) ;
}

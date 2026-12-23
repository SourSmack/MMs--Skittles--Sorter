#pragma once

#include <concepts>
#include <cstdint>

/**
 * Event group the Sorter can wait on, see EventGroup.
 */
template < class T >
concept EventGroupConcept = requires(   T EventGroup , const T  ConstEventGroup , 

                                        const uint32_t flagsBits , 
                                        //typename T::GroupType &p_eventGroup ,
                                        const uint32_t idx ,
                                        const uint32_t message , const uint32_t delay ){
    //requires  std::constructible_from< T , EventGroupType , etl::array<  EventGroupMembersType EventGroupType::* , 32 >> ;
    //{ T::create( p_eventGroup,  flagsBits )} -> std::same_as< etl::optional< T >> ;
    
    { EventGroup.waitBits( message , delay ) } -> std::same_as< bool > ;
    { T::MAX_DELAY } -> std::convertible_to< uint32_t > ;
    

};

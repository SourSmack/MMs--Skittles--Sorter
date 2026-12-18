# Run by FetchContent ( PATCH_COMMAND of scurve ) in the source directory of scurve.
#
# scurve.cpp prints debug messages with std::cout. That single reference makes the linker keep
# iostream and the whole locale machinery of libstdc++ ( ~150 KB of flash ). Every std::cout
# statement becomes the empty statement (void)0; so the code around it ( e.g. the body of an if )
# keeps its shape.
#
# The rest of the STL is replaced with ETL: scurve.h includes etl/absolute.h instead of
# iostream and chrono , and std::abs becomes etl::absolute.
#
# Running it again changes nothing.

function( patch_file file )
    set( path "${CMAKE_CURRENT_SOURCE_DIR}/${file}" )
    if( NOT EXISTS "${path}" )
        message( FATAL_ERROR "patch_scurve: ${path} not found" )
    endif()

    file( READ "${path}" source )
    set( patched "${source}" )
    math( EXPR last "${ARGC} - 1" )
    foreach( i RANGE 1 ${last} 2 )
        math( EXPR j "${i} + 1" )
        string( REGEX REPLACE "${ARGV${i}}" "${ARGV${j}}" patched "${patched}" )
    endforeach()

    if( NOT patched STREQUAL source )
        file( WRITE "${path}" "${patched}" )
    endif()
endfunction()

patch_file( scurve.h
    "#include \"iostream\"\n"  "#include \"etl/absolute.h\"\n"
    "#include \"chrono\"\n"    "" )

patch_file( scurve.cpp
    "std::cout[^;]*;"  "(void)0;"
    "std::abs\\("      "etl::absolute(" )

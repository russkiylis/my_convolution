add_library(global STATIC
        src/global.h
        src/synconvconfig.h

        src/dbsparklineconvpacker.h
        src/dbsparklineconvpacker.cpp
    )

target_include_directories(global INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

if(ENABLE_GTEST)
    add_subdirectory(tests)
endif()

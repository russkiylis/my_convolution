find_package(Qt5 5.15 REQUIRED COMPONENTS Gui Qml Quick QuickControls2 DataVisualization Concurrent)

set(viewer_sources
    trackpadorbit.h
    trackpadorbit.cpp
    viewerbackend.h
    viewerbackend.cpp
    viewer.qrc
)
set(viewer_libraries generator Qt5::Gui Qt5::Qml Qt5::Quick Qt5::QuickControls2
                     Qt5::DataVisualization Qt5::Concurrent)
add_executable(generator_viewer MACOSX_BUNDLE main.cpp ${viewer_sources})
set_target_properties(generator_viewer PROPERTIES
    AUTOMOC ON
    AUTORCC ON
    MACOSX_BUNDLE_BUNDLE_NAME "Визуализатор свёрток"
)
target_link_libraries(generator_viewer PRIVATE ${viewer_libraries})

if(ENABLE_GTEST)
    add_executable(generator_viewer_tests tests/viewer_test.cpp ${viewer_sources})
    set_target_properties(generator_viewer_tests PROPERTIES AUTOMOC ON AUTORCC ON)
    target_include_directories(generator_viewer_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(generator_viewer_tests PRIVATE GTest::gtest ${viewer_libraries})

    include(GoogleTest)
    gtest_discover_tests(generator_viewer_tests)
endif()

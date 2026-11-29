file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(PackedArray-cpp STATIC ${SRC_FILES})

target_include_directories(PackedArray-cpp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
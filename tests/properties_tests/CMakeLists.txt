set(TEST_NAME "properties_tests")

find_package(Boost COMPONENTS headers REQUIRED)

add_executable(${TEST_NAME} properties_tests.cpp)
target_link_libraries(${TEST_NAME} Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Test Boost::headers)
include_directories(${TEST_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/src)
set_target_properties(${TEST_NAME} PROPERTIES WIN32_EXECUTABLE OFF)


if (MSVC)
    target_compile_options(${TEST_NAME} PRIVATE /FI"${CMAKE_SOURCE_DIR}/src/common/qt5_msvc_fix.hpp")
endif()

add_test(NAME properties::once_value  COMMAND ${TEST_NAME} onceValueConfigTestCase -o -,txt)
add_test(NAME properties::multiple_values  COMMAND ${TEST_NAME} multipleValuesConfigTestCase -o -,txt)
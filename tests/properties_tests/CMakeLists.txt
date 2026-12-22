set(TEST_NAME "properties_tests")

add_executable(${TEST_NAME} properties_tests.cpp)
target_link_libraries(${TEST_NAME} Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Test)
include_directories(${TEST_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/src)

add_test(NAME properties::once_value  COMMAND ${TEST_NAME} onceValueConfigTestCase)
add_test(NAME properties::multiple_values  COMMAND ${TEST_NAME} multipleValuesConfigTestCase)
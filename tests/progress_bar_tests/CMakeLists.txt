set(TEST_NAME "progress_bar_tests")

set(CMAKE_AUTOMOC ON)

add_executable(${TEST_NAME} progress_bar_tests.cpp ${CMAKE_SOURCE_DIR}/src/helpers/progress_bar_base.hpp)
target_link_libraries(${TEST_NAME} Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Test)
include_directories(${TEST_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/src)

add_test(NAME progress_bar::initialization  COMMAND ${TEST_NAME} testInit)
add_test(NAME progress_bar::run_simple_job  COMMAND ${TEST_NAME} testRunSimpleJob)
add_test(NAME progress_bar::run_with_result_handler  COMMAND ${TEST_NAME} testRunWithResultHandler)
add_test(NAME progress_bar::run_ui_interaction  COMMAND ${TEST_NAME} testRunUiInteraction)
add_test(NAME progress_bar::run_job_multiple_times  COMMAND ${TEST_NAME} testRunMultipleTimes)


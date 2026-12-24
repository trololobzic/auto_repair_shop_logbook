set(TEST_NAME "progress_bar_tests")

set(CMAKE_AUTOMOC ON)

add_executable(${TEST_NAME} progress_bar_tests.cpp ${CMAKE_SOURCE_DIR}/src/widgets/progress_bar.hpp)
target_link_libraries(${TEST_NAME} Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Test)
include_directories(${TEST_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/src)
set_target_properties(${TEST_NAME} PROPERTIES WIN32_EXECUTABLE OFF)


add_test(NAME progress_bar::initialization  COMMAND ${TEST_NAME} testConstructorInitialization -o -,txt)
add_test(NAME progress_bar::run_start_test  COMMAND ${TEST_NAME} testStartBehavior -o -,txt)
add_test(NAME progress_bar::run_update_handler  COMMAND ${TEST_NAME} testProgressUpdate -o -,txt)
add_test(NAME progress_bar::run_finish_test  COMMAND ${TEST_NAME} testFinishBehavior -o -,txt)



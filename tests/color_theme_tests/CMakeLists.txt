set(TEST_NAME "color_theme_tests")

add_executable(${TEST_NAME} color_theme_tests.cpp)
target_link_libraries(${TEST_NAME} Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Test)
include_directories(${TEST_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/src)
set_target_properties(${TEST_NAME} PROPERTIES WIN32_EXECUTABLE OFF)

add_test(NAME color_theme::initialization  COMMAND ${TEST_NAME} initTest -o -,txt)
add_test(NAME color_theme::dark_theme  COMMAND ${TEST_NAME} darkThemeTest -o -,txt)
add_test(NAME color_theme::light_theme  COMMAND ${TEST_NAME} lightThemeTest -o -,txt)
add_test(NAME color_theme::system_theme  COMMAND ${TEST_NAME} systemThemeTest -o -,txt)

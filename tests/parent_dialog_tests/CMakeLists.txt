set(TEST_NAME "parent_dialog_tests")

add_executable(${TEST_NAME} parent_dialog_tests.cpp)
target_link_libraries(${TEST_NAME} Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Test)
include_directories(${TEST_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/src)

add_test(NAME parent_dialog::once_inherited_dialog  COMMAND ${TEST_NAME} onceInheritedDialogTestCase -o -,txt)

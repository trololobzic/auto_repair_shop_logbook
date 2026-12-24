set(TEST_NAME "modals_tests")

add_executable(${TEST_NAME} modals_tests.cpp)
target_link_libraries(${TEST_NAME} Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Test)
include_directories(${TEST_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/src)
set_target_properties(${TEST_NAME} PROPERTIES WIN32_EXECUTABLE OFF)


add_test(NAME modals::test_simple_message_box  COMMAND ${TEST_NAME} testSimpleMessageBox -o -,txt)
add_test(NAME modals::test_question_yes_no  COMMAND ${TEST_NAME} testQuestionYesNo -o -,txt)
add_test(NAME modals::test_question_ok_cancel  COMMAND ${TEST_NAME} testQuestionOkCancel -o -,txt)
add_test(NAME modals::test_progress_dialog  COMMAND ${TEST_NAME} testProgressDialog -o -,txt)


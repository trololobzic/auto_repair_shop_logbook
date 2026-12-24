set(TEST_NAME "utils_tests")

find_package(Boost COMPONENTS headers REQUIRED)

add_executable(${TEST_NAME} utils_tests.cpp)
target_link_libraries(${TEST_NAME} Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Test Boost::headers)
include_directories(${TEST_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/src)
set_target_properties(${TEST_NAME} PROPERTIES WIN32_EXECUTABLE OFF)


add_test(NAME utils::container_comparator_test_no_changes  COMMAND ${TEST_NAME} containerComparator_TestNoChanges -o -,txt)
add_test(NAME utils::container_comparator_test_insert_only  COMMAND ${TEST_NAME} containerComparator_TestInsertOnly -o -,txt)
add_test(NAME utils::container_comparator_test_update_only  COMMAND ${TEST_NAME} containerComparator_TestUpdateOnly -o -,txt)
add_test(NAME utils::container_comparator_test_delete_only  COMMAND ${TEST_NAME} containerComparator_TestDeleteOnly -o -,txt)
add_test(NAME utils::container_comparator_test_complex_scenario  COMMAND ${TEST_NAME} containerComparator_TestComplexScenario -o -,txt)

add_test(NAME utils::compare_except_id_test_equal  COMMAND ${TEST_NAME} compareExceptId_TestEqual -o -,txt)
add_test(NAME utils::compare_except_id_test_no_equal  COMMAND ${TEST_NAME} compareExceptId_TestNoEqual -o -,txt)

add_test(NAME utils::compare_test  COMMAND ${TEST_NAME} compare_Test -o -,txt)




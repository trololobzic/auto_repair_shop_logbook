cmake_minimum_required(VERSION 3.5)

project(arsl-tests LANGUAGES CXX)
add_subdirectory(${PROJECT_SOURCE_DIR}/properties_tests)
add_subdirectory(${PROJECT_SOURCE_DIR}/parent_dialog_tests)
add_subdirectory(${PROJECT_SOURCE_DIR}/progress_bar_tests)
add_subdirectory(${PROJECT_SOURCE_DIR}/color_theme_tests)
add_subdirectory(${PROJECT_SOURCE_DIR}/modals_tests)
add_subdirectory(${PROJECT_SOURCE_DIR}/utils_tests)
cmake_minimum_required(VERSION 3.12)

project(auto_repair_shop_logbook VERSION 0.2.0 LANGUAGES CXX)
enable_testing()

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets LinguistTools Sql Test REQUIRED)
find_package(Boost COMPONENTS headers filesystem REQUIRED)

message(STATUS "Qt version " ${QT_VERSION})
message(STATUS "Boost version " ${Boost_VERSION})

set(QRC_FILES src/lang.qrc src/icons.qrc src/images.qrc src/html.qrc)
set(TS_FILES  lang/arsl_ru.ts)

set(PROJECT_SOURCES
    src/main.cpp

    src/dialogs/mainwindow/base.hpp
    src/dialogs/mainwindow/base.cpp
    src/dialogs/mainwindow/mainwindow.hpp
    src/dialogs/mainwindow/mainwindow.inl
    src/dialogs/mainwindow/mainwindow.ui

    src/dialogs/search/searchdialog.hpp
    src/dialogs/search/searchdialog.inl
    src/dialogs/search/searchdialog.ui

    src/dialogs/filter/filterdialog.hpp
    src/dialogs/filter/filterdialog.inl
    src/dialogs/filter/filterdialog.ui

    src/dialogs/regcard/regcarddialog.hpp
    src/dialogs/regcard/regcarddialog.inl

    src/dialogs/photoview/photoviewdialog.hpp
    src/dialogs/photoview/photoviewdialog.cpp

    src/dialogs/db_info/dbinfodialog.hpp
    src/dialogs/db_info/dbinfodialog.cpp
    src/dialogs/db_info/dbinfodialog.ui

    src/dialogs/release_notes/release_notes.hpp
    src/dialogs/release_notes/release_notes.cpp

    src/widgets/progress_bar.hpp
    src/widgets/regcardwidgets.hpp
    src/widgets/readonly_table_widget.cpp
    src/widgets/readonly_table_widget.hpp
    src/widgets/graphics_view_zoom.hpp
    src/widgets/modals.hpp
    src/widgets/splash_screen.hpp

    src/db/tables_base.hpp
    src/db/types.hpp
    src/db/manager.hpp
    src/db/worker.hpp
    src/db/worker.cpp

    src/properties/base.hpp
    src/properties/properties.hpp

    src/common/qt_helpers.hpp
    src/common/utils.hpp
    src/common/traits.hpp
    src/common/hana_helpers.hpp
    src/common/extern_editor.hpp
    src/common/extern_editor.cpp
)
set(PROJECT_SOURCES ${PROJECT_SOURCES} ${QRC_FILES} #[[${TS_FILES}]])

set(LIBRARIES Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Sql Boost::headers)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(arsl MANUAL_FINALIZATION ${PROJECT_SOURCES})
    qt_add_translations(arsl TS_FILES ${TS_FILES})
    target_link_libraries(arsl PRIVATE ${LIBRARIES})
    qt_finalize_executable(arsl)
else()
    find_program(QT5_LUPDATE_EXECUTABLE NAMES lupdate PATHS ${Qt5_LENGUISTTOOLS_DIR} ${Qt5_DIR}/../../../bin)
    find_program(QT5_LRELEASE_EXECUTABLE NAMES lrelease PATHS ${Qt5_LENGUISTTOOLS_DIR} ${Qt5_DIR}/../../../bin)

    set(QM_FILES "")
    foreach(ts_file ${TS_FILES})
        get_filename_component(ts_abs ${ts_file} ABSOLUTE)
        get_filename_component(ts_name ${ts_file} NAME_WE)
        set(qm_file "${CMAKE_CURRENT_SOURCE_DIR}/lang/${ts_name}.qm")

        add_custom_command(
            OUTPUT ${qm_file}
            COMMAND ${QT5_LRELEASE_EXECUTABLE} ${ts_abs} -qm ${qm_file}
            DEPENDS ${ts_abs}
            COMMENT "Compiling translation: ${ts_file} -> ${qm_file}"
        )
        list(APPEND QM_FILES ${qm_file})
    endforeach()

    set_source_files_properties(src/lang.qrc PROPERTIES OBJECT_DEPENDS "${QM_FILES}")
    add_executable(arsl ${PROJECT_SOURCES} ${QM_FILES} src/lang.qrc)
    target_link_libraries(arsl PRIVATE ${LIBRARIES})

    if(QT5_LUPDATE_EXECUTABLE)
        add_custom_target(arsl_lupdate
            COMMAND ${QT5_LUPDATE_EXECUTABLE} -no-obsolete -recursive ${CMAKE_CURRENT_SOURCE_DIR}/src -ts ${TS_FILES}
            COMMENT "Scanning source files for translations (lupdate)..."
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        )
    endif()
endif()

target_include_directories(arsl PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/dialogs
    ${Boost_INCLUDE_DIRS}
)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/tests)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/tools/db_updater_1_2)

if (MSVC)
    target_compile_options(arsl PRIVATE /FI"${CMAKE_CURRENT_SOURCE_DIR}/src/common/qt5_msvc_fix.hpp")
    target_compile_options(arsl PRIVATE /W4)
else()
    target_compile_options(arsl PRIVATE -Wall -Wextra -Wpedantic)
endif()

if (WIN32)
    set_target_properties(arsl PROPERTIES WIN32_EXECUTABLE TRUE)
    target_sources(arsl PRIVATE src/app_icon.rc)
endif()

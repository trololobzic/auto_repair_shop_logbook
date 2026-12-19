cmake_minimum_required(VERSION 3.5)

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

set(QRC_FILES src/lang.qrc src/icons.qrc src/images.qrc)
set(TS_FILES  lang/arsl_ru.ts)

set(PROJECT_SOURCES
    #CPP               HPP                               INL                    UI
    src/main.cpp

                       src/mainwindow.hpp                src/mainwindow.inl     src/mainwindow.ui
                       src/searchdialog.hpp              src/searchdialog.inl   src/searchdialog.ui
                       src/filterdialog.hpp              src/filterdialog.inl   src/filterdialog.ui
                       src/regcarddialog.hpp             src/regcarddialog.inl

                       src/photoviewdialog.hpp           src/photoviewdialog.cpp



                       src/properties/properties_base.hpp
                       src/properties/properties.hpp

                       src/db/tables_base.hpp
                       src/db/types.hpp
                       src/db/manager.hpp
                       src/db/worker.hpp                     src/db/worker.inl



                       src/wizard.hpp



                       src/utils/qt_helpers.hpp

                       src/widgets/progress_bar.hpp
                       src/widgets/regcardwidgets.hpp
    src/widgets/readonly_table_widget.cpp  src/widgets/readonly_table_widget.hpp
                       src/widgets/graphics_view_zoom.hpp
                       src/widgets/modals.hpp
                       src/widgets/splash_screen.hpp

                       src/utils/utils.hpp
                       src/utils/traits.hpp
                       src/utils/hana_helpers.hpp

)
set(PROJECT_SOURCES ${PROJECT_SOURCES} ${QRC_FILES} #[[${TS_FILES}]])

set(LIBRARIES Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Sql)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    # 1. Создаем исполняемый файл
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

target_include_directories(arsl PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${Boost_INCLUDE_DIRS})

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/tests)

if (MSVC)
    target_compile_options(arsl PRIVATE /W4)
else()
    target_compile_options(arsl PRIVATE -Wall -Wextra -Wpedantic)
endif()



#[[
if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(repairs_accounting
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET repairs_accounting APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation

    qt_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
else()
    if(ANDROID)
        add_library(repairs_accounting SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(repairs_accounting
            ${PROJECT_SOURCES}
        )
    endif()

    qt5_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
endif()

target_link_libraries(repairs_accounting PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

set_target_properties(repairs_accounting PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER my.example.com
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(repairs_accounting)
endif()
]]

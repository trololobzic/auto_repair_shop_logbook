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
set(TS_FILES  src/arsl_ru_RU.ts)

set(PROJECT_SOURCES
    #CPP               HPP                               INL                    UI
    src/main.cpp

                       src/mainwindow.hpp                src/mainwindow.inl     src/mainwindow.ui
                       src/searchdialog.hpp              src/searchdialog.inl   src/searchdialog.ui
                       src/regcarddialog.hpp             src/regcarddialog.inl

                       src/photoviewdialog.hpp           src/photoviewdialog.cpp



                       src/properties/properties_base.hpp
                       src/properties/properties.hpp

                       src/db/tables_base.hpp
                       src/db/types.hpp
                       src/db/manager.hpp
                       src/db/worker.hpp                     src/db/worker.inl



                       src/wizard.hpp


                       src/common/color_theme.hpp

                       src/utils/dialog_caller.hpp

                       src/widgets/progress_bar.hpp
                       src/widgets/regcardwidgets.hpp
                       src/widgets/readonly_table_widget.hpp
                       src/widgets/graphics_view_zoom.hpp
                       src/widgets/modals.hpp

                       src/utils/utils.hpp
                       src/utils/traits.hpp
                       src/utils/hana_helpers.hpp



)
set(PROJECT_SOURCES ${PROJECT_SOURCES} ${QRC_FILES} #[[${TS_FILES}]])

set(LIBRARIES Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Sql)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(arsl MANUAL_FINALIZATION ${PROJECT_SOURCES})
    qt_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
    target_link_libraries(arsl PRIVATE ${LIBRARIES})
    qt_finalize_executable(arsl)
else()
    add_executable(arsl ${PROJECT_SOURCES})
    qt5_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
    target_link_libraries(arsl PRIVATE ${LIBRARIES})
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

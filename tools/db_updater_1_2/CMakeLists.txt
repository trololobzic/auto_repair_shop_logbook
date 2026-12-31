cmake_minimum_required(VERSION 3.12)

project(db_updater_1_2 VERSION 0.1 LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets Sql REQUIRED)
find_package(Boost COMPONENTS headers filesystem REQUIRED)

set(PROJECT_SOURCES
        main.cpp
        db_updater_dialog.cpp
        db_updater_dialog.hpp
        db_updater_dialog.ui

        merge_dialog.hpp
        merge_dialog.cpp
        merge_dialog.ui

        db/old_types.hpp

        ../../src/db/tables_base.hpp
        ../../src/db/types.hpp
        icons.qrc
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(db_updater_1_2
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )

else()
    add_executable(db_updater_1_2 ${PROJECT_SOURCES})
endif()

target_link_libraries(db_updater_1_2 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Sql Boost::headers)
target_include_directories(db_updater_1_2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../src)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(db_updater_1_2)
endif()

if (MSVC)
    target_compile_options(db_updater_1_2 PRIVATE /FI"${CMAKE_CURRENT_SOURCE_DIR}/../../src/common/qt5_msvc_fix.hpp")
    target_compile_options(db_updater_1_2 PRIVATE /W4)
else()
    target_compile_options(db_updater_1_2 PRIVATE -Wall -Wextra -Wpedantic)
endif()

if (WIN32)
    set_target_properties(db_updater_1_2 PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

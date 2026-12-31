# SPDX-License-Identifier: GPL-2.0-or-later
cmake_minimum_required(VERSION 3.24)
project(console-menu VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
option(TESTS_ONLY "Build only the parts that need plain Qt" OFF)
if(NOT TESTS_ONLY)
    find_package(ECM 6.8 REQUIRED NO_MODULE)
    set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
    include(KDEInstallDirs)
    include(KDECMakeSettings)
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Test)
enable_testing()
add_executable(processestest tests/processestest.cpp src/processes.cpp)
target_link_libraries(processestest Qt6::Core Qt6::Test)
add_test(NAME processes COMMAND processestest)
add_executable(gamepadtest tests/gamepadtest.cpp src/gamepadmapper.cpp)
target_link_libraries(gamepadtest Qt6::Core Qt6::Test)
add_test(NAME gamepad COMMAND gamepadtest)
add_executable(applisttest tests/applisttest.cpp src/applistmodel.cpp)
find_package(Qt6 6.8 REQUIRED COMPONENTS Qml)
target_link_libraries(applisttest Qt6::Core Qt6::Qml Qt6::Test)
add_test(NAME applist COMMAND applisttest)
add_executable(catalogtest tests/catalogtest.cpp src/catalog.cpp src/applistmodel.cpp)
target_link_libraries(catalogtest Qt6::Core Qt6::Qml Qt6::Test)
add_test(NAME catalog COMMAND catalogtest)
find_package(Qt6 6.8 REQUIRED COMPONENTS Concurrent)
add_executable(findertest tests/findertest.cpp src/finder.cpp src/applistmodel.cpp)
target_link_libraries(findertest Qt6::Core Qt6::Qml Qt6::Concurrent Qt6::Test)
add_test(NAME finder COMMAND findertest)
add_executable(keyboardtest tests/keyboardtest.cpp src/keyboardfinder.cpp)
target_link_libraries(keyboardtest Qt6::Core Qt6::Test)
add_test(NAME keyboard COMMAND keyboardtest)

if(TESTS_ONLY)
    return()
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS Concurrent DBus Gui Quick QuickControls2)
find_package(KF6 6.8 REQUIRED COMPONENTS Config GlobalAccel Service KIO KCMUtils CoreAddons)
set(BUILD_SHARED_LIBS ON) # the settings page is a plugin
find_package(KF6PulseAudioQt REQUIRED)
find_package(LibTaskManager REQUIRED)
qt_policy(SET QTP0001 NEW)

qt_add_executable(console-menu
    src/main.cpp src/menu.cpp src/apps.cpp src/applistmodel.cpp src/processes.cpp src/gamepad.cpp
    src/gamepadmapper.cpp src/notifications.cpp src/sound.cpp src/system.cpp src/screenshot.cpp
    src/catalog.cpp src/keyboards.cpp src/keyboardfinder.cpp src/finder.cpp)
set_source_files_properties(qml/Style.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
file(GLOB MENU_QML RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
foreach(file ${MENU_QML})
    get_filename_component(name ${file} NAME)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
qt_add_qml_module(console-menu URI org.consolesession.menu VERSION 1.0 QML_FILES ${MENU_QML}
    RESOURCES icons/force-quit.svg NO_PLUGIN)
target_link_libraries(console-menu PRIVATE Qt6::Concurrent Qt6::DBus Qt6::Gui Qt6::Quick KF6::ConfigCore KF6::GlobalAccel
    KF6::Service KF6::KIOGui KF6::CoreAddons KF6::PulseAudioQt PW::LibTaskManager)
install(TARGETS console-menu DESTINATION ${KDE_INSTALL_BINDIR})
install(FILES data/org.consolesession.menu.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES data/console-menu.service DESTINATION ${KDE_INSTALL_SYSTEMDUSERUNITDIR})

add_subdirectory(../screenshot screenshot)
add_subdirectory(../settings settings)

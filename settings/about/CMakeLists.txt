# SPDX-License-Identifier: GPL-2.0-or-later
kcmutils_add_qml_kcm(kcm_console_about SOURCES about.cpp updatelog.cpp)
target_include_directories(kcm_console_about PRIVATE ..)
target_link_libraries(kcm_console_about PRIVATE KF6::KCMUtilsQuick KF6::ConfigCore KF6::Service Qt6::DBus)
add_executable(updatelogtest updatelogtest.cpp updatelog.cpp)
target_link_libraries(updatelogtest Qt6::Core Qt6::Test)
add_test(NAME updatelog COMMAND updatelogtest)

# SPDX-License-Identifier: GPL-2.0-or-later
kcmutils_add_qml_kcm(kcm_console_more SOURCES more.cpp)
target_include_directories(kcm_console_more PRIVATE ..)
target_link_libraries(kcm_console_more PRIVATE KF6::KCMUtilsQuick KF6::ConfigCore KF6::Service Qt6::DBus)

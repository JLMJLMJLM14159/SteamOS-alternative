# SPDX-License-Identifier: GPL-2.0-or-later
kcmutils_add_qml_kcm(kcm_console_sidemenu SOURCES sidemenu.cpp)
target_include_directories(kcm_console_sidemenu PRIVATE ..)
target_link_libraries(kcm_console_sidemenu PRIVATE KF6::KCMUtilsQuick KF6::ConfigCore KF6::Service Qt6::DBus)

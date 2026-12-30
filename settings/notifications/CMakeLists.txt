# SPDX-License-Identifier: GPL-2.0-or-later
kcmutils_add_qml_kcm(kcm_console_notifications SOURCES notifications.cpp)
target_include_directories(kcm_console_notifications PRIVATE ..)
target_link_libraries(kcm_console_notifications PRIVATE KF6::KCMUtilsQuick KF6::ConfigCore KF6::Service Qt6::DBus)

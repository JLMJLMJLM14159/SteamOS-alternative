# SPDX-License-Identifier: GPL-2.0-or-later
kcmutils_add_qml_kcm(kcm_console_notifications SOURCES notifications.cpp)
target_link_libraries(kcm_console_notifications PRIVATE KF6::KCMUtilsQuick Qt6::DBus)

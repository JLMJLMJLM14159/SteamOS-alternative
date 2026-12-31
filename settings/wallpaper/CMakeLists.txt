# SPDX-License-Identifier: GPL-2.0-or-later
kcmutils_add_qml_kcm(kcm_console_wallpaper SOURCES wallpaper.cpp)
target_include_directories(kcm_console_wallpaper PRIVATE ..)
target_link_libraries(kcm_console_wallpaper PRIVATE KF6::KCMUtilsQuick KF6::ConfigCore KF6::Service Qt6::DBus Qt6::Gui)

# SPDX-License-Identifier: GPL-2.0-or-later
qt_add_executable(console-screenshot main.cpp)
qt_add_qml_module(console-screenshot URI org.consolesession.screenshot VERSION 1.0 QML_FILES Main.qml NO_PLUGIN)
target_link_libraries(console-screenshot PRIVATE Qt6::DBus Qt6::Gui Qt6::Quick)
install(TARGETS console-screenshot DESTINATION ${KDE_INSTALL_BINDIR})
install(FILES org.consolesession.screenshot.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES org.consolesession.Screenshot.service DESTINATION ${KDE_INSTALL_DBUSSERVICEDIR})

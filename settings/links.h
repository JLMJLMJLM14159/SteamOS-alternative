// SPDX-License-Identifier: GPL-2.0-or-later
// KDE's own settings pages, for things that don't need a page of ours. Used by Settings and by the side menu's search.
#pragma once

#include <KPluginMetaData>
#include <QProcess>
#include <QProcessEnvironment>
#include <QVariantMap>

struct SettingsLink {
    const char *id;
    const char *name;
    const char *about;
};
inline constexpr SettingsLink s_links[] = {
    {"kcm_users", "Users and passwords", "Your name, picture and password"},
    {"kcm_plasmalogin", "Log in automatically", "Skip the login page when the computer starts"},
    {"kcm_regionandlang", "Language and region", "Language, dates and numbers"},
    {"kcm_keyboard", "Keyboard", "Layout and key repeat"},
    {"kcm_virtualkeyboard", "On-screen keyboard", "Which one to use"},
    {"kcm_mouse", "Mouse", "Speed and scrolling"},
    {"kcm_touchpad", "Touchpad", "Tapping, scrolling and speed"},
    {"kcm_access", "Accessibility", "Sticky keys, screen reader and more"},
    {"kcm_kscreen", "Several screens", "Arrange a TV or second screen"},
    {"kcm_nighttime", "Day and night times", "When Night Light counts as night"},
    {"kcm_componentchooser", "Default apps", "What opens links, files and email"},
    {"kcm_app-permissions", "App permissions", "What each app may use"},
    {"kcm_networkmanagement", "VPN and wired networks", "Connections other than Wi-Fi"},
    {"kcm_printer_manager", "Printers", "Add or remove a printer"},
};

// Only the pages this system has
inline QVariantList settingsLinks()
{
    QVariantList result;
    for (const SettingsLink &link : s_links) {
        const QString id = QString::fromLatin1(link.id);
        for (const QString &folder : {QStringLiteral("plasma/kcms/systemsettings"), QStringLiteral("plasma/kcms/systemsettings_qwidgets")}) {
            const KPluginMetaData page(folder + QLatin1Char('/') + id);
            if (page.isValid()) {
                result << QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("name"), QString::fromLatin1(link.name)},
                                      {QStringLiteral("about"), QString::fromLatin1(link.about)}, {QStringLiteral("icon"), page.iconName()}};
                break;
            }
        }
    }
    return result;
}

inline void openSettingsLink(const QString &id)
{
    QProcess settings;
    settings.setProgram(QStringLiteral("systemsettings"));
    settings.setArguments({id});
    // On a TV interface, KDE hides its normal pages. Ask for the desktop ones.
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.remove(QStringLiteral("PLASMA_PLATFORM"));
    environment.remove(QStringLiteral("QT_FILE_SELECTORS"));
    settings.setProcessEnvironment(environment);
    settings.startDetached();
}

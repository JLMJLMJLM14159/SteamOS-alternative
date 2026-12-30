// SPDX-License-Identifier: GPL-2.0-or-later
// Shortcuts to KDE's own settings pages, for things that don't need a page of ours.
#include "common.h"

#include <KPluginMetaData>
#include <QProcess>

struct Link {
    const char *id;
    const char *name;
    const char *about;
};
static constexpr Link s_links[] = {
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

class ConsoleMore : public Page
{
    Q_OBJECT
    Q_PROPERTY(QVariantList links READ links CONSTANT)
public:
    using Page::Page;

    // Only the pages this system has
    QVariantList links() const
    {
        QVariantList result;
        for (const Link &link : s_links) {
            const QString id = QString::fromLatin1(link.id);
            for (const QString &folder : {u"plasma/kcms/systemsettings"_s, u"plasma/kcms/systemsettings_qwidgets"_s}) {
                const KPluginMetaData page(folder + u'/' + id);
                if (page.isValid()) {
                    result << QVariantMap{{u"id"_s, id}, {u"name"_s, QString::fromLatin1(link.name)}, {u"about"_s, QString::fromLatin1(link.about)}, {u"icon"_s, page.iconName()}};
                    break;
                }
            }
        }
        return result;
    }
    Q_INVOKABLE void open(const QString &id)
    {
        QProcess settings;
        settings.setProgram(u"systemsettings"_s);
        settings.setArguments({id});
        // On a TV interface, KDE hides its normal pages. Ask for the desktop ones.
        auto environment = QProcessEnvironment::systemEnvironment();
        environment.remove(u"PLASMA_PLATFORM"_s);
        environment.remove(u"QT_FILE_SELECTORS"_s);
        settings.setProcessEnvironment(environment);
        settings.startDetached();
    }
};

K_PLUGIN_CLASS_WITH_JSON(ConsoleMore, "kcm_console_more.json")

#include "more.moc"

// SPDX-License-Identifier: GPL-2.0-or-later
#include "common.h"

#include <QProcess>

class ConsoleSideMenu : public Page
{
    Q_OBJECT
    Q_PROPERTY(bool controllerHelper READ controllerHelper WRITE setControllerHelper NOTIFY changed)
    Q_PROPERTY(QString keyboard READ keyboard WRITE setKeyboard NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
public:
    using Page::Page;

    bool controllerHelper() const { return config(u"console-sessionrc"_s, {u"General"_s}).readEntry("ControllerHelper", true); }
    void setControllerHelper(bool on)
    {
        save(u"console-sessionrc"_s, {u"General"_s}, "ControllerHelper", on);
        restart();
    }
    QString keyboard() const { return config(u"console-sessionrc"_s, {u"General"_s}).readEntry("OnScreenKeyboard", u"auto"_s); }
    void setKeyboard(const QString &when)
    {
        save(u"console-sessionrc"_s, {u"General"_s}, "OnScreenKeyboard", when);
        Q_EMIT changed();
    }
    QString status() const { return m_status; }

    Q_INVOKABLE void restart() { unit(u"RestartUnit"_s, u"console-menu.service"_s, u"The side menu restarted."_s); }
    Q_INVOKABLE void saveLog() { unit(u"StartUnit"_s, u"console-log.service"_s, u"Saved in the \"Side menu logs\" folder in your home folder."_s); }
    Q_INVOKABLE void findGames()
    {
        auto *tool = new QProcess(this);
        connect(tool, &QProcess::finished, this, [this, tool](int code) { report(code == 0 ? u"The Apps page is up to date."_s : u"Couldn't update the Apps page."_s); tool->deleteLater(); });
        connect(tool, &QProcess::errorOccurred, this, [this, tool] { report(u"Couldn't update the Apps page."_s); tool->deleteLater(); });
        report(u"Looking for apps and games…"_s);
        tool->start(u"console-library"_s, QStringList());
    }

Q_SIGNALS:
    void changed();

private:
    void unit(const QString &method, const QString &name, const QString &done)
    {
        ask(u"org.freedesktop.systemd1"_s, u"/org/freedesktop/systemd1"_s, u"org.freedesktop.systemd1.Manager"_s, method, {name, u"replace"_s},
            [this, done](const QString &error) { report(error.isEmpty() ? done : u"That didn't work: "_s + error); });
    }
    void report(const QString &text)
    {
        m_status = text;
        Q_EMIT changed();
    }
    QString m_status;
};

K_PLUGIN_CLASS_WITH_JSON(ConsoleSideMenu, "kcm_console_sidemenu.json")

#include "sidemenu.moc"

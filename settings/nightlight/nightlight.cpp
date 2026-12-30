// SPDX-License-Identifier: GPL-2.0-or-later
// Night Light. KDE's window manager does the work and notices changes by itself.
#include "common.h"

class ConsoleNightLight : public Page
{
    Q_OBJECT
    Q_PROPERTY(bool on READ on WRITE setOn NOTIFY changed)
    Q_PROPERTY(bool always READ always WRITE setAlways NOTIFY changed)
    Q_PROPERTY(int warmth READ warmth WRITE setWarmth NOTIFY changed)
public:
    using Page::Page;

    bool on() const { return group().readEntry("Active", false); }
    void setOn(bool on) { store("Active", on); }
    bool always() const { return group().readEntry("Mode", u"DarkLight"_s) == "Constant"_L1; }
    void setAlways(bool always) { store("Mode", always ? u"Constant"_s : u"DarkLight"_s); }
    int warmth() const { return group().readEntry("NightTemperature", 4500); }
    void setWarmth(int kelvin) { store("NightTemperature", kelvin); }

Q_SIGNALS:
    void changed();

private:
    static KConfigGroup group() { return config(u"kwinrc"_s, {u"NightColor"_s}); }
    template<typename T>
    void store(const char *key, const T &value)
    {
        save(u"kwinrc"_s, {u"NightColor"_s}, key, value);
        Q_EMIT changed();
    }
};

K_PLUGIN_CLASS_WITH_JSON(ConsoleNightLight, "kcm_console_nightlight.json")

#include "nightlight.moc"

// SPDX-License-Identifier: GPL-2.0-or-later
#include "common.h"
#include "links.h"

class ConsoleMore : public Page
{
    Q_OBJECT
    Q_PROPERTY(QVariantList links READ links CONSTANT)
public:
    using Page::Page;

    QVariantList links() const { return settingsLinks(); }
    Q_INVOKABLE void open(const QString &id) { openSettingsLink(id); }
};

K_PLUGIN_CLASS_WITH_JSON(ConsoleMore, "kcm_console_more.json")

#include "more.moc"

// SPDX-License-Identifier: GPL-2.0-or-later
#include "common.h"

#include <QDir>
#include <QLocale>
#include <QStorageInfo>

class ConsoleStorage : public Page
{
    Q_OBJECT
    Q_PROPERTY(QVariantList drives READ drives NOTIFY changed)
public:
    using Page::Page;

    QVariantList drives() const
    {
        // The drive with your files first, then the others. One drive can be mounted in many places; show it once.
        const QStorageInfo home(QDir::homePath());
        QList<QStorageInfo> all = QStorageInfo::mountedVolumes();
        all.prepend(home);
        QVariantList result;
        QList<QByteArray> seen;
        for (const QStorageInfo &drive : std::as_const(all)) {
            const bool isHome = drive.device() == home.device();
            if (!drive.isValid() || !drive.isReady() || drive.bytesTotal() <= 0 || seen.contains(drive.device())
                || (!isHome && (!drive.device().startsWith("/dev/") || drive.device().startsWith("/dev/loop") || drive.rootPath().startsWith("/boot"_L1)))) {
                continue;
            }
            seen << drive.device();
            const QLocale locale;
            const auto size = [&locale](qint64 bytes) { return locale.formattedDataSize(bytes, 0, QLocale::DataSizeSIFormat); };
            result << QVariantMap{{u"name"_s, isHome ? u"This system"_s : drive.name().isEmpty() ? QDir(drive.rootPath()).dirName() : drive.name()},
                                  {u"text"_s, size(drive.bytesAvailable()) + u" free of "_s + size(drive.bytesTotal())},
                                  {u"used"_s, 1.0 - double(drive.bytesAvailable()) / drive.bytesTotal()},
                                  {u"path"_s, isHome ? QDir::homePath() : drive.rootPath()}};
        }
        return result;
    }
    Q_INVOKABLE void refresh() { Q_EMIT changed(); }

Q_SIGNALS:
    void changed();
};

K_PLUGIN_CLASS_WITH_JSON(ConsoleStorage, "kcm_console_storage.json")

#include "storage.moc"

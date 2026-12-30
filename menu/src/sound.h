// SPDX-License-Identifier: GPL-2.0-or-later
// Volume, default speaker and microphone, and one volume per app.
#pragma once

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariant>

namespace PulseAudioQt
{
class Sink;
class SinkInput;
}
class Apps;

// One app can play several sounds at once; this treats them as one.
class AppVolume : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name MEMBER name CONSTANT)
    Q_PROPERTY(QVariant icon MEMBER icon CONSTANT)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
public:
    using QObject::QObject;
    int volume() const;
    void setVolume(int percent);

    QString key;
    QString name;
    QVariant icon;
    QList<QPointer<PulseAudioQt::SinkInput>> streams;

Q_SIGNALS:
    void volumeChanged();
};

class Sound : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(QVariantList speakers READ speakers NOTIFY changed)
    Q_PROPERTY(QVariantList microphones READ microphones NOTIFY changed)
    Q_PROPERTY(QList<QObject *> apps READ apps NOTIFY appsChanged)
public:
    Sound(Apps *apps, QObject *parent = nullptr);

    bool available() const;
    int volume() const;
    void setVolume(int percent);
    QVariantList speakers() const;
    QVariantList microphones() const;
    QList<QObject *> apps() const { return m_apps; }

    Q_INVOKABLE void chooseSpeaker(uint index);
    Q_INVOKABLE void chooseMicrophone(uint index);
    void refresh();

Q_SIGNALS:
    void changed();
    void volumeChanged();
    void appsChanged();

private:
    void watchDefault();
    void rebuildApps();

    Apps *m_openApps;
    QPointer<PulseAudioQt::Sink> m_default;
    QList<QObject *> m_apps;
    QTimer m_rebuild;
};

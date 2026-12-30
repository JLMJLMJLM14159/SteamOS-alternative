// SPDX-License-Identifier: GPL-2.0-or-later
#include "sound.h"

#include "apps.h"

#include <PulseAudioQt/Client>
#include <PulseAudioQt/Context>
#include <PulseAudioQt/Server>
#include <PulseAudioQt/Sink>
#include <PulseAudioQt/SinkInput>
#include <PulseAudioQt/Source>

using namespace Qt::StringLiterals;
using namespace PulseAudioQt;

static int toPercent(qint64 volume)
{
    return qRound(volume * 100.0 / normalVolume());
}

static qint64 fromPercent(int percent)
{
    return qRound64(qBound(0, percent, 100) * double(normalVolume()) / 100);
}

int AppVolume::volume() const
{
    int loudest = 0;
    for (const auto &stream : streams) {
        loudest = stream ? qMax(loudest, toPercent(stream->volume())) : loudest;
    }
    return loudest;
}

void AppVolume::setVolume(int percent)
{
    for (const auto &stream : std::as_const(streams)) {
        if (stream) {
            stream->setMuted(false);
            stream->setVolume(fromPercent(percent));
        }
    }
}

Sound::Sound(Apps *apps, QObject *parent)
    : QObject(parent)
    , m_openApps(apps)
{
    Context *context = Context::instance();
    m_rebuild.setSingleShot(true);
    m_rebuild.setInterval(50);
    connect(&m_rebuild, &QTimer::timeout, this, &Sound::rebuildApps);
    const auto rebuild = qOverload<>(&QTimer::start);
    connect(context, &Context::sinkInputAdded, &m_rebuild, rebuild);
    connect(context, &Context::sinkInputRemoved, &m_rebuild, rebuild);
    for (const auto signal : {&Context::sinkAdded, &Context::sinkRemoved}) {
        connect(context, signal, this, &Sound::changed);
    }
    for (const auto signal : {&Context::sourceAdded, &Context::sourceRemoved}) {
        connect(context, signal, this, &Sound::changed);
    }
    connect(context->server(), &Server::defaultSinkChanged, this, &Sound::watchDefault);
    connect(context->server(), &Server::defaultSourceChanged, this, &Sound::changed);
    watchDefault();
    rebuildApps();
}

void Sound::watchDefault()
{
    if (m_default) {
        m_default->disconnect(this);
    }
    m_default = Context::instance()->server()->defaultSink();
    if (m_default) {
        connect(m_default, &Sink::volumeChanged, this, &Sound::volumeChanged);
        connect(m_default, &Sink::mutedChanged, this, &Sound::volumeChanged);
    }
    Q_EMIT changed();
    Q_EMIT volumeChanged();
}

bool Sound::available() const
{
    return m_default;
}

int Sound::volume() const
{
    return m_default && !m_default->isMuted() ? toPercent(m_default->volume()) : 0;
}

void Sound::setVolume(int percent)
{
    if (m_default) {
        m_default->setMuted(percent <= 0);
        m_default->setVolume(fromPercent(percent));
    }
}

template<typename Device>
static QVariantList describe(const QList<Device *> &devices, const Device *chosen)
{
    QList<AppEntry> entries;
    for (const Device *device : devices) {
        // Every speaker also has a "monitor", which records what it plays. It isn't a microphone.
        if (device->pulseProperties().value(u"device.class"_s).toString() == "monitor"_L1 || device->name().endsWith(".monitor"_L1)) {
            continue;
        }
        entries << AppEntry{QString::number(device->index()), device->description(), {}, false, device == chosen};
    }
    AppListModel::sort(entries);
    QVariantList list;
    for (const AppEntry &entry : std::as_const(entries)) {
        list << QVariantMap{{u"index"_s, entry.key.toUInt()}, {u"name"_s, entry.name}, {u"chosen"_s, entry.current}};
    }
    return list;
}

QVariantList Sound::speakers() const
{
    const Context *context = Context::instance();
    return describe(context->sinks(), context->server()->defaultSink());
}

QVariantList Sound::microphones() const
{
    const Context *context = Context::instance();
    return describe(context->sources(), context->server()->defaultSource());
}

void Sound::chooseSpeaker(uint index)
{
    const auto sinks = Context::instance()->sinks();
    for (Sink *sink : sinks) {
        if (sink->index() == index) {
            Context::instance()->server()->setDefaultSink(sink);
        }
    }
}

void Sound::chooseMicrophone(uint index)
{
    const auto sources = Context::instance()->sources();
    for (Source *source : sources) {
        if (source->index() == index) {
            Context::instance()->server()->setDefaultSource(source);
        }
    }
}

void Sound::refresh()
{
    m_rebuild.start();
}

void Sound::rebuildApps()
{
    struct Group {
        AppEntry entry;
        QList<QPointer<SinkInput>> streams;
    };
    QHash<QString, Group> groups;
    const auto streams = Context::instance()->sinkInputs();
    for (SinkInput *stream : streams) {
        const QVariantMap info = stream->properties();
        if (stream->isVirtualStream() || info.value(u"media.role"_s).toString() == "event"_L1) {
            continue;
        }
        const QVariantMap client = stream->client() ? stream->client()->properties() : QVariantMap();
        // The second number is right even for sandboxed apps.
        const int pid = client.value(u"pipewire.sec.pid"_s, info.value(u"application.process.id"_s, client.value(u"application.process.id"_s))).toInt();
        QString name = info.value(u"application.name"_s, client.value(u"application.name"_s)).toString();
        const QString key = m_openApps->keyFor(info.value(u"application.id"_s, name).toString(), pid);
        QVariant icon = info.value(u"application.icon_name"_s, u"audio-volume-high"_s);
        const QList<AppEntry> known = m_openApps->open()->entries() + m_openApps->background()->entries();
        for (const AppEntry &entry : known) {
            if (entry.key == key) {
                name = entry.name;
                icon = entry.icon;
            }
        }
        const QString group = key.isEmpty() ? name : key;
        groups[group].entry = {group, name.isEmpty() ? stream->name() : name, icon};
        groups[group].streams << stream;
        connect(stream, &SinkInput::virtualStreamChanged, &m_rebuild, qOverload<>(&QTimer::start), Qt::UniqueConnection);
    }
    QList<AppEntry> entries;
    for (const Group &group : std::as_const(groups)) {
        entries << group.entry;
    }
    AppListModel::sort(entries);

    // Keep the old objects where possible, so a slider you are moving stays put.
    QList<QObject *> list;
    for (const AppEntry &entry : std::as_const(entries)) {
        AppVolume *volume = nullptr;
        for (QObject *old : std::as_const(m_apps)) {
            auto *candidate = static_cast<AppVolume *>(old);
            if (candidate->key == entry.key && candidate->name == entry.name) {
                volume = candidate;
            }
        }
        if (!volume) {
            volume = new AppVolume(this);
            volume->key = entry.key;
            volume->name = entry.name;
            volume->icon = entry.icon;
        }
        for (const auto &stream : std::as_const(volume->streams)) {
            if (stream) {
                stream->disconnect(volume);
            }
        }
        volume->streams = groups[entry.key].streams;
        for (const auto &stream : std::as_const(volume->streams)) {
            connect(stream, &SinkInput::volumeChanged, volume, &AppVolume::volumeChanged);
        }
        Q_EMIT volume->volumeChanged();
        list << volume;
    }
    if (list != m_apps) {
        const QList<QObject *> old = std::exchange(m_apps, list);
        Q_EMIT appsChanged();
        for (QObject *volume : old) {
            if (!m_apps.contains(volume)) {
                volume->deleteLater();
            }
        }
    }
}

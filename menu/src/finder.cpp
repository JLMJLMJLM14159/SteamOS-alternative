// SPDX-License-Identifier: GPL-2.0-or-later
#include "finder.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QJSEngine>
#include <QMimeDatabase>
#include <QQueue>
#include <QRegularExpression>
#include <QtConcurrentRun>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

// Order of the results: the answer to a sum, apps (0), settings, files.
enum Rank { SumRank = -1, SettingRank = 1, FileRank = 2 };

QString Finder::sum(const QString &text)
{
    QString sum = text.simplified().toLower();
    sum.replace(u'×', u'*').replace(u'÷', u'/').remove(u',');
    static const QRegularExpression times(u"(?<=[\\d) ])x(?=[\\d( ])"_s), percentOf(u"%\\s*of\\b"_s);
    sum.replace(times, u"*"_s).replace(percentOf, u"/100*"_s).replace(u'%', u"/100"_s).replace(u'^', u"**"_s);
    // Nothing but numbers, brackets and signs ever gets worked out.
    static const QRegularExpression allowed(u"^[\\d\\s.+\\-*/()]+$"_s), hasSign(u"[\\d)]\\s*[+\\-*/]+\\s*[\\d(.\\-]"_s), notSums(u"//|/\\*|\\*{3}"_s);
    if (sum.size() > 100 || !allowed.match(sum).hasMatch() || !hasSign.match(sum).hasMatch() || notSums.match(sum).hasMatch()) {
        return {};
    }
    static const QRegularExpression zeros(u"(?<![\\d.])0+(?=\\d)"_s); // 010 would mean 8
    const QJSValue answer = QJSEngine().evaluate(sum.remove(zeros));
    return answer.isNumber() && std::isfinite(answer.toNumber()) ? QString::number(answer.toNumber() + 0.0, 'g', 12) : QString();
}

QList<FoundFile> Finder::scan(const QString &folder, int most)
{
    // Nearest folders first, so one with a huge number of files can't hide the rest. Hidden ones and links are skipped.
    QList<FoundFile> files;
    QQueue<QString> folders{{folder}};
    while (!folders.isEmpty() && files.size() < most) {
        const QFileInfoList inside = QDir(folders.dequeue()).entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks | QDir::Readable);
        for (const QFileInfo &file : inside) {
            files << FoundFile{file.filePath(), file.fileName(), file.lastModified(), file.isDir()};
            if (file.isDir()) {
                folders << file.filePath();
            }
        }
    }
    return files;
}

QList<FoundFile> Finder::matching(const QList<FoundFile> &files, const QString &search, int most)
{
    const QStringList words = search.split(u' ', Qt::SkipEmptyParts);
    if (search.trimmed().size() < 2) {
        return {};
    }
    QList<FoundFile> matches;
    for (const FoundFile &file : files) {
        if (std::all_of(words.begin(), words.end(), [&](const QString &word) { return file.name.contains(word, Qt::CaseInsensitive); })) {
            matches << file;
        }
    }
    // Names that start with it first, then the newest.
    std::stable_sort(matches.begin(), matches.end(), [&](const FoundFile &a, const FoundFile &b) {
        const bool first = a.name.startsWith(words.first(), Qt::CaseInsensitive), second = b.name.startsWith(words.first(), Qt::CaseInsensitive);
        return first != second ? first : a.changed > b.changed;
    });
    return matches.mid(0, most);
}

void Finder::search(const QString &text)
{
    m_text = text.trimmed();
    if (!m_text.isEmpty() && !m_scanning && !m_home.isEmpty() && (!m_scanned.isValid() || m_scanned.elapsed() > 30000)) {
        m_scanning = true;
        QtConcurrent::run([home = m_home] { return scan(home); }).then(this, [this](const QList<FoundFile> &files) {
            m_scanning = false;
            m_scanned.start();
            m_files = files;
            if (!m_text.isEmpty()) {
                Q_EMIT found(results());
            }
        });
    }
    Q_EMIT found(results());
}

QList<AppEntry> Finder::results() const
{
    QList<AppEntry> list;
    if (m_text.isEmpty()) {
        return list;
    }
    if (const QString answer = sum(m_text); !answer.isEmpty()) {
        list << AppEntry{u":sum:"_s + answer, answer, u"accessories-calculator"_s, false, false, u"Copy answer"_s, SumRank};
    }
    const QStringList words = m_text.split(u' ', Qt::SkipEmptyParts);
    int settings = 0;
    for (const FoundSetting &setting : m_settings) {
        const bool matches = m_text.size() > 1 && std::all_of(words.begin(), words.end(), [&](const QString &word) {
            return setting.name.contains(word, Qt::CaseInsensitive)
                || std::any_of(setting.words.begin(), setting.words.end(), [&](const QString &other) { return other.startsWith(word, Qt::CaseInsensitive); });
        });
        if (matches && ++settings <= 6) {
            list << AppEntry{setting.key, setting.name, setting.icon, false, false, u"Setting"_s, SettingRank};
        }
    }
    int place = 0;
    for (const FoundFile &file : matching(m_files, m_text, 12)) {
        const QMimeType type = QMimeDatabase().mimeTypeForFile(file.path, QMimeDatabase::MatchExtension);
        static const QStringList pictures{u"image/png"_s, u"image/jpeg"_s, u"image/webp"_s, u"image/gif"_s};
        const QString parent = QFileInfo(file.path).path();
        list << AppEntry{u":file:"_s + file.path, file.name, file.folder ? u"folder"_s : pictures.contains(type.name()) ? file.path : type.iconName(), false, false,
                         parent == m_home ? u"Home folder"_s : QFileInfo(parent).fileName(), FileRank + place++};
    }
    return list;
}

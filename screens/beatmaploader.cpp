#include "beatmaploader.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

BeatmapLoader::BeatmapLoader() : m_loaded(false), m_strings(5), m_nextIndex(0) {}

void BeatmapLoader::reset() { m_nextIndex = 0; }

bool BeatmapLoader::load(const QString &jsonPath) {
    m_notes.clear();
    m_loaded    = false;
    m_nextIndex = 0;

    QFile file(jsonPath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "BeatmapLoader: не могу открыть файл" << jsonPath;
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument   doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "BeatmapLoader: ошибка JSON:" << parseError.errorString();
        return false;
    }

    QJsonObject root = doc.object();
    m_songName = root["song"].toString("Unknown");
    m_artist   = root["artist"].toString("Unknown");
    m_strings  = root["strings"].toInt(5);

    for (const QJsonValue &val : root["notes"].toArray()) {
        QJsonObject obj  = val.toObject();
        BeatmapNote note = {obj["timeMs"].toInt(), obj["string"].toInt()};
        if (note.string >= 0 && note.string < m_strings)
            m_notes.append(note);
    }

    m_loaded = true;
    return true;
}

QList<BeatmapNote> BeatmapLoader::update(int gameTimeMs, int travelTimeMs) {
    QList<BeatmapNote> toSpawn;
    if (!m_loaded) return toSpawn;
    while (m_nextIndex < m_notes.size()) {
        const BeatmapNote &note = m_notes[m_nextIndex];
        if (gameTimeMs >= note.timeMs - travelTimeMs) { toSpawn.append(note); m_nextIndex++; }
        else break;
    }
    return toSpawn;
}
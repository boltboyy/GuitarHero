#ifndef BEATMAPLOADER_H
#define BEATMAPLOADER_H

#include <QString>
#include <QList>

struct BeatmapNote {
    int timeMs;
    int string;
};

class BeatmapLoader
{
public:
    BeatmapLoader();

    bool load(const QString &jsonPath);
    void reset();
    QList<BeatmapNote> update(int gameTimeMs, int travelTimeMs);

    bool    isLoaded()   const { return m_loaded; }
    bool    isFinished() const { return m_nextIndex >= m_notes.size(); }
    int     totalNotes() const { return m_notes.size(); }
    int     strings()    const { return m_strings; }
    QString songName()   const { return m_songName; }
    QString artist()     const { return m_artist; }

private:
    bool             m_loaded;
    int              m_strings;
    int              m_nextIndex;
    QString          m_songName;
    QString          m_artist;
    QList<BeatmapNote> m_notes;
};

#endif // BEATMAPLOADER_H
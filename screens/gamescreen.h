#ifndef GAMESCREEN_H
#define GAMESCREEN_H

#include <QWidget>
#include <QTimer>
#include <QKeyEvent>
#include <QList>
#include <QVector>
#include <QPainter>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QtMath>
#include "beatmaploader.h"

enum NoteType { NOTE_NORMAL, NOTE_STAR, NOTE_HOLD };

struct Note {
    int      string;
    float    pos;
    bool     active;
    bool     hit;
    NoteType type;
    int      holdTicks;
    int      holdRemaining;
    bool     holdActive;

    Note() : string(0), pos(0.f), active(true), hit(false),
        type(NOTE_NORMAL), holdTicks(0), holdRemaining(0), holdActive(false) {}
};

struct HitEffect {
    float x, y;
    int   stringIdx;
    int   life, maxLife;
    bool  isPerfect, isStar;

    struct Particle {
        float dx, dy, x, y, size;
    };
    QVector<Particle> particles;
};

class GameScreen : public QWidget {
    Q_OBJECT

public:
    explicit GameScreen(QWidget *parent = nullptr);

    void setOptions(int strings, bool vertical);
    void setKeys(const QList<Qt::Key> &keys);
    void setSong(const QString &path);
    void setBeatmap(const QString &jsonPath);
    void setSongName(const QString &name);
    void setPlayerName(const QString &name);
    void startGame();

signals:
    void backToMenu();
    void gameFinished(int score, const QString &songName, int durationSecs);

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void updateGame();
    void updateCountdown();
    void startFinishing();

private:
    int  m_stringCount;
    bool m_isVertical;

    enum GameState { Countdown, Playing, Paused, Finishing };
    GameState m_state;
    int       m_countdown;

    QList<Note> m_notes;
    int         m_score;
    int         m_combo;
    QString     m_lastResult;
    int         m_resultTimer;
    int         m_frame;
    int         m_durationSecs;
    int         m_finishFrame;

    QTimer *m_gameTimer;
    QTimer *m_countdownTimer;
    QTimer *m_maxDurationTimer;

    QMediaPlayer *m_player;
    QAudioOutput *m_audioOutput;
    QString       m_songPath;
    QString       m_songName;
    QString       m_playerName;

    BeatmapLoader m_beatmap;
    int m_gameTimeMs;
    int m_travelTimeMs;

    QList<Qt::Key> m_keys;

    const QList<QColor> m_colors = {
        QColor("#e74c3c"), QColor("#f1c40f"), QColor("#3498db"),
        QColor("#e67e22"), QColor("#2ecc71")
    };

    QWidget     *m_pauseWidget;
    QPushButton *m_continueBtn;
    QPushButton *m_exitBtn;

    void buildPauseMenu();
    void pauseGame();
    void resumeGame();
    void exitToMenuWithSave();

    void drawBackground(QPainter &p);
    void drawNeck(QPainter &p);
    void drawNotes(QPainter &p);
    void drawHitZone(QPainter &p);
    void drawHUD(QPainter &p);
    void drawCountdown(QPainter &p);
    void drawFinishAnimation(QPainter &p);
    float stringX(int stringIndex) const;

    void drawNormalNote(QPainter &p, float x, float y, int strIdx);
    void drawStarNote  (QPainter &p, float x, float y, int strIdx);
    void drawHoldNote  (QPainter &p, float x, float y, int strIdx, const Note &note);

    int              stringForKey(Qt::Key key) const;
    float            noteX(int stringIndex, float pos) const;
    static QPolygonF makeStarPolygon(float cx, float cy,
                                     float outerR, float innerR, int pts = 5);

    QList<HitEffect> m_hitEffects;
    void spawnHitEffect(float x, float y, int strIdx, bool isPerfect, bool isStar);
    void drawHitEffects(QPainter &p);
};

#endif // GAMESCREEN_H
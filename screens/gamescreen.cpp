#include "gamescreen.h"
#include <QPainter>
#include <QRandomGenerator>
#include <QKeyEvent>
#include <QResizeEvent>
#include <QFont>
#include <QDebug>

GameScreen::GameScreen(QWidget *parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    m_stringCount = 4; m_isVertical = true; m_score = 0; m_combo = 0;
    m_countdown = 3;   m_gameTimeMs = 0;    m_travelTimeMs = 1875;
    m_state = Countdown; m_frame = 0; m_resultTimer = 0;
    m_durationSecs = 0; m_finishFrame = 0; m_playerName = "Player";
    m_keys = {Qt::Key_A, Qt::Key_S, Qt::Key_D, Qt::Key_F, Qt::Key_G};

    m_player      = new QMediaPlayer(this);
    m_audioOutput = new QAudioOutput(this);
    m_player->setAudioOutput(m_audioOutput);
    m_audioOutput->setVolume(0.8f);

    connect(m_player, &QMediaPlayer::mediaStatusChanged, this,
            [this](QMediaPlayer::MediaStatus status) {
                if (status == QMediaPlayer::EndOfMedia && m_state == Playing) startFinishing();
            });

    m_gameTimer = new QTimer(this);
    m_gameTimer->setInterval(16);
    connect(m_gameTimer, &QTimer::timeout, this, &GameScreen::updateGame);

    m_countdownTimer = new QTimer(this);
    m_countdownTimer->setInterval(1000);
    connect(m_countdownTimer, &QTimer::timeout, this, &GameScreen::updateCountdown);

    m_maxDurationTimer = new QTimer(this);
    m_maxDurationTimer->setSingleShot(true);
    m_maxDurationTimer->setInterval(3 * 60 * 1000);
    connect(m_maxDurationTimer, &QTimer::timeout, this, &GameScreen::startFinishing);

    buildPauseMenu();
}

void GameScreen::buildPauseMenu() {
    m_pauseWidget = new QWidget(this);
    m_pauseWidget->hide();
    m_pauseWidget->setStyleSheet("background: rgba(0,0,0,0);");

    QVBoxLayout *lay = new QVBoxLayout(m_pauseWidget);
    lay->setAlignment(Qt::AlignCenter);
    lay->setSpacing(20);

    QLabel *titleLbl = new QLabel("ПАУЗА", m_pauseWidget);
    titleLbl->setStyleSheet("color:white; font-size:36px; font-weight:bold; background:transparent;");
    titleLbl->setAlignment(Qt::AlignCenter);

    QLabel *scoreLbl = new QLabel("", m_pauseWidget);
    scoreLbl->setObjectName("pauseScoreLabel");
    scoreLbl->setStyleSheet("color:#f1c40f; font-size:20px; background:transparent;");
    scoreLbl->setAlignment(Qt::AlignCenter);

    m_continueBtn = new QPushButton("Продолжить", m_pauseWidget);
    m_continueBtn->setFixedSize(260, 55);
    m_continueBtn->setStyleSheet(
        "QPushButton { background:#2ecc71; color:white; font-size:18px; border-radius:10px; font-weight:bold; }"
        "QPushButton:hover { background:#27ae60; } QPushButton:pressed { background:#1e8449; }");

    m_exitBtn = new QPushButton("Выйти (счёт сохранится)", m_pauseWidget);
    m_exitBtn->setFixedSize(260, 55);
    m_exitBtn->setStyleSheet(
        "QPushButton { background:#e94560; color:white; font-size:16px; border-radius:10px; font-weight:bold; }"
        "QPushButton:hover { background:#c73652; } QPushButton:pressed { background:#a02b41; }");

    lay->addWidget(titleLbl); lay->addWidget(scoreLbl); lay->addSpacing(10);
    lay->addWidget(m_continueBtn, 0, Qt::AlignCenter);
    lay->addWidget(m_exitBtn,     0, Qt::AlignCenter);

    connect(m_continueBtn, &QPushButton::clicked, this, &GameScreen::resumeGame);
    connect(m_exitBtn,     &QPushButton::clicked, this, &GameScreen::exitToMenuWithSave);
}

void GameScreen::pauseGame() {
    if (m_state != Playing) return;
    m_state = Paused;
    m_gameTimer->stop(); m_maxDurationTimer->stop(); m_player->pause();

    QLabel *scoreLbl = m_pauseWidget->findChild<QLabel*>("pauseScoreLabel");
    if (scoreLbl)
        scoreLbl->setText(QString("Счёт: %1   |   Время: %2:%3")
                              .arg(m_score)
                              .arg(m_durationSecs / 60, 2, 10, QChar('0'))
                              .arg(m_durationSecs % 60, 2, 10, QChar('0')));
    m_pauseWidget->setGeometry(0, 0, width(), height());
    m_pauseWidget->show(); m_pauseWidget->raise(); m_continueBtn->setFocus();
}

void GameScreen::resumeGame() {
    if (m_state != Paused) return;
    m_pauseWidget->hide(); m_state = Playing;
    int remainMs = (180 - m_durationSecs) * 1000;
    if (remainMs > 0) m_maxDurationTimer->start(remainMs);
    m_gameTimer->start(); m_player->play(); setFocus();
}

void GameScreen::exitToMenuWithSave() {
    m_pauseWidget->hide();
    m_gameTimer->stop(); m_maxDurationTimer->stop(); m_countdownTimer->stop(); m_player->stop();
    emit gameFinished(m_score, m_songName, m_durationSecs);
    emit backToMenu();
}

void GameScreen::startFinishing() {
    if (m_state == Finishing) return;
    m_state = Finishing; m_finishFrame = 0;
    m_gameTimer->stop(); m_maxDurationTimer->stop();
    for (int i = 0; i < 20; i++)
        QTimer::singleShot(i * 100, this, [this, i]() {
            m_audioOutput->setVolume(qMax(0.0f, 0.8f - i * 0.04f));
        });
    QTimer::singleShot(2000, this, [this]() { m_player->stop(); });
    m_gameTimer->start();
}

void GameScreen::setOptions(int strings, bool vertical) { m_stringCount = strings; m_isVertical = vertical; }
void GameScreen::setKeys(const QList<Qt::Key> &keys)    { m_keys = keys; }
void GameScreen::setSong(const QString &path)            { m_songPath = path; }
void GameScreen::setBeatmap(const QString &jsonPath)     { m_beatmap.load(jsonPath); }
void GameScreen::setSongName(const QString &name)        { m_songName = name; }
void GameScreen::setPlayerName(const QString &name)      { m_playerName = name; }

void GameScreen::startGame() {
    m_score = 0; m_combo = 0; m_countdown = 3; m_state = Countdown;
    m_lastResult = ""; m_frame = 0; m_resultTimer = 0;
    m_durationSecs = 0; m_finishFrame = 0;
    m_notes.clear(); m_hitEffects.clear(); m_beatmap.reset();
    m_gameTimeMs = -m_travelTimeMs;

    m_audioOutput->setVolume(0.8f);
    m_player->stop();
    m_player->setSource(QUrl::fromLocalFile(m_songPath));
    m_pauseWidget->hide();
    m_countdownTimer->start(); m_gameTimer->start(); setFocus();

    QTimer::singleShot(3000, this, [this]() {
        m_player->play();
        m_maxDurationTimer->start(3 * 60 * 1000);
    });
}

void GameScreen::updateCountdown() {
    if (--m_countdown <= 0) { m_countdownTimer->stop(); m_state = Playing; }
    update();
}

void GameScreen::updateGame() {
    if (m_state == Finishing) {
        if (++m_finishFrame >= 150) {
            m_gameTimer->stop(); m_state = Paused;
            emit gameFinished(m_score, m_songName, m_durationSecs);
            QTimer::singleShot(500, this, &GameScreen::backToMenu);
        }
        update(); return;
    }
    if (m_state != Playing) { update(); return; }

    m_frame++;
    if (m_resultTimer > 0) m_resultTimer--;
    if (m_frame % 60 == 0) m_durationSecs++;

    for (int i = m_hitEffects.size() - 1; i >= 0; i--) {
        HitEffect &fx = m_hitEffects[i];
        fx.life--;
        for (HitEffect::Particle &pt : fx.particles) { pt.x += pt.dx; pt.y += pt.dy; pt.dy += 0.3f; }
        if (fx.life <= 0) m_hitEffects.removeAt(i);
    }

    m_gameTimeMs = (m_player->playbackState() == QMediaPlayer::PlayingState)
                       ? static_cast<int>(m_player->position())
                       : m_gameTimeMs + 16;

    for (const BeatmapNote &bn : m_beatmap.update(m_gameTimeMs, m_travelTimeMs)) {
        Note note;
        note.string = bn.string; note.pos = 0.0f; note.active = true; note.hit = false;
        int rnd = QRandomGenerator::global()->bounded(100);
        if      (rnd < 15) { note.type = NOTE_STAR; }
        else if (rnd < 40) { note.type = NOTE_HOLD; note.holdTicks = 45; note.holdRemaining = 45; }
        else               { note.type = NOTE_NORMAL; }
        m_notes.append(note);
    }

    const float speed = 16.0f / static_cast<float>(m_travelTimeMs);
    for (int i = 0; i < m_notes.size(); i++) {
        Note &note = m_notes[i];
        if (note.holdActive) {
            note.holdRemaining--; note.pos += speed;
            if (m_frame % 6 == 0) m_score += 5 * (m_combo > 0 ? m_combo : 1);
            if (note.holdRemaining <= 0) {
                note.holdActive = false; note.active = false; note.hit = true; note.pos = 2.0f;
                m_lastResult = "HOLD DONE!"; m_resultTimer = 40; m_combo++;
            }
            continue;
        }
        note.pos += speed;
        if (note.pos > 1.0f && note.active) { note.active = false; m_combo = 0; m_lastResult = "Miss!"; m_resultTimer = 40; }
    }
    for (int i = m_notes.size() - 1; i >= 0; i--)
        if (m_notes[i].pos > 1.2f && !m_notes[i].holdActive) m_notes.removeAt(i);
    update();
}

int GameScreen::stringForKey(Qt::Key key) const {
    for (int i = 0; i < m_stringCount && i < m_keys.size(); i++)
        if (m_keys[i] == key) return i;
    return -1;
}

void GameScreen::keyPressEvent(QKeyEvent *event) {
    if (event->isAutoRepeat()) return;
    if (event->key() == Qt::Key_Escape) { if (m_state == Playing) pauseGame(); return; }
    if (m_state != Playing) return;

    int pressedString = stringForKey(static_cast<Qt::Key>(event->key()));
    if (pressedString == -1) return;

    bool found = false;
    for (int i = 0; i < m_notes.size(); i++) {
        Note &note = m_notes[i];
        if (note.string != pressedString || !note.active || note.hit) continue;
        float hitMin  = (note.type == NOTE_STAR) ? 0.86f : 0.82f;
        float hitMax  = (note.type == NOTE_STAR) ? 0.94f : 0.98f;
        if (note.pos < hitMin || note.pos > hitMax) continue;
        found = true;
        bool perfect  = (qAbs(note.pos - (hitMin + hitMax) / 2.0f) < (hitMax - hitMin) * 0.25f);
        if (note.type == NOTE_HOLD) {
            note.hit = true; note.holdActive = true;
            m_score += 15 * (m_combo > 0 ? m_combo : 1);
            m_lastResult = "HOLD!";
            spawnHitEffect(noteX(pressedString, 0.90f), height() * 0.90f, pressedString, false, false);
        } else if (note.type == NOTE_STAR) {
            note.active = false; note.hit = true;
            m_score += 50 * (m_combo + 1);
            m_lastResult = perfect ? "★ PERFECT!" : "★ GOOD!";
            spawnHitEffect(noteX(pressedString, 0.90f), height() * 0.90f, pressedString, perfect, true);
        } else {
            note.active = false; note.hit = true;
            m_score += (perfect ? 30 : 10) * (m_combo + 1);
            m_lastResult = perfect ? "Perfect!" : "Good!";
            spawnHitEffect(noteX(pressedString, 0.90f), height() * 0.90f, pressedString, perfect, false);
        }
        m_resultTimer = 40; m_combo++; break;
    }
    if (!found) { m_combo = 0; m_lastResult = "Miss!"; m_resultTimer = 40; }
    update();
}

void GameScreen::keyReleaseEvent(QKeyEvent *event) {
    if (m_state != Playing || event->isAutoRepeat()) return;
    int releasedString = stringForKey(static_cast<Qt::Key>(event->key()));
    if (releasedString == -1) return;
    for (Note &note : m_notes) {
        if (note.type != NOTE_HOLD || !note.holdActive || note.string != releasedString) continue;
        note.holdActive = false; note.active = false; note.pos = 2.0f;
        if (note.holdRemaining < note.holdTicks / 2) { m_lastResult = "HOLD OK"; m_combo++; }
        else                                         { m_lastResult = "Рано!";   m_combo = 0; }
        m_resultTimer = 40; break;
    }
    update();
}

void GameScreen::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    if (m_pauseWidget) m_pauseWidget->setGeometry(0, 0, width(), height());
}

void GameScreen::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    drawBackground(p); drawNeck(p); drawHitZone(p);
    drawNotes(p); drawHitEffects(p); drawHUD(p);
    if (m_state == Countdown) drawCountdown(p);
    if (m_state == Finishing) drawFinishAnimation(p);
}

void GameScreen::drawBackground(QPainter &p) { p.fillRect(rect(), QColor("#1a1a2e")); }

void GameScreen::drawNeck(QPainter &p) {
    float neckLeft = width() * 0.20f, neckRight = width() * 0.80f;
    p.fillRect(QRectF(neckLeft, 0, neckRight - neckLeft, height()), QColor("#16213e"));

    if (m_isVertical) {
        for (int i = 0; i < m_stringCount; i++) {
            QPen sp(m_colors[i]); sp.setWidth(2); p.setPen(sp);
            p.drawLine(QPointF(stringX(i), 0), QPointF(stringX(i), height()));
        }
        QPen fp(QColor(255,255,255,40)); fp.setWidth(1); p.setPen(fp);
        for (int i = 1; i <= 5; i++) p.drawLine(QPointF(neckLeft, height()*(i/6.0f)), QPointF(neckRight, height()*(i/6.0f)));
    } else {
        float tL = width()*0.35f, tR = width()*0.65f, bL = width()*0.05f, bR = width()*0.95f;
        QPolygonF neck;
        neck << QPointF(tL,0) << QPointF(tR,0) << QPointF(bR,height()) << QPointF(bL,height());
        p.setBrush(QColor("#16213e")); p.setPen(Qt::NoPen); p.drawPolygon(neck);
        for (int i = 0; i < m_stringCount; i++) {
            float t = (i+1.0f)/(m_stringCount+1);
            QPen sp(m_colors[i]); sp.setWidth(2); p.setPen(sp);
            p.drawLine(QPointF(tL+t*(tR-tL),0), QPointF(bL+t*(bR-bL),height()));
        }
        QPen fp(QColor(255,255,255,40)); fp.setWidth(1); p.setPen(fp);
        for (int i = 1; i <= 5; i++) {
            float t = i/6.0f;
            p.drawLine(QPointF(tL+t*(bL-tL),height()*t), QPointF(tR+t*(bR-tR),height()*t));
        }
    }
}

void GameScreen::drawHitZone(QPainter &p) {
    float y = height() * 0.90f;
    QPen hp(QColor(255,255,255,120)); hp.setWidth(3); p.setPen(hp);
    p.drawLine(QPointF(width()*0.20f,y), QPointF(width()*0.80f,y));
    for (int i = 0; i < m_stringCount; i++) {
        float  x = stringX(i);
        QColor c = m_colors[i]; c.setAlpha(150);
        p.setBrush(c); p.setPen(Qt::NoPen); p.drawEllipse(QPointF(x,y),20,20);
        p.setBrush(QColor("#1a1a2e"));       p.drawEllipse(QPointF(x,y),12,12);
    }
}

void GameScreen::drawNotes(QPainter &p) {
    for (const Note &note : m_notes) {
        if (!note.active && !note.holdActive) continue;
        float notePos = note.holdActive ? 0.90f : note.pos;
        float x = noteX(note.string, notePos), y = notePos * height();
        switch (note.type) {
        case NOTE_NORMAL: drawNormalNote(p, x, y, note.string); break;
        case NOTE_STAR:   drawStarNote  (p, x, y, note.string); break;
        case NOTE_HOLD:   drawHoldNote  (p, x, y, note.string, note); break;
        }
    }
}

void GameScreen::drawNormalNote(QPainter &p, float x, float y, int strIdx) {
    QColor c = m_colors[strIdx];
    p.setBrush(QColor(0,0,0,60)); p.setPen(Qt::NoPen); p.drawEllipse(QPointF(x+2,y+2),22,22);
    p.setBrush(c);                                       p.drawEllipse(QPointF(x,y),22,22);
    p.setBrush(QColor(255,255,255,80));                  p.drawEllipse(QPointF(x-6,y-6),8,8);
    QPen bp(Qt::white); bp.setWidth(2); p.setPen(bp); p.setBrush(Qt::NoBrush); p.drawEllipse(QPointF(x,y),22,22);
}

void GameScreen::drawStarNote(QPainter &p, float x, float y, int strIdx) {
    QColor base = m_colors[strIdx];
    float  glow = qAbs(qSin(m_frame * 0.15f));
    for (int g = 3; g >= 1; g--) {
        QColor gc = base; gc.setAlpha((int)(35 * glow));
        p.setPen(Qt::NoPen); p.setBrush(gc);
        p.drawPolygon(makeStarPolygon(x, y, 25.0f + g*7.0f*glow, (25.0f + g*7.0f*glow)*0.45f));
    }
    p.setPen(Qt::NoPen); p.setBrush(QColor(0,0,0,70)); p.drawPolygon(makeStarPolygon(x+2,y+2,23,9));
    p.setBrush(base.lighter(140)); p.setPen(QPen(Qt::white,2.0f)); p.drawPolygon(makeStarPolygon(x,y,23,9));
    p.setPen(Qt::NoPen); p.setBrush(QColor(255,255,255,160)); p.drawEllipse(QPointF(x-5,y-6),5,4);
}

void GameScreen::drawHoldNote(QPainter &p, float x, float y, int strIdx, const Note &note) {
    QColor base     = m_colors[strIdx];
    float  fraction = note.holdActive ? (float)note.holdRemaining / note.holdTicks : 1.0f;
    float  tailPos  = (note.holdActive ? 0.90f : note.pos) - fraction * 0.15f;

    if (fraction > 0.01f && tailPos >= 0.0f) {
        float tx1 = noteX(strIdx, tailPos), ty1 = tailPos * height(), ty2 = y - 22.0f;
        QColor bc = note.holdActive ? QColor(100,255,100,220) : base.lighter(120);
        p.setPen(QPen(QColor(0,0,0,80), 18, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(tx1,ty1), QPointF(x,ty2));
        p.setPen(QPen(bc, 14, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(tx1,ty1), QPointF(x,ty2));
    }

    p.setPen(Qt::NoPen); p.setBrush(QColor(0,0,0,60)); p.drawEllipse(QPointF(x+2,y+2),24,24);
    p.setBrush(base); p.setPen(QPen(Qt::white,3.0f));   p.drawEllipse(QPointF(x,y),24,24);
    p.setBrush(base.darker(150)); p.setPen(QPen(base.lighter(130),2.0f)); p.drawEllipse(QPointF(x,y),14,14);
    p.setPen(Qt::white); p.setFont(QFont("Arial",10,QFont::Bold));
    p.drawText(QRectF(x-8,y-7,16,14), Qt::AlignCenter, "▼");
}

void GameScreen::drawHUD(QPainter &p) {
    p.setPen(Qt::white); p.setFont(QFont("Arial",24,QFont::Bold));
    p.drawText(QRectF(10,10,200,40), Qt::AlignLeft, "Счёт: " + QString::number(m_score));

    p.setFont(QFont("Arial",16)); p.setPen(QColor(200,200,200));
    p.drawText(QRectF(width()-100,10,90,30), Qt::AlignRight,
               QString("%1:%2").arg(m_durationSecs/60,2,10,QChar('0')).arg(m_durationSecs%60,2,10,QChar('0')));

    int remaining = 180 - m_durationSecs;
    if (remaining <= 30 && remaining > 0) {
        p.setFont(QFont("Arial",13,QFont::Bold)); p.setPen(QColor(255,80,80));
        p.drawText(QRectF(width()-130,40,120,25), Qt::AlignRight, QString("⏰ %1 сек").arg(remaining));
    }
    if (m_combo > 1) {
        p.setFont(QFont("Arial",20,QFont::Bold)); p.setPen(QColor("#f1c40f"));
        p.drawText(QRectF(10,55,200,35), Qt::AlignLeft, "x" + QString::number(m_combo) + " КОМБО!");
    }
    if (!m_lastResult.isEmpty() && m_resultTimer > 0) {
        p.setFont(QFont("Arial",32,QFont::Bold));
        if      (m_lastResult.contains("Perfect") || m_lastResult.contains("PERFECT")) p.setPen(QColor("#2ecc71"));
        else if (m_lastResult.contains("Good")    || m_lastResult.contains("HOLD"))    p.setPen(QColor("#f1c40f"));
        else                                                                            p.setPen(QColor("#e74c3c"));
        p.drawText(QRectF(0,height()*0.65f,width(),50), Qt::AlignCenter, m_lastResult);
    }
    p.setFont(QFont("Arial",12));
    for (int i = 0; i < m_stringCount && i < m_keys.size(); i++) {
        p.setPen(Qt::white);
        p.drawText(QRectF(stringX(i)-10, height()*0.90f+25, 20, 20),
                   Qt::AlignCenter, QKeySequence(m_keys[i]).toString());
    }
}

void GameScreen::drawCountdown(QPainter &p) {
    p.fillRect(rect(), QColor(0,0,0,150));
    p.setFont(QFont("Arial",120,QFont::Bold)); p.setPen(QColor("#e94560"));
    p.drawText(rect(), Qt::AlignCenter, QString::number(m_countdown));
    p.setFont(QFont("Arial",24)); p.setPen(Qt::white);
    p.drawText(QRectF(0,height()*0.25f,width(),50), Qt::AlignCenter, "Приготовьтесь!");
}

void GameScreen::drawFinishAnimation(QPainter &p) {
    float t = static_cast<float>(m_finishFrame) / 150.0f;
    p.fillRect(rect(), QColor(0, 0, 0, (int)(qMin(1.0f, t * 2.0f) * 160.0f)));

    if (m_finishFrame > 20) {
        float textT  = qMin(1.0f, (m_finishFrame - 20) / 60.0f);
        float alpha  = (t > 0.75f) ? qMax(0.0f, (1.0f - t) * 4.0f) : textT;
        p.setFont(QFont("Arial", 60 + (int)(textT * 36), QFont::Black));
        p.setPen(QColor(0, 0, 0, (int)(alpha * 200)));
        p.drawText(QRectF(4, height()*0.35f+4, width(), 100), Qt::AlignCenter, "FINISH");
        p.setPen(QColor(255, (int)(215*textT+255*(1.0f-textT)), (int)(50*textT), (int)(alpha*255)));
        p.drawText(QRectF(0, height()*0.35f, width(), 100), Qt::AlignCenter, "FINISH");

        if (m_finishFrame > 60) {
            float scoreT = qMin(1.0f, (m_finishFrame - 60) / 40.0f);
            p.setFont(QFont("Arial", 28, QFont::Bold));
            p.setPen(QColor(255, 255, 255, (int)(scoreT * alpha * 255)));
            p.drawText(QRectF(0, height()*0.55f, width(), 50), Qt::AlignCenter, QString("Счёт: %1").arg(m_score));
        }
    }
    if (m_finishFrame > 30 && m_finishFrame < 120) {
        float sparkAlpha = qSin((m_finishFrame - 30) * M_PI / 90.0f);
        for (int i = 0; i < 8; i++) {
            float angle = m_finishFrame * 0.05f + i * M_PI * 2 / 8;
            float r     = 80.0f + i * 15.0f;
            QColor sc(255, 215, 0, (int)(sparkAlpha * 200));
            p.setPen(Qt::NoPen); p.setBrush(sc);
            p.drawPolygon(makeStarPolygon(width()/2.0f + qCos(angle)*r,
                                          height()*0.45f + qSin(angle)*r*0.4f, 8, 3));
        }
    }
}

float GameScreen::stringX(int idx) const {
    if (m_isVertical) {
        float L = width()*0.20f, R = width()*0.80f;
        return L + (R-L)/(m_stringCount+1) * (idx+1);
    }
    float t  = (idx+1.0f)/(m_stringCount+1);
    float tL = width()*0.35f, tR = width()*0.65f, bL = width()*0.05f, bR = width()*0.95f;
    return (tL + 0.90f*(bL-tL)) + t * ((tR + 0.90f*(bR-tR)) - (tL + 0.90f*(bL-tL)));
}

float GameScreen::noteX(int idx, float pos) const {
    if (m_isVertical) return stringX(idx);
    float t  = (idx+1.0f)/(m_stringCount+1);
    float tL = width()*0.35f, tR = width()*0.65f, bL = width()*0.05f, bR = width()*0.95f;
    return (tL + t*(tR-tL)) + pos * ((bL + t*(bR-bL)) - (tL + t*(tR-tL)));
}

void GameScreen::spawnHitEffect(float x, float y, int strIdx, bool isPerfect, bool isStar) {
    HitEffect fx;
    fx.x = x; fx.y = y; fx.stringIdx = strIdx; fx.isPerfect = isPerfect; fx.isStar = isStar;
    fx.maxLife = isPerfect ? 35 : 25; fx.life = fx.maxLife;
    int count = isStar ? 18 : isPerfect ? 14 : 8;
    for (int i = 0; i < count; i++) {
        HitEffect::Particle pt;
        float angle = QRandomGenerator::global()->generateDouble() * 2.0f * M_PI;
        float speed = 2.0f + QRandomGenerator::global()->generateDouble() * 5.0f;
        pt.dx = qCos(angle)*speed; pt.dy = qSin(angle)*speed - 2.0f; pt.x = 0; pt.y = 0;
        pt.size = 3.0f + QRandomGenerator::global()->generateDouble() * 4.0f;
        fx.particles.append(pt);
    }
    m_hitEffects.append(fx);
}

void GameScreen::drawHitEffects(QPainter &p) {
    for (const HitEffect &fx : m_hitEffects) {
        float  t    = (float)fx.life / fx.maxLife;
        QColor base = fx.isStar ? QColor(255,220,50) : m_colors[fx.stringIdx];

        QColor flash = base.lighter(160); flash.setAlpha((int)(180*t*t));
        p.setPen(Qt::NoPen); p.setBrush(flash);
        p.drawEllipse(QPointF(fx.x,fx.y), 10.0f+(1.0f-t)*45.0f, 10.0f+(1.0f-t)*45.0f);

        if (fx.isPerfect || fx.isStar) {
            QColor rc = fx.isStar ? QColor(255,255,100) : Qt::white; rc.setAlpha((int)(200*t));
            p.setBrush(Qt::NoBrush); p.setPen(QPen(rc,2.5f));
            p.drawEllipse(QPointF(fx.x,fx.y), 15.0f+(1.0f-t)*50.0f, 15.0f+(1.0f-t)*50.0f);
        }
        p.setPen(Qt::NoPen);
        for (int pi = 0; pi < fx.particles.size(); pi++) {
            const HitEffect::Particle &pt = fx.particles[pi];
            QColor pc = base.lighter(120+(int)(40*t)); pc.setAlpha((int)(255*t));
            p.setBrush(pc);
            float r = pt.size * t;
            if (fx.isStar && pi%3==0) {
                p.setBrush(QColor(255,255,100,(int)(220*t)));
                p.drawPolygon(makeStarPolygon(fx.x+pt.x, fx.y+pt.y, r*1.5f, r*0.6f));
            } else {
                p.drawEllipse(QPointF(fx.x+pt.x, fx.y+pt.y), r, r);
            }
        }
        if (fx.isPerfect && fx.life > fx.maxLife-20) {
            float age = 1.0f-(float)(fx.life-(fx.maxLife-20))/20.0f;
            float ty  = fx.y - 30.0f - age*25.0f;
            QString lbl = fx.isStar ? "★ PERFECT!" : "PERFECT!";
            p.setFont(QFont("Arial", fx.isStar?16:14, QFont::Bold));
            p.setPen(QColor(0,0,0,(int)(180*t)));
            p.drawText(QRectF(fx.x-70+1,ty+1,140,24), Qt::AlignHCenter, lbl);
            QColor tc = fx.isStar ? QColor(255,230,80) : Qt::white; tc.setAlpha((int)(255*t));
            p.setPen(tc);
            p.drawText(QRectF(fx.x-70,ty,140,24), Qt::AlignHCenter, lbl);
        }
    }
}

QPolygonF GameScreen::makeStarPolygon(float cx, float cy, float outerR, float innerR, int pts) {
    QPolygonF poly;
    for (int i = 0; i < pts*2; i++) {
        float r = (i%2==0) ? outerR : innerR;
        poly << QPointF(cx + r*qCos(float(i)*M_PI/pts - M_PI_2),
                        cy + r*qSin(float(i)*M_PI/pts - M_PI_2));
    }
    return poly;
}
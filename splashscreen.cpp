#include "splashscreen.h"
#include <QPainter>
#include <QKeyEvent>
#include <QtMath>

SplashScreen::SplashScreen(QWidget *parent) : QWidget(parent) {
    setFixedSize(800, 600);
    setWindowTitle("Guitar Hero Qt");
    m_frame    = 0;
    m_finished = false;
    setMouseTracking(true);
    m_animTimer = new QTimer(this);
    m_animTimer->setInterval(16);
    connect(m_animTimer, &QTimer::timeout, this, &SplashScreen::animate);
    m_animTimer->start();
    setFocusPolicy(Qt::StrongFocus);
    setFocus();
}

void SplashScreen::goToMenu() {
    if (m_finished) return;
    m_finished = true;
    m_animTimer->stop();
    emit finished();
}

void SplashScreen::animate()           { m_frame++; update(); }
void SplashScreen::keyPressEvent(QKeyEvent *event)   { Q_UNUSED(event); goToMenu(); }
void SplashScreen::mousePressEvent(QMouseEvent *event) { Q_UNUSED(event); goToMenu(); }

void SplashScreen::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    drawBackground(p);
    drawStrings(p);
    drawNotes(p);
    drawTitle(p);
    drawHint(p);
}

void SplashScreen::drawBackground(QPainter &p) {
    p.fillRect(rect(), QColor("#0d0d1a"));
    p.setPen(Qt::NoPen);
    for (int i = 0; i < 80; i++) {
        int   x       = (i * 137 + 50)  % width();
        int   y       = (i * 211 + 100) % height();
        int   alpha   = 100 + (int)(qSin((m_frame + i * 7) * 0.05f) * 80);
        int   size    = (i % 3 == 0) ? 2 : 1;
        p.setBrush(QColor(255, 255, 255, alpha));
        p.drawEllipse(x, y, size, size);
    }
}

void SplashScreen::drawStrings(QPainter &p) {
    QList<QColor> colors = {QColor("#e74c3c"), QColor("#f1c40f"),
                            QColor("#3498db"), QColor("#e67e22"), QColor("#2ecc71")};
    for (int i = 0; i < 5; i++) {
        float x     = width() * (i + 1) / 6.0f;
        int   alpha = 60 + (int)(qSin(m_frame * 0.04f + i * 0.8f) * 40);
        QColor c    = colors[i];
        c.setAlpha(alpha);
        QPen pen(c); pen.setWidth(2); p.setPen(pen);
        p.drawLine(QPointF(x, 0), QPointF(x, height()));
    }
}

void SplashScreen::drawNotes(QPainter &p) {
    QList<QColor> colors = {QColor("#e74c3c"), QColor("#f1c40f"), QColor("#3498db"),
                            QColor("#e67e22"), QColor("#2ecc71")};
    for (int i = 0; i < 10; i++) {
        float x        = width() * ((i % 5) + 1) / 6.0f;
        float progress = ((m_frame * (1 + i % 3) + i * 60) % 600) / 600.0f;
        float y        = height() * (1.0f - progress);
        int   alpha    = (progress > 0.8f)
                        ? (int)((1.0f - progress) * 5 * 200)
                        : (int)(progress * 200);
        QColor c = colors[i % 5]; c.setAlpha(alpha);
        p.setBrush(c); p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(x, y), 18, 18);
        p.setBrush(QColor(255, 255, 255, alpha / 3));
        p.drawEllipse(QPointF(x - 5, y - 5), 6, 6);
    }
}

void SplashScreen::drawTitle(QPainter &p) {
    int fontSize = 58 + (int)(qSin(m_frame * 0.03f) * 3);
    p.setFont(QFont("Arial", fontSize, QFont::Bold));
    p.setPen(QColor(0, 0, 0, 150));
    p.drawText(QRectF(4, height() * 0.32f + 4, width(), 80), Qt::AlignCenter, "GUITAR HERO");
    p.setPen(QColor("#e94560"));
    p.drawText(QRectF(0, height() * 0.32f, width(), 80), Qt::AlignCenter, "GUITAR HERO");
    p.setFont(QFont("Arial", 18));
    p.setPen(QColor(255, 255, 255, 180));
    p.drawText(QRectF(0, height() * 0.32f + 90, width(), 40), Qt::AlignCenter, "Qt Edition");
}

void SplashScreen::drawHint(QPainter &p) {
    if ((m_frame / 30) % 2 == 0) {
        p.setFont(QFont("Arial", 14));
        p.setPen(QColor(255, 255, 255, 160));
        p.drawText(QRectF(0, height() * 0.85f, width(), 30),
                   Qt::AlignCenter, "Нажмите любую клавишу или кликните...");
    }
}
// ============================================================
// ФАЙЛ: note_types.h
// ЧТО ДЕЛАЕТ: Определяет типы нот для Guitar Hero
// НОВЫЕ ТИПЫ:
//   - Normal — обычная нота (круг)
//   - Star   — звёздная нота (меньше радиус, больше очков, светится)
//   - Hold   — удерживаемая нота (нужно держать клавишу)
// ============================================================
#ifndef NOTE_TYPES_H
#define NOTE_TYPES_H

#include <QPainter>
#include <QColor>
#include <QtMath>

// ── Тип ноты ────────────────────────────────────────────────
enum NoteType {
    NOTE_NORMAL = 0,   // обычная нота — круг
    NOTE_STAR   = 1,   // звёздная нота — звезда, светится, точный радиус
    NOTE_HOLD   = 2    // удерживаемая нота — нужно держать клавишу
};

// ── Структура одной ноты ─────────────────────────────────────
struct Note {
    int       stringIndex;  // номер струны (0..N-1)
    float     pos;          // позиция 0.0 (верх) .. 1.0 (зона попадания)
    bool      active;       // нота ещё "живая" (не пропущена)
    bool      hit;          // нота была успешно нажата
    NoteType  type;         // тип ноты (Normal / Star / Hold)

    // ── Поля только для Hold-нот ──────────────────────────
    float     holdLength;   // длина хвоста (в единицах pos, например 0.3)
    bool      holdActive;   // игрок сейчас удерживает эту ноту?
    float     holdProgress; // сколько хвоста уже удержано (0.0..holdLength)
    bool      holdCompleted;// удержание завершено успешно?

    // ── Конструктор — создаёт обычную ноту ───────────────
    Note()
        : stringIndex(0)
        , pos(0.0f)
        , active(true)
        , hit(false)
        , type(NOTE_NORMAL)
        , holdLength(0.0f)
        , holdActive(false)
        , holdProgress(0.0f)
        , holdCompleted(false)
    {}

    // ── Очки за ноту ──────────────────────────────────────
    // Normal: 100 очков
    // Star:   300 очков (и только если попал точно)
    // Hold:   150 + 50 за каждый удержанный фрейм
    int baseScore() const {
        switch (type) {
            case NOTE_NORMAL: return 100;
            case NOTE_STAR:   return 300;
            case NOTE_HOLD:   return 150;
        }
        return 100;
    }

    // ── Радиус зоны попадания (в единицах pos) ───────────
    // Чем меньше — тем сложнее попасть
    // Normal: 0.06 (стандартный)
    // Star:   0.03 (точность нужна вдвое выше)
    // Hold:   0.07 (чуть больше чем Normal)
    float hitRadius() const {
        switch (type) {
            case NOTE_NORMAL: return 0.06f;
            case NOTE_STAR:   return 0.03f;
            case NOTE_HOLD:   return 0.07f;
        }
        return 0.06f;
    }
};

// ── Цвета струн (5 струн) ───────────────────────────────────
static const QColor STRING_COLORS[5] = {
    QColor(220, 60,  60),   // 0 — красный
    QColor(220, 200, 50),   // 1 — жёлтый
    QColor(50,  130, 220),  // 2 — синий
    QColor(220, 110, 50),   // 3 — оранжевый
    QColor(60,  200, 60),   // 4 — зелёный
};

// ── Функция рисования звезды ─────────────────────────────────
// cx, cy — центр; outerR — внешний радиус; innerR — внутренний радиус
// points — количество лучей (обычно 5)
inline QPolygonF starPolygon(float cx, float cy, float outerR,
                              float innerR, int points = 5)
{
    QPolygonF poly;
    for (int i = 0; i < points * 2; i++) {
        // Чередуем внешний и внутренний радиус
        float r = (i % 2 == 0) ? outerR : innerR;
        // Угол: начинаем с -90° чтобы звезда была вершиной вверх
        float angle = (static_cast<float>(i) * M_PI / points) - M_PI_2;
        poly << QPointF(cx + r * qCos(angle), cy + r * qSin(angle));
    }
    return poly;
}

// ── Функция рисования ноты ───────────────────────────────────
// Вызывается из paintEvent в gamescreen.cpp
// x, y     — центр ноты на экране (в пикселях)
// radius   — радиус ноты на экране (в пикселях)
// note     — сама нота
// frame    — номер кадра (для анимации свечения)
// hitZoneY — Y-координата зоны попадания (для хвоста Hold-ноты)
inline void drawNote(QPainter &p, float x, float y, float radius,
                     const Note &note, int frame, float hitZoneY)
{
    if (!note.active && !note.holdActive) return;

    QColor baseColor = STRING_COLORS[note.stringIndex];

    switch (note.type) {

    // ─────────────────────────────────────────────────────────
    case NOTE_NORMAL: {
        // Обычная нота — закрашенный круг с белым контуром
        // Тень
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 80));
        p.drawEllipse(QPointF(x + 2, y + 2), radius, radius);

        // Заливка
        QRadialGradient grad(x - radius * 0.3f, y - radius * 0.3f, radius * 1.2f);
        grad.setColorAt(0.0, baseColor.lighter(160));
        grad.setColorAt(1.0, baseColor.darker(130));
        p.setBrush(grad);

        // Контур
        p.setPen(QPen(Qt::white, 2.5f));
        p.drawEllipse(QPointF(x, y), radius, radius);

        // Блик (маленький белый кружок)
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 120));
        p.drawEllipse(QPointF(x - radius * 0.3f, y - radius * 0.35f),
                      radius * 0.25f, radius * 0.2f);
        break;
    }

    // ─────────────────────────────────────────────────────────
    case NOTE_STAR: {
        // Звёздная нота — звезда + свечение

        // Внешнее свечение (несколько концентрических полупрозрачных звёзд)
        float glowPulse = 0.7f + 0.3f * qSin(frame * 0.2f);
        for (int g = 3; g >= 1; g--) {
            float glowR = radius * (1.0f + g * 0.4f) * glowPulse;
            QColor glowColor = baseColor;
            glowColor.setAlpha(40 * g / 3);
            p.setPen(Qt::NoPen);
            p.setBrush(glowColor);
            p.drawPolygon(starPolygon(x, y, glowR, glowR * 0.45f));
        }

        // Основная звезда
        QColor starColor = baseColor.lighter(140);
        float outerR = radius * 1.1f;
        float innerR = radius * 0.45f;

        // Тень звезды
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 80));
        p.drawPolygon(starPolygon(x + 2, y + 2, outerR, innerR));

        // Заливка звезды градиентом
        QRadialGradient grad(x, y, outerR);
        grad.setColorAt(0.0, starColor);
        grad.setColorAt(0.6, baseColor);
        grad.setColorAt(1.0, baseColor.darker(120));
        p.setBrush(grad);
        p.setPen(QPen(Qt::white, 2.0f));
        p.drawPolygon(starPolygon(x, y, outerR, innerR));

        // Центральный блик
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 180));
        p.drawEllipse(QPointF(x - radius * 0.2f, y - radius * 0.25f),
                      radius * 0.2f, radius * 0.15f);

        // "300" текст рядом (подсказка игроку)
        p.setPen(QColor(255, 255, 200, 160));
        p.setFont(QFont("Arial", qMax(8, (int)(radius * 0.6f)), QFont::Bold));
        p.drawText(QRect(x + radius, y - radius, 50, 20), "★300");
        break;
    }

    // ─────────────────────────────────────────────────────────
    case NOTE_HOLD: {
        // Hold-нота — круг + хвост вниз до зоны попадания

        // Хвост (рисуем ДО кружка, чтобы кружок был поверх)
        if (hitZoneY > y) {
            float tailWidth = radius * 0.7f;
            float tailTop   = y;                // начало хвоста (под кружком)
            float tailBot   = hitZoneY;         // конец хвоста (зона попадания)

            // Граница хвоста (контур)
            p.setPen(QPen(baseColor.lighter(130), tailWidth + 4, Qt::SolidLine,
                          Qt::RoundCap));
            p.drawLine(QPointF(x, tailTop), QPointF(x, tailBot));

            // Заливка хвоста
            if (note.holdActive) {
                // Если нота удерживается — хвост светится
                float glowPulse2 = 0.8f + 0.2f * qSin(frame * 0.3f);
                p.setPen(QPen(QColor(255, 255, 255, 180 * glowPulse2),
                              tailWidth, Qt::SolidLine, Qt::RoundCap));
            } else {
                p.setPen(QPen(QColor(baseColor.red(), baseColor.green(), baseColor.blue(), 150),
                              tailWidth, Qt::SolidLine, Qt::RoundCap));
            }
            p.drawLine(QPointF(x, tailTop), QPointF(x, tailBot));

            // Прогресс удержания (зелёная полоска поверх хвоста)
            if (note.holdActive && note.holdProgress > 0) {
                float progLen = (note.holdProgress / note.holdLength) * (tailBot - tailTop);
                p.setPen(QPen(QColor(100, 255, 100, 200), tailWidth * 0.5f,
                              Qt::SolidLine, Qt::RoundCap));
                p.drawLine(QPointF(x, tailTop), QPointF(x, tailTop + progLen));
            }

            // Конец хвоста — маленький кружок
            p.setPen(Qt::NoPen);
            p.setBrush(baseColor.lighter(120));
            p.drawEllipse(QPointF(x, tailBot), radius * 0.5f, radius * 0.5f);
        }

        // Головка Hold-ноты (большой кружок)
        QRadialGradient grad(x - radius * 0.3f, y - radius * 0.3f, radius * 1.2f);
        grad.setColorAt(0.0, baseColor.lighter(180));
        grad.setColorAt(1.0, baseColor.darker(110));
        p.setBrush(grad);

        // Контур — двойной (белый + цветной)
        p.setPen(QPen(Qt::white, 3.0f));
        p.drawEllipse(QPointF(x, y), radius * 1.1f, radius * 1.1f);
        p.setPen(QPen(baseColor, 1.5f));
        p.drawEllipse(QPointF(x, y), radius * 1.1f, radius * 1.1f);

        // Значок "удержи" внутри ноты
        p.setPen(QPen(Qt::white, 2.0f));
        p.setFont(QFont("Arial", qMax(7, (int)(radius * 0.5f)), QFont::Bold));
        p.drawText(QRect(x - radius, y - radius * 0.6f, radius * 2, radius * 1.2f),
                   Qt::AlignCenter, "▼▼");
        break;
    }

    } // end switch
}

#endif // NOTE_TYPES_H

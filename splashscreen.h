#ifndef SPLASHSCREEN_H
#define SPLASHSCREEN_H

#include <QWidget>
#include <QTimer>
#include <QKeyEvent>
#include <QMouseEvent>

class SplashScreen : public QWidget {
    Q_OBJECT
public:
    explicit SplashScreen(QWidget *parent = nullptr);

signals:
    void finished();

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private slots:
    void animate();

private:
    QTimer *m_animTimer;
    int     m_frame;
    bool    m_finished;

    void goToMenu();
    void drawBackground(QPainter &p);
    void drawStrings(QPainter &p);
    void drawNotes(QPainter &p);
    void drawTitle(QPainter &p);
    void drawHint(QPainter &p);
};

#endif // SPLASHSCREEN_H
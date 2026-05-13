#include "menuscreen.h"
#include <QVBoxLayout>
#include <QApplication>

MenuScreen::MenuScreen(QWidget *parent) : QWidget(parent) {
    setStyleSheet("background-color: #1a1a2e;");

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(15);

    QLabel *title = new QLabel("🎸 GUITAR HERO", this);
    title->setStyleSheet("color:#e94560; font-size:48px; font-weight:bold;");
    title->setAlignment(Qt::AlignCenter);

    QLabel *songLabel = new QLabel("Выберите песню:", this);
    songLabel->setStyleSheet("color:white; font-size:16px;");
    songLabel->setAlignment(Qt::AlignCenter);

    songSelector = new QComboBox(this);
    songSelector->addItem("🎵 AC/DC — Demon Fire");
    songSelector->addItem("🎵 AC/DC — It's A Long Way To The Top");
    songSelector->addItem("🎵 ABBA — Chiquitita");
    songSelector->setFixedWidth(350);
    songSelector->setStyleSheet("font-size:14px; padding:5px; background:#16213e; color:white;");

    auto makeBtn = [&](const QString &text) {
        QPushButton *btn = new QPushButton(text, this);
        btn->setFixedSize(250, 55);
        btn->setStyleSheet(
            "QPushButton { background:#e94560; color:white; font-size:18px; border-radius:10px; }"
            "QPushButton:hover { background:#c73652; }");
        return btn;
    };

    QPushButton *playBtn    = makeBtn("▶️  Играть");
    QPushButton *optionsBtn = makeBtn("⚙️  Настройки");
    QPushButton *recordsBtn = makeBtn("🏆  Рекорды");
    QPushButton *exitBtn    = makeBtn("✖️  Выход");

    layout->addWidget(title);
    layout->addSpacing(10);
    layout->addWidget(songLabel);
    layout->addWidget(songSelector, 0, Qt::AlignCenter);
    layout->addSpacing(10);
    layout->addWidget(playBtn,    0, Qt::AlignCenter);
    layout->addWidget(optionsBtn, 0, Qt::AlignCenter);
    layout->addWidget(recordsBtn, 0, Qt::AlignCenter);
    layout->addWidget(exitBtn,    0, Qt::AlignCenter);

    connect(playBtn,    &QPushButton::clicked, this, &MenuScreen::playClicked);
    connect(optionsBtn, &QPushButton::clicked, this, &MenuScreen::optionsClicked);
    connect(recordsBtn, &QPushButton::clicked, this, &MenuScreen::recordsClicked);
    connect(exitBtn,    &QPushButton::clicked, qApp, &QApplication::quit);
}

QString MenuScreen::selectedSong()      const { return songSelector->currentText(); }
int     MenuScreen::selectedSongIndex() const { return songSelector->currentIndex(); }
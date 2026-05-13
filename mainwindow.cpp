#include "mainwindow.h"
#include "screens/menuscreen.h"
#include "screens/gamescreen.h"
#include "screens/optionsscreen.h"
#include "screens/recordsscreen.h"
#include <QFile>
#include <QCoreApplication>

MainWindow::MainWindow(QWidget *parent): QMainWindow(parent)
{
    setFixedSize(800, 600);
    setWindowTitle("Guitar Hero Qt");

    stack = new QStackedWidget(this);
    setCentralWidget(stack);

    menuScreen    = new MenuScreen(this);
    gameScreen    = new GameScreen(this);
    optionsScreen = new OptionsScreen(this);
    recordsScreen = new RecordsScreen(this);

    stack->addWidget(menuScreen);
    stack->addWidget(gameScreen);
    stack->addWidget(optionsScreen);
    stack->addWidget(recordsScreen);

    connect(menuScreen,    &MenuScreen::playClicked,    this, &MainWindow::showGame);
    connect(menuScreen,    &MenuScreen::optionsClicked, this, &MainWindow::showOptions);
    connect(menuScreen,    &MenuScreen::recordsClicked, this, &MainWindow::showRecords);
    connect(gameScreen,    &GameScreen::backToMenu,     this, &MainWindow::showMenu);
    connect(optionsScreen, &OptionsScreen::backToMenu,  this, &MainWindow::showMenu);
    connect(recordsScreen, &RecordsScreen::backToMenu,  this, &MainWindow::showMenu);
    connect(gameScreen, &GameScreen::gameFinished,
            this, [this](int score, const QString &song, int duration) {
                recordsScreen->addRecord(
                    optionsScreen->playerName(),
                    score,
                    duration,
                    song,
                    optionsScreen->difficulty()
                    );
            });

    showMenu();
}

void MainWindow::showMenu() {
    stack->setCurrentIndex(0);
}

void MainWindow::showGame()
{
    int  strings  = optionsScreen->stringCount();
    bool vertical = optionsScreen->isVertical();
    int  songIdx  = menuScreen->selectedSongIndex();
    int  diffIdx  = optionsScreen->difficulty();

    gameScreen->setKeys(optionsScreen->keysForStrings());
    gameScreen->setPlayerName(optionsScreen->playerName());

    QStringList songNames = {"AC/DC — Demon Fire",
                             "AC/DC — Long Way To The Top",
                             "ABBA — Chiquitita"};
    gameScreen->setSongName(songNames.value(songIdx, "Unknown"));

    QStringList beatmaps[3] = {
        { ":/assets/beatmaps/demon_fire_easy.json",
         ":/assets/beatmaps/demon_fire_medium.json",
         ":/assets/beatmaps/demon_fire_hard.json" },
        { ":/assets/beatmaps/long_way_top_easy.json",
         ":/assets/beatmaps/long_way_top_medium.json",
         ":/assets/beatmaps/long_way_top_hard.json" },
        { ":/assets/beatmaps/chiquitita_easy.json",
         ":/assets/beatmaps/chiquitita_medium.json",
         ":/assets/beatmaps/chiquitita_hard.json" }
    };

    QString dir = QCoreApplication::applicationDirPath();
    QStringList songs = {
        dir + "/demon_fire.opus",
        dir + "/long_way_top.opus",
        dir + "/chiquitita.opus"
    };

    gameScreen->setOptions(strings, vertical);
    gameScreen->setBeatmap(beatmaps[songIdx][diffIdx]);
    gameScreen->setSong(songs[songIdx]);

    stack->setCurrentIndex(1);
    gameScreen->startGame();
}

void MainWindow::showOptions() {
    stack->setCurrentIndex(2);
}

void MainWindow::showRecords()
{
    recordsScreen->loadRecords();
    stack->setCurrentIndex(3);
}
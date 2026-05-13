#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>

class MenuScreen;
class GameScreen;
class OptionsScreen;
class RecordsScreen;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

public slots:
    void showMenu();
    void showGame();
    void showOptions();
    void showRecords();

private:
    QStackedWidget *stack;

    MenuScreen    *menuScreen;
    GameScreen    *gameScreen;
    OptionsScreen *optionsScreen;
    RecordsScreen *recordsScreen;
};

#endif // MAINWINDOW_H
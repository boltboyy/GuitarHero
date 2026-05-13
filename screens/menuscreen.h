#ifndef MENUSCREEN_H
#define MENUSCREEN_H

#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>

class MenuScreen : public QWidget {
    Q_OBJECT

public:
    explicit MenuScreen(QWidget *parent = nullptr);

    QString selectedSong() const;
    int     selectedSongIndex() const;

signals:
    void playClicked();
    void optionsClicked();
    void recordsClicked();

private:
    QComboBox *songSelector;
};

#endif // MENUSCREEN_H
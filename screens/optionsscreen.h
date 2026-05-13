#ifndef OPTIONSSCREEN_H
#define OPTIONSSCREEN_H

#include <QWidget>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QSettings>
#include <QVector>
#include <QKeyEvent>
#include <QMouseEvent>

class KeyBindButton : public QPushButton
{
    Q_OBJECT
public:
    explicit KeyBindButton(QWidget *parent = nullptr);
    void    setKey(Qt::Key key);
    Qt::Key currentKey() const { return m_key; }
signals:
    void keyAssigned(Qt::Key newKey);
protected:
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
private:
    Qt::Key m_key;
    bool    m_waiting;
    void setWaiting(bool waiting);
};

class OptionsScreen : public QWidget {
    Q_OBJECT
public:
    explicit OptionsScreen(QWidget *parent = nullptr);

    int  difficulty()   const;
    int  stringCount()  const;
    bool isVertical()   const;

    Qt::Key        keyForString(int stringIndex) const;
    QList<Qt::Key> keysForStrings() const;

    QString playerName() const;

signals:
    void backToMenu();

private slots:
    void onStringCountChanged(int index);
    void onKeyAssigned(int buttonIndex, Qt::Key newKey);

private:
    QComboBox *neckTypeSelector;
    QComboBox *difficultySelector;
    QLineEdit *m_nameEdit;

    static const Qt::Key DEFAULT_KEYS[5];
    Qt::Key       m_keys[5];
    KeyBindButton *m_keyButtons[5];
    QLabel        *m_keyLabels[5];
    QLabel        *m_keyHints[5];

    void buildUI();
    void updateKeyVisibility();
    void saveSettings();
    void loadSettings();
};

#endif // OPTIONSSCREEN_H
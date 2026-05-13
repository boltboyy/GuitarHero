#ifndef RECORDSSCREEN_H
#define RECORDSSCREEN_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QFontMetrics>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QList>
#include <QString>
#include <QDateTime>
#include <QDebug>

struct RecordEntry {
    QString playerName;
    int     score;
    QString songName;
    QString difficulty;
    QString date;
    int     duration;
};

class RecordsScreen : public QWidget
{
    Q_OBJECT

public:
    explicit RecordsScreen(QWidget *parent = nullptr);
    ~RecordsScreen();

    void addRecord(const QString &playerName,
                   int score,
                   int duration,
                   const QString &songName,
                   int difficulty);

    void loadRecords();
    void clearRecords();

signals:
    void backToMenu();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QLabel      *m_titleLabel;
    QPushButton *m_backButton;
    QPushButton *m_clearButton;
    QPushButton *m_filterAll;
    QPushButton *m_filterEasy;
    QPushButton *m_filterMedium;
    QPushButton *m_filterHard;

    QList<RecordEntry> m_records;
    QString            m_currentFilter;

    QSqlDatabase m_db;

    void initDatabase();
    void setupUI();
    void updateFilterButtons();
    void drawTable(QPainter &p);
    QString elide(const QString &txt, const QFont &f, int maxWidth);
};

#endif // RECORDSSCREEN_H
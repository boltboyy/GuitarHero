#include "recordsscreen.h"

RecordsScreen::RecordsScreen(QWidget *parent) : QWidget(parent), m_currentFilter("") {
    setMinimumSize(800, 600);
    initDatabase();
    setupUI();
    loadRecords();
}

RecordsScreen::~RecordsScreen() { if (m_db.isOpen()) m_db.close(); }

void RecordsScreen::initDatabase() {
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    m_db = QSqlDatabase::addDatabase("QSQLITE", "qt_gh_records");
    m_db.setDatabaseName(dataDir + "/records.db");
    if (!m_db.open()) { qWarning() << "Ошибка БД:" << m_db.lastError().text(); return; }
    QSqlQuery q(m_db);
    q.exec("CREATE TABLE IF NOT EXISTS records ("
           "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
           "  playerName TEXT NOT NULL DEFAULT 'Player',"
           "  score      INTEGER NOT NULL DEFAULT 0,"
           "  songName   TEXT NOT NULL DEFAULT '',"
           "  difficulty TEXT NOT NULL DEFAULT 'Easy',"
           "  duration   INTEGER NOT NULL DEFAULT 0,"
           "  date       TEXT NOT NULL DEFAULT '');");
}

void RecordsScreen::setupUI() {
    m_titleLabel = new QLabel("🏆  ТАБЛИЦА РЕКОРДОВ", this);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet("color:#FFD700; font-size:26px; font-weight:bold; padding:8px;");

    auto makeFilter = [&](const QString &text) {
        QPushButton *btn = new QPushButton(text, this);
        btn->setCheckable(true); btn->setFixedHeight(34);
        btn->setStyleSheet(
            "QPushButton { background:#222; color:#aaa; border:2px solid #444; border-radius:6px; font-size:14px; padding:0 16px; }"
            "QPushButton:checked { background:#FFD700; color:#000; border-color:#FFD700; font-weight:bold; }"
            "QPushButton:hover:!checked { background:#333; }");
        return btn;
    };

    m_filterAll    = makeFilter("Все");
    m_filterEasy   = makeFilter("🟢 Easy");
    m_filterMedium = makeFilter("🟡 Medium");
    m_filterHard   = makeFilter("🔴 Hard");
    m_filterAll->setChecked(true);

    connect(m_filterAll,    &QPushButton::clicked, this, [this](){ m_currentFilter = "";       updateFilterButtons(); loadRecords(); });
    connect(m_filterEasy,   &QPushButton::clicked, this, [this](){ m_currentFilter = "Easy";   updateFilterButtons(); loadRecords(); });
    connect(m_filterMedium, &QPushButton::clicked, this, [this](){ m_currentFilter = "Medium"; updateFilterButtons(); loadRecords(); });
    connect(m_filterHard,   &QPushButton::clicked, this, [this](){ m_currentFilter = "Hard";   updateFilterButtons(); loadRecords(); });

    QHBoxLayout *filterLayout = new QHBoxLayout();
    filterLayout->addStretch();
    filterLayout->addWidget(m_filterAll); filterLayout->addWidget(m_filterEasy);
    filterLayout->addWidget(m_filterMedium); filterLayout->addWidget(m_filterHard);
    filterLayout->addStretch(); filterLayout->setSpacing(8);

    m_backButton = new QPushButton("← Главное меню", this);
    m_backButton->setFixedHeight(42);
    m_backButton->setStyleSheet(
        "QPushButton { background:#222; color:white; border:2px solid #FFD700; border-radius:8px; font-size:15px; padding:0 20px; }"
        "QPushButton:hover { background:#444; }");
    connect(m_backButton, &QPushButton::clicked, this, &RecordsScreen::backToMenu);

    m_clearButton = new QPushButton("🗑 Очистить", this);
    m_clearButton->setFixedHeight(42);
    m_clearButton->setStyleSheet(
        "QPushButton { background:#550000; color:white; border:2px solid #FF4444; border-radius:8px; font-size:15px; padding:0 20px; }"
        "QPushButton:hover { background:#770000; }");
    connect(m_clearButton, &QPushButton::clicked, this, &RecordsScreen::clearRecords);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addWidget(m_backButton); btnLayout->addStretch(); btnLayout->addWidget(m_clearButton);

    QVBoxLayout *main = new QVBoxLayout(this);
    main->addWidget(m_titleLabel); main->addLayout(filterLayout);
    main->addStretch(); main->addLayout(btnLayout);
    main->setContentsMargins(24, 12, 24, 16);
    setLayout(main);
}

void RecordsScreen::updateFilterButtons() {
    m_filterAll->setChecked(m_currentFilter == "");
    m_filterEasy->setChecked(m_currentFilter == "Easy");
    m_filterMedium->setChecked(m_currentFilter == "Medium");
    m_filterHard->setChecked(m_currentFilter == "Hard");
}

void RecordsScreen::loadRecords() {
    m_records.clear();
    if (!m_db.isOpen()) return;
    QSqlQuery q(m_db);
    if (m_currentFilter.isEmpty()) {
        q.exec("SELECT playerName, score, songName, difficulty, duration, date FROM records ORDER BY score DESC LIMIT 10;");
    } else {
        q.prepare("SELECT playerName, score, songName, difficulty, duration, date FROM records WHERE difficulty = :diff ORDER BY score DESC LIMIT 10;");
        q.bindValue(":diff", m_currentFilter);
        q.exec();
    }
    while (q.next()) {
        RecordEntry e;
        e.playerName = q.value(0).toString(); e.score    = q.value(1).toInt();
        e.songName   = q.value(2).toString(); e.difficulty = q.value(3).toString();
        e.duration   = q.value(4).toInt();   e.date       = q.value(5).toString();
        m_records.append(e);
    }
    update();
}

void RecordsScreen::addRecord(const QString &playerName, int score, int duration,
                              const QString &songName, int difficulty) {
    if (!m_db.isOpen()) return;
    QString diffStr = (difficulty == 0) ? "Easy" : (difficulty == 1) ? "Medium" : "Hard";
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO records (playerName, score, songName, difficulty, duration, date) "
              "VALUES (:n, :s, :sn, :d, :dur, :dt);");
    q.bindValue(":n",   playerName);
    q.bindValue(":s",   score);
    q.bindValue(":sn",  songName);
    q.bindValue(":d",   diffStr);
    q.bindValue(":dur", duration);
    q.bindValue(":dt",  QDateTime::currentDateTime().toString("dd.MM.yy HH:mm"));
    if (!q.exec()) qWarning() << "Ошибка записи рекорда:" << q.lastError().text();
    loadRecords();
}

void RecordsScreen::clearRecords() {
    if (!m_db.isOpen()) return;
    QSqlQuery q(m_db);
    if (m_currentFilter.isEmpty()) { q.exec("DELETE FROM records;"); }
    else { q.prepare("DELETE FROM records WHERE difficulty = :diff;"); q.bindValue(":diff", m_currentFilter); q.exec(); }
    loadRecords();
}

QString RecordsScreen::elide(const QString &txt, const QFont &f, int maxW) { return QFontMetrics(f).elidedText(txt, Qt::ElideRight, maxW); }
void    RecordsScreen::resizeEvent(QResizeEvent *event) { QWidget::resizeEvent(event); update(); }

void RecordsScreen::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event)
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor("#1a1a2e"));
    drawTable(p);
}

void RecordsScreen::drawTable(QPainter &p) {
    const int marginX = 30, tableTop = 130, tableBottom = height()-70, tableW = width()-marginX*2;

    if (m_records.isEmpty()) {
        p.setPen(QColor("#666")); p.setFont(QFont("Arial",16));
        p.drawText(QRect(marginX,(tableTop+tableBottom)/2-30,tableW,60), Qt::AlignCenter,
                   m_currentFilter.isEmpty() ? "Рекордов пока нет.\nСыграй первым! 🎸"
                                             : "Нет рекордов для " + m_currentFilter);
        return;
    }

    int wPlace = tableW*4/100, wName = tableW*28/100, wScore = tableW*14/100;
    int wDiff  = tableW*14/100, wTime = tableW*12/100;
    int wDate  = tableW - wPlace - wName - wScore - wDiff - wTime;
    int xPlace = marginX, xName = xPlace+wPlace+4, xScore = xName+wName+4;
    int xDiff  = xScore+wScore+4, xTime = xDiff+wDiff+4, xDate = xTime+wTime+4;

    QFont headerFont("Arial",12,QFont::Bold), rowFont("Arial",13), smallFont("Arial",11);

    int hy = tableTop + 16;
    p.setFont(headerFont); p.setPen(QColor("#FFD700"));
    p.drawText(xPlace,hy,"#"); p.drawText(xName,hy,"Игрок"); p.drawText(xScore,hy,"Очки");
    p.drawText(xDiff,hy,"Сложность"); p.drawText(xTime,hy,"Время"); p.drawText(xDate,hy,"Дата");
    p.setPen(QPen(QColor("#FFD700"),1)); p.drawLine(marginX,hy+6,marginX+tableW,hy+6);

    for (int i = 0; i < m_records.size(); i++) {
        const RecordEntry &r = m_records[i];
        int    ry = hy + 10 + 38*(i+1);
        QColor c  = (i%2==0) ? QColor("#e8e8e8") : QColor("#bbbbbb");

        if (i%2==0)  p.fillRect(marginX,ry-26,tableW,36,QColor(255,255,255,10));
        if      (i==0) p.fillRect(marginX,ry-26,tableW,36,QColor(255,215,  0,28));
        else if (i==1) p.fillRect(marginX,ry-26,tableW,36,QColor(192,192,192,18));
        else if (i==2) p.fillRect(marginX,ry-26,tableW,36,QColor(205,127, 50,18));

        p.setFont(rowFont); p.setPen(c);
        if (i < 3) {
            p.setFont(QFont("Segoe UI Emoji",15)); p.setPen(c);
            p.drawText(xPlace, ry, (i==0)?"🥇":(i==1)?"🥈":"🥉");
            p.setFont(rowFont);
        } else { p.drawText(xPlace, ry, QString::number(i+1)); }

        p.drawText(xName,  ry, elide(r.playerName, rowFont, wName-6));
        p.drawText(xScore, ry, QString::number(r.score));

        if      (r.difficulty=="Easy")   p.setPen(QColor("#55FF55"));
        else if (r.difficulty=="Medium") p.setPen(QColor("#FFFF55"));
        else                             p.setPen(QColor("#FF5555"));
        p.drawText(xDiff, ry, r.difficulty);
        p.setPen(c);

        p.drawText(xTime, ry, QString("%1:%2").arg(r.duration/60).arg(r.duration%60,2,10,QChar('0')));
        p.setFont(smallFont); p.setPen(QColor("#888"));
        p.drawText(xDate, ry, elide(r.date, smallFont, wDate-4));
        p.setFont(rowFont);
    }
}
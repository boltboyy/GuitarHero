#include "optionsscreen.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QScrollArea>

const Qt::Key OptionsScreen::DEFAULT_KEYS[5] = {Qt::Key_A, Qt::Key_S, Qt::Key_D, Qt::Key_F, Qt::Key_G};

KeyBindButton::KeyBindButton(QWidget *parent) : QPushButton(parent), m_key(Qt::Key_A), m_waiting(false) {
    setFixedSize(90, 32);
    setFocusPolicy(Qt::StrongFocus);
    setWaiting(false);
}

void KeyBindButton::setKey(Qt::Key key) { m_key = key; setWaiting(false); }

void KeyBindButton::setWaiting(bool waiting) {
    m_waiting = waiting;
    if (waiting) {
        setText("[ нажми ]");
        setStyleSheet("QPushButton { background:#f1c40f; color:#1a1a2e; font-weight:bold;"
                      " font-size:11px; border-radius:5px; border:2px solid #d4a017; }");
    } else {
        setText(QKeySequence(m_key).toString());
        setStyleSheet("QPushButton { background:#16213e; color:white; font-weight:bold;"
                      " font-size:13px; border-radius:5px; border:1px solid #e94560; }"
                      "QPushButton:hover { background:#0f3460; border:1px solid #ff6b8a; }");
    }
}

void KeyBindButton::mousePressEvent(QMouseEvent *event) { Q_UNUSED(event); setWaiting(true); setFocus(); }

void KeyBindButton::keyPressEvent(QKeyEvent *event) {
    if (!m_waiting) { QPushButton::keyPressEvent(event); return; }
    if (event->key() == Qt::Key_Escape) { setWaiting(false); return; }
    int key = event->key();
    if (key == Qt::Key_unknown || key == Qt::Key_Shift || key == Qt::Key_Control || key == Qt::Key_Alt) return;
    m_key = static_cast<Qt::Key>(key);
    setWaiting(false);
    emit keyAssigned(m_key);
}

OptionsScreen::OptionsScreen(QWidget *parent) : QWidget(parent) {
    setStyleSheet("background-color: #1a1a2e;");
    for (int i = 0; i < 5; i++) m_keys[i] = DEFAULT_KEYS[i];
    buildUI();
}

void OptionsScreen::buildUI() {
    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);

    QScrollArea *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setStyleSheet("QScrollArea { border:none; background:#1a1a2e; }"
                          "QScrollBar:vertical { background:#16213e; width:8px; border-radius:4px; }"
                          "QScrollBar::handle:vertical { background:#e94560; border-radius:4px; }");

    QWidget     *content = new QWidget(scroll);
    QVBoxLayout *layout  = new QVBoxLayout(content);
    layout->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
    layout->setSpacing(12);
    layout->setContentsMargins(30, 15, 30, 20);

    scroll->setWidget(content);
    rootLayout->addWidget(scroll);

    QString labelStyle = "color:white; font-size:15px; background:transparent;";
    QString comboStyle = "QComboBox { font-size:14px; padding:4px 8px; background:#16213e;"
                         " color:white; border:1px solid #e94560; border-radius:5px; }"
                         "QComboBox QAbstractItemView { background:#16213e; color:white;"
                         " selection-background-color:#e94560; }";
    QString groupStyle = "QGroupBox { color:#e94560; font-size:13px; font-weight:bold;"
                         " border:1px solid #e94560; border-radius:8px;"
                         " margin-top:18px; padding:10px 8px 8px 8px; }"
                         "QGroupBox::title { subcontrol-origin:border; subcontrol-position:top left;"
                         " left:12px; top:-9px; padding:0 6px; background:#1a1a2e; }";

    auto makeRow = [&](const QString &label, QWidget *widget) {
        QWidget     *row = new QWidget(content);
        QHBoxLayout *lay = new QHBoxLayout(row);
        lay->setContentsMargins(0, 0, 0, 0);
        QLabel *lbl = new QLabel(label, row);
        lbl->setStyleSheet(labelStyle);
        lbl->setFixedWidth(180);
        lay->addWidget(lbl); lay->addWidget(widget); lay->addStretch();
        return row;
    };

    QLabel *title = new QLabel("⚙️  НАСТРОЙКИ", content);
    title->setStyleSheet("color:#e94560; font-size:28px; font-weight:bold; background:transparent;");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);
    layout->addSpacing(5);

    QGroupBox   *profileGroup = new QGroupBox("Профиль", content);
    profileGroup->setStyleSheet(groupStyle);
    QHBoxLayout *profileLay   = new QHBoxLayout(profileGroup);

    QLabel *nameLbl = new QLabel("Имя игрока:", profileGroup);
    nameLbl->setStyleSheet(labelStyle); nameLbl->setFixedWidth(140);

    m_nameEdit = new QLineEdit(profileGroup);
    m_nameEdit->setPlaceholderText("Введите имя...");
    m_nameEdit->setText("Player");
    m_nameEdit->setMaxLength(20);
    m_nameEdit->setFixedWidth(200);
    m_nameEdit->setStyleSheet("QLineEdit { background:#16213e; color:white; font-size:14px;"
                              " border:1px solid #e94560; border-radius:5px; padding:4px 8px; }"
                              "QLineEdit:focus { border:1px solid #ff6b8a; }");

    QLabel *nameHint = new QLabel("(до 20 символов, видно в рекордах)", profileGroup);
    nameHint->setStyleSheet("color:rgba(180,180,180,150); font-size:10px; background:transparent;");

    profileLay->addWidget(nameLbl); profileLay->addWidget(m_nameEdit);
    profileLay->addWidget(nameHint); profileLay->addStretch();
    layout->addWidget(profileGroup);

    QGroupBox   *gameGroup = new QGroupBox("Игра", content);
    gameGroup->setStyleSheet(groupStyle);
    QVBoxLayout *gameLay   = new QVBoxLayout(gameGroup);

    neckTypeSelector = new QComboBox(gameGroup);
    neckTypeSelector->addItem("Вертикальный");
    neckTypeSelector->addItem("Наклонный");
    neckTypeSelector->setStyleSheet(comboStyle);
    neckTypeSelector->setFixedWidth(220);

    difficultySelector = new QComboBox(gameGroup);
    difficultySelector->addItem("Easy  — 3 струны");
    difficultySelector->addItem("Medium — 4 струны");
    difficultySelector->addItem("Hard  — 5 струн");
    difficultySelector->setStyleSheet(comboStyle);
    difficultySelector->setFixedWidth(220);

    gameLay->addWidget(makeRow("Тип грифа:", neckTypeSelector));
    gameLay->addWidget(makeRow("Сложность:", difficultySelector));
    layout->addWidget(gameGroup);

    QGroupBox    *keysGroup = new QGroupBox("Управление — переназначение клавиш", content);
    keysGroup->setStyleSheet(groupStyle);
    QGridLayout  *keysLay   = new QGridLayout(keysGroup);
    keysLay->setSpacing(8);

    const char *strColors[5] = {"#e74c3c","#f1c40f","#3498db","#e67e22","#2ecc71"};
    const char *strNames[5]  = {"Струна 1:","Струна 2:","Струна 3:","Струна 4:","Струна 5:"};

    for (int i = 0; i < 5; i++) {
        m_keyLabels[i] = new QLabel(strNames[i], keysGroup);
        m_keyLabels[i]->setStyleSheet(
            QString("color:%1; font-size:13px; font-weight:bold; background:transparent;").arg(strColors[i]));
        m_keyButtons[i] = new KeyBindButton(keysGroup);
        m_keyButtons[i]->setKey(DEFAULT_KEYS[i]);
        m_keyHints[i] = new QLabel("(кликни → нажми клавишу, Esc = отмена)", keysGroup);
        m_keyHints[i]->setStyleSheet("color:rgba(180,180,180,150); font-size:10px; background:transparent;");
        keysLay->addWidget(m_keyLabels[i],  i, 0, Qt::AlignRight);
        keysLay->addWidget(m_keyButtons[i], i, 1);
        keysLay->addWidget(m_keyHints[i],   i, 2);
        connect(m_keyButtons[i], &KeyBindButton::keyAssigned,
                this, [this, i](Qt::Key k){ onKeyAssigned(i, k); });
    }

    QPushButton *resetBtn = new QPushButton("Сбросить (A S D F G)", keysGroup);
    resetBtn->setStyleSheet(
        "QPushButton { color:#ff9999; border:1px solid #993333; border-radius:5px;"
        " font-size:12px; padding:5px; background:transparent; }"
        "QPushButton:hover { background:#3d2020; }");
    connect(resetBtn, &QPushButton::clicked, this, [this](){
        for (int i = 0; i < 5; i++) { m_keys[i] = DEFAULT_KEYS[i]; m_keyButtons[i]->setKey(DEFAULT_KEYS[i]); }
    });
    keysLay->addWidget(resetBtn, 5, 0, 1, 3, Qt::AlignCenter);
    layout->addWidget(keysGroup);

    layout->addSpacing(10);
    QPushButton *backBtn = new QPushButton("← Назад в меню", content);
    backBtn->setFixedSize(250, 50);
    backBtn->setStyleSheet(
        "QPushButton { background:#e94560; color:white; font-size:17px; border-radius:10px; font-weight:bold; }"
        "QPushButton:hover { background:#c73652; }");
    layout->addWidget(backBtn, 0, Qt::AlignCenter);

    connect(backBtn,            &QPushButton::clicked,
            this,               &OptionsScreen::backToMenu);
    connect(difficultySelector, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,               &OptionsScreen::onStringCountChanged);

    updateKeyVisibility();
    loadSettings();
}

void OptionsScreen::saveSettings() {
    QSettings s("GuitarHero", "GuitarHeroApp");
    s.setValue("playerName", m_nameEdit->text().trimmed());
}

void OptionsScreen::loadSettings() {
    QSettings s("GuitarHero", "GuitarHeroApp");
    m_nameEdit->setText(s.value("playerName", "Player").toString());
    connect(m_nameEdit, &QLineEdit::textChanged, this, &OptionsScreen::saveSettings);
}

int            OptionsScreen::difficulty()        const { return difficultySelector->currentIndex(); }
int            OptionsScreen::stringCount()        const { return difficultySelector->currentIndex() + 3; }
bool           OptionsScreen::isVertical()         const { return neckTypeSelector->currentIndex() == 0; }
Qt::Key        OptionsScreen::keyForString(int i) const { return (i >= 0 && i < 5) ? m_keys[i] : Qt::Key_unknown; }
QString        OptionsScreen::playerName()         const { QString n = m_nameEdit->text().trimmed(); return n.isEmpty() ? "Player" : n; }

QList<Qt::Key> OptionsScreen::keysForStrings() const {
    QList<Qt::Key> res;
    for (int i = 0; i < stringCount(); i++) res.append(m_keys[i]);
    return res;
}

void OptionsScreen::onStringCountChanged(int) { updateKeyVisibility(); }

void OptionsScreen::updateKeyVisibility() {
    int count = stringCount();
    for (int i = 0; i < 5; i++) {
        bool v = (i < count);
        m_keyLabels[i]->setVisible(v);
        m_keyButtons[i]->setVisible(v);
        m_keyHints[i]->setVisible(v);
    }
}

void OptionsScreen::onKeyAssigned(int idx, Qt::Key newKey) {
    for (int i = 0; i < 5; i++) {
        if (i == idx) continue;
        if (m_keys[i] == newKey) {
            m_keyButtons[idx]->setKey(m_keys[idx]);
            QMessageBox::warning(this, "Конфликт",
                                 QString("Клавиша «%1» уже назначена струне %2!")
                                     .arg(QKeySequence(newKey).toString()).arg(i + 1));
            return;
        }
    }
    m_keys[idx] = newKey;
}
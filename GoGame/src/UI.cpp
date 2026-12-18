#include "UI.h"
#include "Assets.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QtConcurrentRun>
#include <QRandomGenerator>
#include <QListWidget>
#include <QSignalBlocker>
#include "Storage.h"
#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QUuid>
#include <QDialog>
#include <QFormLayout>
#include <QStringList>
#include <QApplication>
#include <QMenu>
#include <QPainter>
#include <QTimer>
#include <QTextBrowser>
#include <algorithm>
#include <QShortcut>

namespace {
void cancelSearch(const std::shared_ptr<std::atomic_bool>& flag) {
    if (flag) flag->store(true);
}
QString color(int value) {
    return value == BLACK ? QStringLiteral("Black") : QStringLiteral("White");
}

QString moveError(Error error) {
    switch (error) {
        case Error::Occupied: return QStringLiteral("Occupied. There is already a stone here.");
        case Error::Suicide: return QStringLiteral("Suicide. This move would leave your group with no liberties.");
        case Error::Superko: return QStringLiteral("Ko/Superko. This move would repeat an earlier board position.");
        default: return QStringLiteral("You cannot do that right now.");
    }
}
//create and add that button (addWidget) into row
QPushButton* createButton(QBoxLayout* row, const QString& title) { // chuyển sang QBoxLayout, đẩy lên lớp cha
    QPushButton* res = new QPushButton(title);
    res->setCursor(Qt::PointingHandCursor);
    row->addWidget(res);
    return res;
}

QString historyText(const Event& event, const State& after, int size) {
    if (event.action == Action::Place) {
        QString move = QStringLiteral("%1. %2 %3")
            .arg(after.moveCount)
            .arg(color(event.color), QString::fromStdString(formatCoord(size, event.row, event.col)));
        if (event.captured) move += QString(" (captured %1)").arg(event.captured);
            return move;
    }
    if (event.action == Action::Pass)
        return QStringLiteral("%1. %2 passes")
            .arg(after.moveCount)
            .arg(color(event.color));
    if (event.action == Action::ScoreCompleted) return QStringLiteral("Score confirmed");
    if (event.action == Action::Resume) return QStringLiteral("Play resumed");
    return color(event.color) + QStringLiteral(" resigns");
}
}// local function, only in UI
class Avatar : public QWidget {
public:
    void setImage(const QPixmap& image, double visibleRatio) {
        image_ = image;
        visibleRatio_ = visibleRatio;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        if (image_.isNull()) return;
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        // Cùng chiều rộng và chiều cao nhìn thấy, giữ nguyên tỉ lệ ảnh.
        const int portraitWidth = qMin(width() - 16, qRound(height() * .72));
        const int portraitHeight = qRound(double(portraitWidth) * image_.height() / image_.width());
        const int visibleHeight = qMin(height() - 12, qRound(portraitWidth * visibleRatio_));
        // Canh giữa cả khung, chừa chỗ cho dòng số quân bắt được ở trên.
        const int top = qMax(6, (parentWidget()->height() - visibleHeight) / 2 - y());
        painter.setClipRect(0, top, width(), visibleHeight);
        painter.drawPixmap(QRect((width() - portraitWidth) / 2, top, portraitWidth, portraitHeight), image_);
    }

private:
    QPixmap image_;
    double visibleRatio_ = 1.0;
};
UI::UI() {
    setWindowTitle(QStringLiteral("GoGame"));
    resize(1050, 700);


    setStyleSheet(R"(
        QWidget { font-family: "Segoe UI", "Arial"; font-size: 14px; }
        QLabel, QPushButton, QListWidget, QComboBox, QMenu, QCheckBox,
        QComboBox QAbstractItemView { color: #ffefd2; }
        QDialog, QMenu, QComboBox QAbstractItemView { background: #1e302f; }
        QPushButton, QListWidget, QComboBox, QLabel#info {
            background: rgba(24, 38, 38, 230); border: 1px solid #b79869;
            border-radius: 5px; padding: 7px 12px;
        }
        QPushButton:hover, QPushButton:focus, QMenu::item:selected, QListWidget::item:selected {
            background: #f0cb8a; color: #30251b;
        }
        QPushButton:disabled { color: #adaea4; border-color: #706956; }
        QMenu::item, QListWidget::item { padding: 6px 12px; }
        QListWidget { padding: 1px 5px; }
        QMenu::separator { height: 1px; background: #8c795e; }
        QSpinBox { background: #ffebc5; color: #30251b; padding: 5px; }
        QComboBox:disabled { color: #a79f91; }
        QLabel#info { font-weight: bold; }
        QFrame#playerPanel {
            background: rgba(16, 26, 27, 148); border: 1px solid #9b805a; border-radius: 5px;
        }
    )");


    QVBoxLayout* root = new QVBoxLayout(this);
    pages_ = new QStackedWidget;
    root->addWidget(pages_);
    createSettings();
    createSetup();
    createHome();  // Trang 0, Qt hiển thị trang được thêm đầu tiên.

    QWidget* gamePage = new QWidget;
    pages_->addWidget(gamePage);  // Trang 1.
    QVBoxLayout* layout = new QVBoxLayout(gamePage);
    createActions(layout);
    createBoardArea(layout);
    connectEvents();
    matchId_ = QUuid::createUuid().toString(QUuid::WithoutBraces);
    matchName_ = QStringLiteral("Practice Game");

    updateVolume();
    audio_.setScene(false); // vì lúc mở app đang trong sảnh home, nên chưa có audio này
    updateTheme();
}

void UI::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.fillRect(rect(), QColor("#183636")); // :3
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    QSize size = background_.size().scaled(this->size(), Qt::KeepAspectRatioByExpanding);
    painter.drawPixmap((width() - size.width()) / 2, (height() - size.height()) / 2,
                       size.width(), size.height(), background_);
}

void UI::createHome() {
    QWidget* homePage = new QWidget;
    pages_->addWidget(homePage);

    QVBoxLayout* layout = new QVBoxLayout(homePage);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(12);

    QLabel* title = new QLabel("GoGame");
    title->setStyleSheet("font: bold 68px 'Georgia', 'Times New Roman'; color: #fff0d2; padding-bottom: 12px;");
    layout->addWidget(title, 0, Qt::AlignCenter);


    QPushButton* start = createButton(layout, QStringLiteral("New Game"));
    QPushButton* load = createButton(layout, QStringLiteral("Load Game"));
    QPushButton* rules = createButton(layout, QStringLiteral("Rules"));
    QPushButton* settings = createButton(layout, QStringLiteral("Settings"));
    
    for (QPushButton* b: {start, load, rules, settings}) {
        b->setFixedSize(245, 48);
        layout->setAlignment(b, Qt::AlignHCenter);
        b->setStyleSheet("font: bold 19px 'Georgia', 'Times New Roman';");
    }
    
    connect(start, &QPushButton::clicked, setup_, &QDialog::open);
    connect(load, &QPushButton::clicked, this, &UI::loadMatch);
    connect(rules, &QPushButton::clicked, this, &UI::showRules);
    connect(settings, &QPushButton::clicked, settings_, &QDialog::open);
}



void UI::showRules() {
    QDialog rules(this);
    rules.setWindowTitle("How to Play Go");
    rules.resize(680, 560);

    QVBoxLayout* layout = new QVBoxLayout(&rules);
    QTextBrowser* text = new QTextBrowser;
    text->setStyleSheet("QTextBrowser { background: #172726; color: #ffefd2; border: 1px solid #b79869; }");
    text->document()->setDocumentMargin(16);
    text->setHtml(QStringLiteral(R"(
        <h2>How to Play Go</h2>
        <p>Control more of the board than your opponent. The player with the higher area score after White's bonus wins.</p>

        <h3>1. Board and turns</h3>
        <p>Choose a 9 x 9, 13 x 13 or 19 x 19 board. On your turn, place a stone on an empty intersection or select <b>Pass</b>. Stones stay in place until captured. In <b>Play vs AI</b>, the AI moves automatically on its turn.</p>
        <p>Click an intersection or press <b>T</b>, type a coordinate such as <b>C7</b> and press <b>Enter</b>. Columns skip I. Rows start at 1 at the bottom. Press T again to enter your next move.</p>

        <h3>2. Groups, liberties and captures</h3>
        <p>Stones of the same color form a group when they touch horizontally or vertically. A liberty is an empty intersection next to a stone in the group. The group shares its liberties. Diagonal connections do not count.</p>
        <p>Fill the last liberty of an opposing group to capture all its stones. For example, if a white stone in the center has black stones on three sides, Black can capture it by playing on the fourth side.</p>

        <h3>3. Suicide</h3>
        <p>The game removes captured enemy stones first. If your new group still has no liberties, the move is illegal. A move into a surrounded point can be legal if it captures enemy stones and opens a liberty.</p>

        <h3>4. Ko and positional superko</h3>
        <p><b>Ko</b> prevents an immediate recapture that would restore the previous board. For example, after Black captures a white stone, White may need to play elsewhere before trying to recapture.</p>
        <p><b>Positional superko</b> checks the whole board after captures. A move is illegal if it recreates any position on the current branch, including the starting position. It does not matter whose turn it was. Passing is allowed.</p>

        <h3>5. Handicap and komi</h3>
        <p>Komi is the bonus added to White's score. This game uses these settings.</p>
        <ul>
            <li><b>No handicap.</b> Black plays first on an empty board. White gets 6.5 points.</li>
            <li><b>Handicap 1.</b> Black still plays first on an empty board. White gets 0.5 points.</li>
            <li><b>Handicap 2 or more.</b> Black starts with the selected number of stones. White plays first and gets that number minus 0.5 points. For example, a handicap of 3 gives White 2.5 points.</li>
        </ul>
        <p>The maximum handicap is 5 on a 9 x 9 board and 9 on larger boards.</p>

        <h3>6. Passing and area scoring</h3>
        <p>Two consecutive passes start a score review. Playing a stone between passes resets the pass count.</p>
        <ul>
            <li>Each stone on the board is worth one point for its owner.</li>
            <li>Each empty point in a connected region touching only one color is worth one point for that color. A region touching both colors or neither color is neutral.</li>
            <li>White also gets komi. Captures are shown during play and give no extra points.</li>
        </ul>
        <p>For example, Black has 40 stones and 30 empty points for a total of 70. White has 35 stones, 30 empty points and 6.5 komi for a total of 71.5. White wins by 1.5 points.</p>
        <p><b>When does the game end automatically?</b> After two passes, if the board has stones and one side leads, the game checks the worst case for the leader.</p>
        <ol>
            <li>On a copy of the board, remove all unsettled groups belonging to the leader. Keep all opposing stones.</li>
            <li>Recalculate the area and give every remaining neutral point to the opponent.</li>
        </ol>
        <p>If the leader still wins, the game ends using the score on the <b>actual board</b>. If the result could change or the board is empty, choose <b>Resume Play</b>.</p>
        <p>For example, White leads by 7.5 points and has no unsettled groups. Even if Black keeps all stones and gets both neutral points, White still leads by 5.5. The game ends.</p>
        <p>If you choose <b>Resign</b> and confirm, your opponent wins immediately.</p>

        <h3>7. Review, undo and redo</h3>
        <p>Select a move in the history to review it. Choose <b>Back to Game</b> to return to the current position. <b>Undo</b> takes back a move or pass. <b>Redo</b> restores it. Playing a different move after Undo replaces the old branch. Superko checks only the current branch.</p>
    )"));
    layout->addWidget(text, 1);

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addStretch();
    connect(createButton(buttons, "Close"), &QPushButton::clicked, &rules, &QDialog::accept);
    layout->addLayout(buttons);
    rules.exec();
}

void UI::showGame() {
    pages_->setCurrentIndex(1);
    audio_.setScene(true);
    refresh();
}

void UI::goHome() {
    if (!confirmDiscard()) return;
    dirty_ = false;
    setWindowTitle("GoGame");
    pages_->setCurrentIndex(0);
    cancelSearch(cancel_);
    audio_.setScene(false);
}

// Tạo combobox, checkbox, avatar và nút Lưu/Mở. Các lựa chọn chỉ được dùng khi bấm Bắt đầu.
void UI::createSetup() {
    setup_ = new QDialog(this);
    setup_->setWindowTitle("New Game");
    QVBoxLayout* layout = new QVBoxLayout(setup_);
    QFormLayout* form = new QFormLayout;

    sizeChoice_ = new QComboBox;
    for (int size: {9, 13, 19}) sizeChoice_->addItem(QString::number(size), size);
    handicap_ = new QSpinBox;
    handicap_->setRange(0, 5);
    handicap_->setSpecialValueText("None");
    handicap_->setButtonSymbols(QAbstractSpinBox::PlusMinus); // đổi dấu lên xuống thành + - cho dễ nhìn

    mode_ = new QComboBox;
    mode_->addItem(QStringLiteral("Two Players"), 0);
    mode_->addItem(QStringLiteral("Play vs AI"), 1);
    mode_->setMinimumWidth(165);

    human_ = new QComboBox;
    human_->addItem(QStringLiteral("Black"), BLACK);
    human_->addItem(QStringLiteral("White"), WHITE);
    difficulty_ = new QComboBox;
    difficulty_->addItem(QStringLiteral("Easy"), 0);
    difficulty_->addItem(QStringLiteral("Medium"), 1);
    difficulty_->addItem(QStringLiteral("Hard"), 2);


    form->addRow("Game mode", mode_);
    form->addRow("Your color", human_);
    form->addRow("Difficulty", difficulty_);
    form->addRow("Board size", sizeChoice_);
    form->addRow("Handicap", handicap_);

    preview_ = new BoardWidget;
    QHBoxLayout* row = new QHBoxLayout;
    row->addLayout(form);
    row->addWidget(preview_);
    layout->addLayout(row);
    layout->addWidget(&summary_);

    QHBoxLayout* buttons = new QHBoxLayout;
    layout->addLayout(buttons);
    connect(createButton(buttons, "Cancel"), &QPushButton::clicked, setup_, &QDialog::reject);
    QPushButton* start = createButton(buttons, "Start");
    start->setDefault(true);
    connect(start, &QPushButton::clicked, setup_, &QDialog::accept);
    connect(setup_, &QDialog::accepted, this, &UI::newGame);
}
void UI::createSettings() {
    settings_ = new QDialog(this);
    settings_->setWindowTitle(QStringLiteral("Settings"));
    settings_->setMinimumWidth(340);
    QFormLayout* form = new QFormLayout(settings_);
    const QStringList themes{QStringLiteral("Classic"), QStringLiteral("Naruto"),
                             QStringLiteral("Batman")};

    theme_ = new QComboBox;
    stoneTheme_ = new QComboBox;
    QComboBox* soundTheme = new QComboBox;
    QComboBox* musicTheme = new QComboBox;
    for (QComboBox* choice : {theme_, stoneTheme_, soundTheme, musicTheme}) {
        choice->addItems(themes);
    }

    appearancePreset_ = new QComboBox;
    appearancePreset_->addItem(QStringLiteral("Classic"), 0);
    appearancePreset_->addItem(QStringLiteral("Naruto"), 1);
    appearancePreset_->addItem(QStringLiteral("Batman"), 2);
    appearancePreset_->addItem(QStringLiteral("Custom"), -1);
    form->addRow(QStringLiteral("Theme"), appearancePreset_);

    form->addRow("Board and background", theme_);
    form->addRow("Stones and avatars", stoneTheme_);
    form->addRow(QStringLiteral("Sound set"), soundTheme);
    form->addRow(QStringLiteral("Music set"), musicTheme);

    music_ = new QCheckBox(QStringLiteral("Music"));
    effects_ = new QCheckBox(QStringLiteral("Sound effects"));
    effects_->setChecked(true);
    musicVolume_ = new QSlider(Qt::Horizontal);
    effectsVolume_ = new QSlider(Qt::Horizontal);
    musicVolume_->setRange(0, 100);
    effectsVolume_->setRange(0, 100);
    musicVolume_->setValue(prefs_.value("musicVolume", 20).toInt());
    effectsVolume_->setValue(prefs_.value("effectsVolume", 65).toInt());
    form->addRow(music_, musicVolume_);
    form->addRow(effects_, effectsVolume_);


     QHBoxLayout* sounds = new QHBoxLayout;
    placeSound_ = new QCheckBox("Place");
    captureSound_ = new QCheckBox("Capture");
    scoreSound_ = new QCheckBox("Score");
    for (QCheckBox* sound: {placeSound_, captureSound_, scoreSound_}) {
        sound->setChecked(true);
        sounds->addWidget(sound);
        connect(effects_, &QCheckBox::toggled, sound, &QCheckBox::setEnabled);
    }
    form->addRow(sounds);

    QPushButton* exit = new QPushButton("Exit Game");
    QPushButton* close = new QPushButton(QStringLiteral("Close"));
    form->addRow(exit, close);
    connect(exit, &QPushButton::clicked, settings_, &QDialog::accept);
    connect(exit, &QPushButton::clicked, this, &QWidget::close);
    connect(close, &QPushButton::clicked, settings_, &QDialog::accept);
    connect(soundTheme, &QComboBox::currentIndexChanged, &audio_, &Audio::setTheme);
    connect(musicTheme, &QComboBox::currentIndexChanged, &audio_, &Audio::setMusicTheme);


    // để lại mặc định, sau đó mới load từ setting được lưu
    appearancePreset_->setCurrentIndex(prefs_.value("preset", 0).toInt());
    theme_->setCurrentIndex(prefs_.value("board", 0).toInt());
    stoneTheme_->setCurrentIndex(prefs_.value("stones", 0).toInt());
    music_->setChecked(prefs_.value("music", false).toBool());
    effects_->setChecked(prefs_.value("effects", true).toBool());
    placeSound_->setChecked(prefs_.value("place", true).toBool());
    captureSound_->setChecked(prefs_.value("capture", true).toBool());
    scoreSound_->setChecked(prefs_.value("score", true).toBool());
    audio_.setVolume(0, 0); // Tránh phát nhạc trong lúc đổi bộ âm thanh.
    soundTheme->setCurrentIndex(prefs_.value("soundTheme", 0).toInt());
    musicTheme->setCurrentIndex(prefs_.value("musicTheme", 0).toInt());

    connect(settings_, &QDialog::finished, this, [this, soundTheme, musicTheme] {
        prefs_.setValue("preset", appearancePreset_->currentIndex());
        prefs_.setValue("board", theme_->currentIndex());
        prefs_.setValue("stones", stoneTheme_->currentIndex());
        prefs_.setValue("soundTheme", soundTheme->currentIndex());
        prefs_.setValue("musicTheme", musicTheme->currentIndex());
        prefs_.setValue("music", music_->isChecked());
        prefs_.setValue("effects", effects_->isChecked());
        prefs_.setValue("musicVolume", musicVolume_->value());
        prefs_.setValue("effectsVolume", effectsVolume_->value());
        prefs_.setValue("place", placeSound_->isChecked());
        prefs_.setValue("capture", captureSound_->isChecked());
        prefs_.setValue("score", scoreSound_->isChecked());
    });
}

//Tạo các nút hành động
void UI::createActions(QVBoxLayout* layout) {
    QHBoxLayout* actions = new QHBoxLayout;

    QPushButton* menuButton = createButton(actions, "Menu");
    QMenu* menu = new QMenu(menuButton);
    menuButton->setMenu(menu);
    menu->addAction("New Game", setup_, &QDialog::open);
    menu->addAction("Reset Game", this, &UI::resetGame);
    menu->addAction("Save Game", this, &UI::saveMatch);
    menu->addAction("Load Game", this, &UI::loadMatch);
    menu->addSeparator();
    menu->addAction("Rules", this, &UI::showRules);
    menu->addAction("Main Menu", this, &UI::goHome);
    menu->addAction("Exit Game", this, &QWidget::close);
    actions->addStretch();

    pass_ = createButton(actions, QStringLiteral("Pass"));
    resign_ = createButton(actions, QStringLiteral("Resign"));
    resume_ = createButton(actions, QStringLiteral("Resume Play"));
    undo_ = createButton(actions, QStringLiteral("Undo"));
    redo_ = createButton(actions, QStringLiteral("Redo"));
    live_ = createButton(actions, QStringLiteral("Back to Game"));
    continueAI_ = createButton(actions, QStringLiteral("Resume AI"));
    finalize_ = createButton(actions, "Confirm Score");
    actions->addStretch();
    connect(createButton(actions, "Settings"), &QPushButton::clicked, settings_, &QDialog::open);
    layout->addLayout(actions);
}

// Tạo khu vực bàn cờ
void UI::createBoardArea(QVBoxLayout* layout){
    // Dành sẵn chỗ cho điểm và lý do chưa thể chốt, kể cả khi đang chơi.
    for (QLabel* label: {&status_, &notice_, &blackInfo_, &whiteInfo_}) {
        label->setObjectName("info");
        label->setAlignment(Qt::AlignCenter);
    }

    //decor status_
    status_.ensurePolished();
    status_.setMinimumHeight(4 * status_.fontMetrics().lineSpacing() + 16);
    status_.setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    status_.setWordWrap(true);
    layout->addWidget(&status_);

    //decor board_
    auto playerPanel = [](QLabel& info, Avatar* avatar) {
        QFrame* panel = new QFrame;
        panel->setObjectName("playerPanel");
        panel->setMinimumWidth(116);
        info.setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        QVBoxLayout* column = new QVBoxLayout(panel);
        column->setContentsMargins(8, 8, 8, 8);
        column->addWidget(&info);
        column->addWidget(avatar, 1);
        return panel;
    };
    blackAvatar_ = new Avatar;
    whiteAvatar_ = new Avatar;
    QHBoxLayout* arena = new QHBoxLayout;
    arena->addWidget(playerPanel(blackInfo_, blackAvatar_), 1);
    arena->addWidget(&board_, 2);
    arena->addWidget(playerPanel(whiteInfo_, whiteAvatar_), 1);
    layout->addLayout(arena, 1);

    //decor notice_
    notice_.setTextFormat(Qt::PlainText);
    notice_.setStyleSheet("QLabel#info { border: none; background: rgba(15, 25, 25, 190); }");
    notice_.setWordWrap(true);

    notice_.ensurePolished();
    notice_.setFixedHeight(2 * notice_.fontMetrics().lineSpacing() + 14);
    notice_.setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);

    layout->addWidget(&notice_);

    //decor history_
    history_ = new QListWidget;
    history_->setFixedHeight(58);
    history_->setFlow(QListView::LeftToRight);
    history_->setWrapping(false);
    history_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    coord_.setPlaceholderText("Press T to type");
    coord_.setToolTip("Type a coordinate such as C7 and press Enter.");
    coord_.setFixedWidth(150);
    coord_.setAlignment(Qt::AlignCenter);
    coord_.setStyleSheet("background: #ffebc5; color: #30251b; padding: 7px;"
                         "border-radius: 5px; placeholder-text-color: #705538;");

    QHBoxLayout* bottom = new QHBoxLayout;
    bottom->addWidget(history_, 1);
    bottom->addWidget(&coord_);
    layout->addLayout(bottom);
}

// Kết nối các events, bao gồm cả đổi thêm, nhạc, hiệu ứng, các nút và lịch sử
void UI::connectEvents() {
    auto updateSetup = [this] {
        const bool versusAI = mode_->currentData().toInt() == 1;
        human_->setEnabled(versusAI);
        difficulty_->setEnabled(versusAI);
    };
    connect(mode_, &QComboBox::currentIndexChanged, this, updateSetup);
    updateSetup();

    board_.onIntersection = [this](int row, int col) {
        if (isAITurn() || game_.phase() != Phase::Playing) return;
        perform({Action::Place, row, col, game_.turn()});
    };
    // Thêm tính năng nhập tọa độ bằng bàn phím
    new QShortcut(QKeySequence("T"), &coord_, [this] {
        if (!coord_.isReadOnly()) coord_.setFocus();
    });
    connect(&coord_, &QLineEdit::returnPressed, this, [this] {
        if (coord_.isReadOnly()) return;

        const std::string text = coord_.text().trimmed().toStdString();
        coord_.clear();
        coord_.clearFocus();

        int row, col;
        if (!parseCoord(text, game_.board().size, row, col)) {
            notice_.setText("Invalid coordinate. Try C7.");
            return;
        }
        board_.onIntersection(row, col);
    });
    connect(appearancePreset_, &QComboBox::currentIndexChanged, this, &UI::updateTheme);

    connect(theme_, &QComboBox::currentIndexChanged, this, &UI::updateTheme);
    connect(music_, &QCheckBox::toggled, this, &UI::updateVolume);
    connect(effects_, &QCheckBox::toggled, this, &UI::updateVolume);

    connect(stoneTheme_, &QComboBox::currentIndexChanged, this, &UI::updateTheme);
    connect(musicVolume_, &QSlider::valueChanged, this, &UI::updateVolume);
    connect(effectsVolume_, &QSlider::valueChanged, this, &UI::updateVolume);

    connect(&search_, &QFutureWatcher<AIResult>::finished, this, &UI::finishAI);
    connect(continueAI_, &QPushButton::clicked, this, [this] {
        paused_ = false;
        dirty_ = true;
        notice_.clear();
        refresh();
    });
    auto updatePreview = [this] {
        Game sample(sizeChoice_->currentData().toInt(), handicap_->value());
        preview_->setPosition(sample.board());
        QString text = mode_->currentIndex() == 0 ? QString("Player 1 plays White, Player 2 plays Black")
            : "You play " + human_->currentText() + ", the AI plays " + color(human_->currentData().toInt() == BLACK ? WHITE : BLACK);
        if (sample.handicap() == 1) text += "  -  Reduced komi only";
        if (sample.handicap() >= 2) text += QString("  -  Black starts with %1 stones").arg(sample.handicap());
        summary_.setText(text + QString("\n%1 plays first  -  White gets %2 komi")
                         .arg(color(sample.turn())).arg(sample.komi2() / 2.0));
    };
    connect(sizeChoice_, &QComboBox::currentIndexChanged, this, [this, updatePreview] {
        QSignalBlocker block(handicap_);
        handicap_->setMaximum(sizeChoice_->currentData().toInt() == 9 ? 5 : 9);
        updatePreview();
    });
    connect(handicap_, &QSpinBox::valueChanged, this, updatePreview);
    connect(mode_, &QComboBox::currentIndexChanged, this, updatePreview);
    connect(human_, &QComboBox::currentIndexChanged, this, updatePreview);
    updatePreview();

    connect(pass_, &QPushButton::clicked, this, [this] {
        if (isAITurn()) return;
        perform({Action::Pass, -1, -1, game_.turn()});
    });
    connect(resume_, &QPushButton::clicked, this, [this] {
        perform({Action::Resume});
    });
    connect(resign_, &QPushButton::clicked, this, [this] {
        // Xác thực 2 bước <(")
        const int player = options_.mode == 1 ? options_.human : game_.turn();
        if (QMessageBox::question(this, QStringLiteral("Resign"), QStringLiteral("Are you sure you want to resign?")) == QMessageBox::Yes)
            perform({Action::Resign, -1, -1, player});
    });

    connect(finalize_, &QPushButton::clicked, this, [this] {perform({Action::ScoreCompleted});});
    connect(undo_, &QPushButton::clicked, this, [this] {
        if (!game_.undo()) return; // Chưa có chức năng không hợp lệ nút sẽ có màu khác, sẽ thêm sau
        cancelSearch(cancel_);
       paused_ = isAITurn();
        dirty_ = true;
        notice_.clear();
        refresh();
    });
    connect(redo_, &QPushButton::clicked, this, [this] {
        if (!game_.redo()) return; // Chưa có chức năng không hợp lệ nút sẽ có màu khác, sẽ thêm sau
        cancelSearch(cancel_);
        paused_ = isAITurn();
        dirty_ = true;
        notice_.clear();
        refresh();
    });
    connect(live_, &QPushButton::clicked, this, [this] {
        review_ = -1;
        notice_.clear();
        refresh();
    });
    connect(history_, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        cancelSearch(cancel_);
        review_ = item->data(Qt::UserRole).toInt();
        notice_.clear();
        refresh();
    });

}
UI::~UI() {
    cancelSearch(cancel_);
    search_.waitForFinished();
}

bool UI::atLiveBoard() const {
    return review_ < 0;
}

bool UI::isAITurn() const {
    return atLiveBoard() && options_.mode == 1 && game_.phase() == Phase::Playing
        && game_.turn() != options_.human;
}

void UI::startAI() {
    if (pages_->currentIndex() != 1 || thinking_ || paused_ || !isAITurn()) return;
    thinking_ = true;
    cancel_ = std::make_shared<std::atomic_bool>(false);
    /// Chụp bàn trên luồng UI. Luồng nền nhận dữ liệu riêng của lượt tìm.
    const auto seed = QRandomGenerator::global()->generate();
    search_.setFuture(QtConcurrent::run(&Think, SearchFrom(game_, options_.difficulty),
                                        0, seed, cancel_));
}

void UI::finishAI() {
    // Chờ người chơi đóng hộp thoại trước khi nhận nước của máy.
    if (QApplication::activeModalWidget() || QApplication::activePopupWidget()) {
        QTimer::singleShot(100, this, &UI::finishAI);
        return;
    }

    const AIResult result = search_.result();
    /// Cờ này vẫn bắt được trường hợp Undo sau khi Think() trả về nhưng trước finished().
    const bool discard = cancel_->load() || result.cancelled;
    cancel_.reset();
    thinking_ = false;
    if (discard || paused_ || !isAITurn()) {
        refresh();
        return;
    }
    if (result.hasMove && result.move.color == game_.turn() &&
        (result.move.action == Action::Place || result.move.action == Action::Pass)) {
        perform(result.move);
        if (!isAITurn()) return;  /// Game đã nhận nước và đổi lượt hoặc chuyển sang chốt điểm.
    }
    paused_ = true;
    notice_.setText(QStringLiteral("The AI could not make a move. Select Resume AI to try again."));
    refresh();
}

void UI::newGame() {
    if (!confirmDiscard()) return;
    cancelSearch(cancel_);
    paused_ = false;
    options_.mode = mode_->currentData().toInt();
    options_.human = human_->currentData().toInt();
    options_.difficulty = difficulty_->currentData().toInt();
    game_.newGame(sizeChoice_->currentData().toInt(), handicap_->value());
    review_ = -1;
    dirty_ = false;
    matchId_ = QUuid::createUuid().toString(QUuid::WithoutBraces);
    matchName_ = QStringLiteral("Practice Game");
    notice_.clear();
    showGame();
    audio_.play("hieu_ung_bat_dau_van");
}
void UI::resetGame() {
    if (!confirmDiscard()) return;
    cancelSearch(cancel_);
    paused_ = false;
    game_.reset();

    matchId_ = QUuid::createUuid().toString(QUuid::WithoutBraces);
    matchName_ = QStringLiteral("Practice Game");
    review_ = -1;
    dirty_ = true;
    notice_.setText(QStringLiteral("Game reset."));
    refresh();
}
void UI::perform(Event event) {
    if (!atLiveBoard()) {
        notice_.setText(QStringLiteral("Reviewing a past move. Select Back to Game to continue."));
        return;
    }
    bool ok = false;
    switch (event.action) {
        case Action::Place: ok = game_.play(event.row, event.col); break;
        case Action::Pass: ok = game_.pass(); break;
        case Action::Resume: ok = game_.resume(); break;
        case Action::Resign:
            ok = game_.resign(event.color);
            if (ok) cancelSearch(cancel_);
            break;
        case Action::ScoreCompleted: ok = game_.completeScore(); break;
    }
    if (!ok) {
        notice_.setText(moveError(event.action == Action::Place ? game_.lastError() : Error::NotPlaying));
        return;
    }
    dirty_ = true;
    notice_.clear();
    if (event.action == Action::Place && game_.lastCaptured() > 0) {
        notice_.setText(QStringLiteral("%1 captured %2.")
                            .arg(color(event.color))
                            .arg(game_.lastCaptured()));
    }

    // Game chỉ cho phép chốt khi đã có hai lượt bỏ liên tiếp.
    if (event.action == Action::Pass && game_.completeScore()) {
        event.action = Action::ScoreCompleted;
        notice_.setText(QStringLiteral("Game over after two passes. %1 wins even in the worst case.")
                            .arg(color(game_.finalScore().winner())));
    }

    playMoveSound(event.action);
    refresh();
    if (event.action == Action::Place) board_.animateMove();
}

// recalc status_ và redraw board_
void UI::refresh() {
    if (pages_->currentIndex() == 0) return;
    startAI();
    
    // Lấy trạng thái review_ hoặc bàn cờ đang đánh hiện tại
    const State& state = review_ >= 0 ? game_.stateAt(review_) : game_.state();
    const bool live = atLiveBoard();
    const bool scoring = (state.phase == Phase::ScoringReview);
    const ScoreCheck check = (scoring && live) ? game_.checkScore() : ScoreCheck{};
    const bool aiTurn = isAITurn();

    if (notice_.text().isEmpty()) notice_.setText(live ? "Select a move below to review it." : "Select Back to Game to return to the current position.");
    refreshStatus(state, live, aiTurn, check);
    board_.setPosition(state.board, state.lastRow, state.lastCol); // vẽ lại trạng thái hiện tại
    refreshButtons(state.phase, live, aiTurn, check.canDeclareWinner);
    refreshHistory();
}


void UI::refreshStatus(const State& state, bool live, bool aiTurn, const ScoreCheck& check) {
    const bool scoring = (state.phase == Phase::ScoringReview);
    const bool finished = (state.phase == Phase::Finished);
    // Cập nhật tên ván và đánh dấu thay đổi chưa lưu.
    QString title = QStringLiteral("GoGame - %1").arg(matchName_);
    if (dirty_) title += QStringLiteral(" *");
    setWindowTitle(title);

     // update heading và score trên status_
    QString heading = color(state.turn) + QStringLiteral(" to play");
    if (options_.mode == 0) heading += state.turn == WHITE ? " (Player 1)" : " (Player 2)";
    if (aiTurn) heading += paused_ ? QStringLiteral(" (AI paused)")
                                   : QStringLiteral(" (AI thinking)");
    if (scoring) heading = QStringLiteral("Two passes - Score review");
    if (finished) {
        const int winner = (state.winnerByResign != EMPTY) ? state.winnerByResign : state.finalScore.winner();
        heading = winner == EMPTY ? QStringLiteral("Draw") : color(winner) + QStringLiteral(" wins");
    }
    if (!live) heading = QStringLiteral("Review - ") + heading;
    if ((scoring || finished) && state.winnerByResign == EMPTY) {
        const Score score = !scoring ? state.finalScore
            : live ? check.score : countArea(state.board, game_.komi2());
        heading += QStringLiteral("\n%1 score - Black %2 / White %3")
            .arg(scoring ? QStringLiteral("Estimated") : QStringLiteral("Final"))
            .arg(score.black2() / 2.0)
            .arg(score.white2() / 2.0);
        if (scoring && live) {
            if (check.hasUnresolvedGroups || score.neutral > 0) {
                heading += QStringLiteral("\nUnsettled groups: %1 - Neutral points: %2")
                    .arg(check.analysis.unresolvedGroups).arg(score.neutral);
            }
            if (check.canDeclareWinner) {
                heading += QStringLiteral("\n%1 has a winning lead. Select Confirm Score to finish.")
                    .arg(color(check.currentLeader));
            } else if (check.boardEmpty) {
                heading += QStringLiteral("\nThe board is empty. Select Resume Play to place a stone.");
            } else if (check.currentLeader == EMPTY) {
                heading += QStringLiteral("\nThe score is tied. Select Resume Play to continue.");
            } else {
                heading += QStringLiteral("\nThe result could still change. Select Resume Play to continue.");
            }
        }
    }
    status_.setText(QStringLiteral("%1 × %1 - Move %2 - %3")
        .arg(state.board.size)
        .arg(state.moveCount)
        .arg(heading));

    blackInfo_.setText(QStringLiteral("Black captures: %1")
        .arg(state.capturedBlack));

    whiteInfo_.setText(QStringLiteral("White captures: %1")
        .arg(state.capturedWhite));
}

void UI::refreshButtons(Phase phase, bool live, bool aiTurn, bool canFinalize) {
    // Bật/tắt các nút
    pass_->setEnabled(live && phase == Phase::Playing && !aiTurn);
    coord_.clear();
    coord_.setReadOnly(!(live && phase == Phase::Playing && !aiTurn));
    continueAI_->setVisible(aiTurn && paused_);
    resign_->setEnabled(live && phase != Phase::Finished);
    resume_->setVisible(live && phase == Phase::ScoringReview);
    finalize_->setVisible(live && phase == Phase::ScoringReview);
    finalize_->setEnabled(canFinalize);
    undo_->setEnabled(live && game_.canUndo());
    redo_->setEnabled(live && game_.canRedo());
    live_->setEnabled(!live);
}

void UI::refreshHistory() {

    // cập nhật thanh history_
    QSignalBlocker block(history_);
    history_->clear();
    QListWidgetItem* initial = new QListWidgetItem(QStringLiteral("Start"), history_);
    initial->setData(Qt::UserRole, 0);
    for (int i = 0; i < game_.end(); ++i) {
        QString text = historyText(game_.record()[i], game_.stateAt(i + 1), game_.board().size);
        if (i >= game_.cursor()) text += QStringLiteral(" [Redo]");
        QListWidgetItem* item = new QListWidgetItem(text, history_);
        item->setData(Qt::UserRole, i + 1);
    }
    history_->setCurrentRow(atLiveBoard() ? game_.cursor() : review_);
    history_->scrollToItem(history_->currentItem(), QAbstractItemView::EnsureVisible);
}
bool UI::confirmDiscard() {
    if (!dirty_) return true;
    QMessageBox box(QMessageBox::Question, "Unsaved Game", "Save your changes before continuing?",
                    QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, this);
    box.button(QMessageBox::Save)->setText("Save");
    box.button(QMessageBox::Discard)->setText("Don't Save");
    box.button(QMessageBox::Cancel)->setText("Cancel");
    int choice = box.exec();
    return choice == QMessageBox::Discard || (choice == QMessageBox::Save && saveMatch());
}

void UI::closeEvent(QCloseEvent* event) {
    if (!confirmDiscard()) {
        event->ignore();
        return;
    }
    paused_ = true;
    cancelSearch(cancel_);
    event->accept();
}

bool UI::saveMatch() {
    QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Save Game"), {}, "Go games (*.json)");
    if (path.isEmpty()) return false;
    if (QFileInfo(path).suffix().isEmpty()) path += ".json";
    QString error;
    const QString name = QFileInfo(path).completeBaseName();
    if (!SaveMatch(path, game_, options_, name, matchId_, paused_, error)) {
        QMessageBox::warning(this, QStringLiteral("Could Not Save Game"), error);
        return false;
    }
    matchName_ = name;
    dirty_ = false;
    notice_.setText(QStringLiteral("Saved %1").arg(QFileInfo(path).fileName()));
    refresh();
    return true;
}

void UI::loadMatch() {
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Load Game"), {}, "Go games (*.json)");
    if (path.isEmpty()) return;
    if (!confirmDiscard()) return;
    SavedMatch candidate;
    QString error;
    if (!LoadMatch(path, candidate, error)) {
        QMessageBox::warning(this, QStringLiteral("Could Not Load Game"), error);
        return;
    }
    cancelSearch(cancel_);
    options_ = candidate.options;
    paused_ = candidate.aiPaused;
    game_ = std::move(candidate.game);
    matchName_ = candidate.name;
    matchId_ = candidate.id;
    review_ = -1;
    dirty_ = false;
    sizeChoice_->setCurrentIndex(sizeChoice_->findData(game_.board().size));
    handicap_->setValue(game_.handicap());
    mode_->setCurrentIndex(mode_->findData(options_.mode));
    human_->setCurrentIndex(human_->findData(options_.human));
    difficulty_->setCurrentIndex(difficulty_->findData(options_.difficulty));
    notice_.setText(QStringLiteral("Loaded %1").arg(matchName_));
    showGame();
}

void UI::updateTheme() {
    const int preset = appearancePreset_->currentData().toInt();
    const bool custom = preset == -1;
    theme_->setEnabled(custom);
    stoneTheme_->setEnabled(custom);

    const int boardTheme = custom ? theme_->currentIndex() : preset;
    const int stones = custom ? stoneTheme_->currentIndex() : preset;
    board_.setTheme(boardTheme, stones);
    preview_->setTheme(boardTheme, stones);
    background_ = themeImage(boardTheme, "background");
    const QPixmap black = trimTransparent(themeImage(stones, "avatar_black"));
    const QPixmap white = trimTransparent(themeImage(stones, "avatar_white"));
    // Lấy tỉ lệ của ảnh ngắn hơn để phần nhìn thấy cân nhau.
    const double ratio = std::min(double(black.height()) / qMax(1, black.width()),
                                  double(white.height()) / qMax(1, white.width()));
    blackAvatar_->setImage(black, ratio);
    whiteAvatar_->setImage(white, ratio);
    update();
}

void UI::updateVolume() {
    audio_.setVolume(music_->isChecked() ? musicVolume_->value() : 0,
                     effects_->isChecked() ? effectsVolume_->value() : 0);
}
void UI::playMoveSound(Action action) {
    if (action == Action::Place) {
        QCheckBox* sound = game_.lastCaptured() ? captureSound_ : placeSound_;
        if (!sound->isChecked()) return;
        audio_.play(game_.lastCaptured() ? "hieu_ung_bat_quan" : "hieu_ung_dat_quan");
    } else if (action == Action::Pass) {
        audio_.play("hieu_ung_bo_luot");
    } else if (action == Action::ScoreCompleted && scoreSound_->isChecked()) {
        audio_.play("hieu_ung_xac_nhan_chot_diem");
    }
}

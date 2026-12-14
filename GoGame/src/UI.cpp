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
namespace {
void cancelSearch(const std::shared_ptr<std::atomic_bool>& flag) {
    if (flag) flag->store(true);
}
QString color(int value) {
    return value == BLACK ? QStringLiteral("Đen") : QStringLiteral("Trắng");
}

QString moveError(Error error) {
    switch (error) {
        case Error::Occupied: return QStringLiteral("Occupied: Giao điểm đã có quân.");
        case Error::Suicide: return QStringLiteral("Suicide: Tự sát! Nước này khiến nhóm quân của bạn hết khí.");
        case Error::Superko: return QStringLiteral("Superko: Nước này lặp lại thế cờ đã xuất hiện trong trận.");
        default: return QStringLiteral("Thao tác không hợp lệ");
    }
}
//create and add that button (addWidget) into row
QPushButton* createButton(QHBoxLayout* row, const QString& title) {
    QPushButton* res = new QPushButton(title);
    row->addWidget(res);
    return res;
}

QString historyText(const Event& event, const State& after, int size) {
    if (event.action == Action::Place)
        return QStringLiteral("%1. %2 %3")
            .arg(after.moveCount)
            .arg(color(event.color), QString::fromStdString(formatCoord(size, event.row, event.col)));
    if (event.action == Action::Pass)
        return QStringLiteral("%1. %2 bỏ lượt")
            .arg(after.moveCount)
            .arg(color(event.color));
    if (event.action == Action::ScoreCompleted) return QStringLiteral("Chốt điểm");
    if (event.action == Action::Resume) return QStringLiteral("Chơi tiếp");
    return color(event.color) + QStringLiteral(" đầu hàng");
}
}// local function, only in UI

UI::UI() {
    setWindowTitle(QStringLiteral("GoGame"));
    resize(900, 700);
    QVBoxLayout* root = new QVBoxLayout(this);
    pages_ = new QStackedWidget;
    root->addWidget(pages_);
    createHome();  // Trang 0, Qt hiển thị trang được thêm đầu tiên.

    QWidget* gamePage = new QWidget;
    pages_->addWidget(gamePage);  // Trang 1.
    QVBoxLayout* layout = new QVBoxLayout(gamePage);
    createSetup(layout);
    createActions(layout);
    createBoardArea(layout);
    connectEvents();
    matchId_ = QUuid::createUuid().toString(QUuid::WithoutBraces);
    matchName_ = QStringLiteral("Ván tập");

    updateVolume();
    audio_.setScene(false); // vì lúc mở app đang trong sảnh home, nên chưa có audio này
    updateTheme();
    refresh();
}
void UI::createHome() {
    QWidget* homePage = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(homePage);
    layout->addStretch();
    layout->addWidget(new QLabel(QStringLiteral("GoGame")), 0, Qt::AlignHCenter);

    QHBoxLayout* row = new QHBoxLayout;
    QPushButton* start = createButton(row, QStringLiteral("Ván mới"));
    QPushButton* resume = createButton(row, QStringLiteral("Tiếp tục ván"));
    QPushButton* load = createButton(row, QStringLiteral("Mở ván đã lưu"));
    QPushButton* exit = createButton(row, QStringLiteral("Thoát"));
    
    layout->addLayout(row);
    layout->addStretch();
    pages_->addWidget(homePage);
    
    connect(start, &QPushButton::clicked, this, &UI::newGame);
    connect(resume, &QPushButton::clicked, this, &UI::showGame);
    connect(load, &QPushButton::clicked, this, &UI::loadMatch);
    connect(exit, &QPushButton::clicked, this, &QWidget::close);
}

void UI::showGame() {
    pages_->setCurrentIndex(1);
    audio_.setScene(true);
    refresh();
}

void UI::goHome() {
    pages_->setCurrentIndex(0);
    cancelSearch(cancel_);
    audio_.setScene(false);
}

// Tạo combobox, checkbox, avatar và nút Lưu/Mở
void UI::createSetup(QVBoxLayout* layout) {
    QHBoxLayout* setup = new QHBoxLayout;
    sizeChoice_ = new QComboBox;
    for (int size: {9, 13, 19}) sizeChoice_->addItem(QString::number(size), size);
    handicap_ = new QSpinBox;
    handicap_->setRange(0, 5);
    
    setup->addWidget(new QLabel(QStringLiteral("Cỡ bàn")));
    setup->addWidget(sizeChoice_);
    setup->addWidget(new QLabel(QStringLiteral("Chấp")));
    setup->addWidget(handicap_);
    new_ = createButton(setup, QStringLiteral("Tạo ván"));
    reset_ = createButton(setup, QStringLiteral("Reset ván"));
    setup->addStretch();

    home_ = createButton(setup, QStringLiteral("Về sảnh"));

    save_ = createButton(setup, QStringLiteral("Lưu ván"));
    load_ = createButton(setup, QStringLiteral("Mở ván"));
    layout->addLayout(setup);

    auto* players = new QHBoxLayout;
    mode_ = new QComboBox;
    mode_->addItem(QStringLiteral("Hai người"), 0);
    mode_->addItem(QStringLiteral("Chơi với máy"), 1);
    human_ = new QComboBox;
    human_->addItem(QStringLiteral("Đen"), BLACK);
    human_->addItem(QStringLiteral("Trắng"), WHITE);
    difficulty_ = new QComboBox;
    difficulty_->addItem(QStringLiteral("Dễ"), 0);
    difficulty_->addItem(QStringLiteral("Vừa"), 1);
    difficulty_->addItem(QStringLiteral("Khó"), 2);
    players->addWidget(new QLabel(QStringLiteral("Chế độ")));
    players->addWidget(mode_);
    players->addWidget(new QLabel(QStringLiteral("Bạn cầm")));
    players->addWidget(human_);
    players->addWidget(new QLabel(QStringLiteral("Độ khó")));
    players->addWidget(difficulty_);
    players->addStretch();
    layout->addLayout(players);

    QHBoxLayout* appearance = new QHBoxLayout;
    createSettings(appearance);
    appearance->addStretch();
    blackAvatar_.setToolTip(QStringLiteral("Đen"));
    whiteAvatar_.setToolTip(QStringLiteral("Trắng"));
    appearance->addWidget(&blackAvatar_);
    appearance->addWidget(&whiteAvatar_);
    layout->addLayout(appearance);
}
void UI::createSettings(QHBoxLayout* row) {
    QPushButton* button = createButton(row, QStringLiteral("Cài đặt"));
    QDialog* settings = new QDialog(this);
    settings->setWindowTitle(QStringLiteral("Cài đặt"));
    QFormLayout* form = new QFormLayout(settings);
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
    appearancePreset_->addItem(QStringLiteral("Cổ điển"), 0);
    appearancePreset_->addItem(QStringLiteral("Naruto"), 1);
    appearancePreset_->addItem(QStringLiteral("Batman"), 2);
    appearancePreset_->addItem(QStringLiteral("Tùy chỉnh"), -1);
    form->addRow(QStringLiteral("Bộ giao diện"), appearancePreset_);

    form->addRow(QStringLiteral("Mặt bàn"), theme_);
    form->addRow(QStringLiteral("Kiểu quân"), stoneTheme_);
    form->addRow(QStringLiteral("Bộ hiệu ứng"), soundTheme);
    form->addRow(QStringLiteral("Bộ nhạc"), musicTheme);

    music_ = new QCheckBox(QStringLiteral("Bật nhạc nền"));
    effects_ = new QCheckBox(QStringLiteral("Bật hiệu ứng"));
    effects_->setChecked(true);
    musicVolume_ = new QSlider(Qt::Horizontal);
    effectsVolume_ = new QSlider(Qt::Horizontal);
    musicVolume_->setRange(0, 100);
    effectsVolume_->setRange(0, 100);
    musicVolume_->setValue(20);
    effectsVolume_->setValue(65);
    form->addRow(music_, musicVolume_);
    form->addRow(effects_, effectsVolume_);

    QPushButton* close = new QPushButton(QStringLiteral("Đóng"));
    form->addRow(close);
    connect(button, &QPushButton::clicked, settings, &QDialog::open);
    connect(close, &QPushButton::clicked, settings, &QDialog::accept);
    connect(soundTheme, &QComboBox::currentIndexChanged, &audio_, &Audio::setTheme);
    connect(musicTheme, &QComboBox::currentIndexChanged, &audio_, &Audio::setMusicTheme);
}

//Tạo các nút hành động
void UI::createActions(QVBoxLayout* layout) {
    QHBoxLayout* actions = new QHBoxLayout;
    pass_ = createButton(actions, QStringLiteral("Bỏ lượt"));
    resign_ = createButton(actions, QStringLiteral("Đầu hàng"));
    resume_ = createButton(actions, QStringLiteral("Chơi tiếp"));
    undo_ = createButton(actions, QStringLiteral("Undo"));
    redo_ = createButton(actions, QStringLiteral("Redo"));
    live_ = createButton(actions, QStringLiteral("Hiện tại"));
    continueAI_ = createButton(actions, QStringLiteral("Cho máy đi tiếp"));
    actions->addStretch();
    layout->addLayout(actions);
}

// Tạo khu vực bàn cờ
void UI::createBoardArea(QVBoxLayout* layout){
    //decor status_
    status_.setWordWrap(true);
    status_.setStyleSheet("background: #e8eee9; color: #23352f; padding: 10px; font-weight: 600;"); // TEMP DECORATION. not sure it is good or not <(")
    layout->addWidget(&status_);

    //decor board_
    layout->addWidget(&board_, 1);
    
    //decor notice_
    notice_.setWordWrap(true);
    notice_.setMinimumHeight(26);
    layout->addWidget(&notice_);

    //add scoring
    QHBoxLayout* scoring = new QHBoxLayout;
    finalize_ = createButton(scoring, QStringLiteral("Chốt điểm"));
    layout->addLayout(scoring);
    
    //decor history_
    history_ = new QListWidget;
    history_->setMaximumHeight(94);
    history_->setFlow(QListView::LeftToRight);
    history_->setWrapping(false);
    history_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    layout->addWidget(history_, 1);
}

// Kết nối các events, bao gồm cả đổi thêm, nhạc, hiệu ứng, các nút và lịch sử
void UI::connectEvents() {
    connect(home_, &QPushButton::clicked, this, &UI::goHome);
    auto updateSetup = [this] {
        const bool versusAI = mode_->currentData().toInt() == 1;
        human_->setEnabled(versusAI);
        difficulty_->setEnabled(versusAI);
    };
    connect(mode_, &QComboBox::currentIndexChanged, this, updateSetup);
    updateSetup();

    board_.onIntersection = [this](int row, int col) {
        if (isAITurn()) return;
        perform({Action::Place, row, col, game_.turn()});
    };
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
    
    connect(sizeChoice_, &QComboBox::currentIndexChanged, this, [this] {
        handicap_->setMaximum(sizeChoice_->currentData().toInt() == 9 ? 5 : 9);
    });
    connect(new_, &QPushButton::clicked, this, &UI::newGame);
    connect(reset_, &QPushButton::clicked, this, &UI::resetGame);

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
        if (QMessageBox::question(this, QStringLiteral("Đầu hàng"), QStringLiteral("Xác nhận đầu hàng?")) == QMessageBox::Yes)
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

    connect(save_, &QPushButton::clicked, this, &UI::saveMatch);
    connect(load_, &QPushButton::clicked, this, &UI::loadMatch);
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
    notice_.setText(QStringLiteral("Máy chưa thực hiện được nước đi. Bạn có thể cho máy thử lại."));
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
    matchName_ = QStringLiteral("Ván tập");
    notice_.clear();
    showGame();
    audio_.play("hieu_ung_bat_dau_van");
}
void UI::resetGame() {
    if (!confirmDiscard()) return;
    cancelSearch(cancel_);
    paused_ = false;
    game_.reset();
    review_ = -1;
    dirty_ = true;
    notice_.setText(QStringLiteral("Đã đặt lại ván."));
    refresh();
}
void UI::perform(Event event) {
    if (!atLiveBoard()) {
        notice_.setText(QStringLiteral("Đang xem lại.  Bấm 'Hiện tại' để tiếp tục."));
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
        case Action::ScoreCompleted:
            ok = (game_.phase() == Phase::ScoringReview && game_.checkScore().canDeclareWinner && game_.completeScore());
            break;
    }
    if (!ok) {
        notice_.setText(moveError(event.action == Action::Place ? game_.lastError() : Error::NotPlaying));
        return;
    }
    dirty_ = true;
    notice_.clear();
    if (event.action == Action::Place && game_.lastCaptured() > 0) {
        notice_.setText(QStringLiteral("%1 bắt %2 quân.")
                            .arg(color(event.color))
                            .arg(game_.lastCaptured()));
    }

    playMoveSound(event.action);
    refresh();
}

// recalc status_ và redraw board_
void UI::refresh() {
    startAI();
    
    // Lấy trạng thái review_ hoặc bàn cờ đang đánh hiện tại
    const State& state = review_ >= 0 ? game_.stateAt(review_) : game_.state();
    const bool live = atLiveBoard();
    const bool scoring = (state.phase == Phase::ScoringReview);
    const ScoreCheck check = (scoring && live) ? game_.checkScore() : ScoreCheck{};
    const bool aiTurn = isAITurn();
   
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
    QString heading = QStringLiteral("Lượt ") + color(state.turn);
    if (aiTurn) heading += paused_ ? QStringLiteral(" (máy đang tạm dừng)")
                                   : QStringLiteral(" (máy đang nghĩ)");
    if (scoring) heading = QStringLiteral("Hai lượt bỏ liên tiếp - kiểm tra cuối ván");
    if (finished) {
        const int winner = (state.winnerByResign != EMPTY) ? state.winnerByResign : state.finalScore.winner();
        heading = winner == EMPTY ? QStringLiteral("Hòa") : color(winner) + QStringLiteral(" thắng");
    }
    if (!live) heading = QStringLiteral("Xem lại - ") + heading;
    if ((scoring || finished) && state.winnerByResign == EMPTY) {
        const Score score = !scoring ? state.finalScore
            : live ? check.score : countArea(state.board, game_.komi2());
        heading += QStringLiteral("\nĐiểm %1 - Đen %2 / Trắng %3")
            .arg(scoring ? QStringLiteral("tạm tính") : QStringLiteral("số"))
            .arg(score.black2() / 2.0)
            .arg(score.white2() / 2.0);
        if (scoring && live) {
            if (score.neutral > 0) {
                heading += QStringLiteral("\nÔ trung lập: %1").arg(score.neutral);
            }
            if (check.canDeclareWinner && score.neutral > 0) {
                heading += QStringLiteral(" - đủ chênh lệch để chốt điểm");
            } else if (!check.canDeclareWinner) {
                QString reason;
                if (check.boardEmpty) reason = QStringLiteral("bàn cờ đang trống");
                else if (check.hasUnresolvedGroups) {
                    reason = QStringLiteral("%1 nhóm chưa rõ").arg(check.analysis.unresolvedGroups);
                } else if (check.currentLeader == EMPTY) {
                    reason = QStringLiteral("điểm hai bên đang hòa");
                } else {
                    reason = QStringLiteral("các ô trung lập vẫn có thể ảnh hưởng kết quả");
                }
                heading += QStringLiteral("\nChưa thể chốt điểm: %1").arg(reason);
            }
        }
    }
    status_.setText(heading + QStringLiteral("\nBàn %1 x %1 - Nước %2 - Bắt quân: Đen %3 / Trắng %4")
        .arg(state.board.size)
        .arg(state.moveCount)
        .arg(state.capturedBlack)
        .arg(state.capturedWhite));
}

void UI::refreshButtons(Phase phase, bool live, bool aiTurn, bool canFinalize) {
    // Bật/tắt các nút
    pass_->setEnabled(live && phase == Phase::Playing && !aiTurn);
    continueAI_->setVisible(aiTurn && paused_);
    resign_->setEnabled(live && phase != Phase::Finished);
    resume_->setEnabled(live && phase == Phase::ScoringReview);
    finalize_->setEnabled(canFinalize);
    undo_->setEnabled(live && game_.canUndo());
    redo_->setEnabled(live && game_.canRedo());
    live_->setEnabled(!live);
}

void UI::refreshHistory() {

    // cập nhật thanh history_
    QSignalBlocker block(history_);
    history_->clear();
    QListWidgetItem* initial = new QListWidgetItem(QStringLiteral("Bắt đầu"), history_);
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
    return QMessageBox::warning(this, QStringLiteral("Ván chưa lưu"),
        QStringLiteral("Bỏ các thay đổi chưa lưu?"), QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Discard;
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

void UI::saveMatch() {
    QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Lưu ván"), {}, "Go match (*.json)");
    if (path.isEmpty()) return;
    if (QFileInfo(path).suffix().isEmpty()) path += ".json";
    QString error;
    if (!SaveMatch(path, game_, options_, matchName_, matchId_, paused_, error)) {
        QMessageBox::warning(this, QStringLiteral("Lưu thất bại"), error);
        return;
    }
    dirty_ = false;
    notice_.setText(QStringLiteral("Đã lưu %1").arg(QFileInfo(path).fileName()));
    refresh();
}

void UI::loadMatch() {
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Mở ván"), {}, "Go match (*.json)");
    if (path.isEmpty()) return;
    SavedMatch candidate;
    QString error;
    if (!LoadMatch(path, candidate, error)) {
        QMessageBox::warning(this, QStringLiteral("Không mở được ván"), error);
        return;
    }
    if (!confirmDiscard()) return;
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
    notice_.setText(QStringLiteral("Đã mở %1").arg(matchName_));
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
    blackAvatar_.setPixmap(themeImage(stones, "avatar_black")
        .scaled(36, 36, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    whiteAvatar_.setPixmap(themeImage(stones, "avatar_white")
        .scaled(36, 36, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void UI::updateVolume() {
    audio_.setVolume(music_->isChecked() ? musicVolume_->value() : 0,
                     effects_->isChecked() ? effectsVolume_->value() : 0);
}
void UI::playMoveSound(Action action) {
    if (action == Action::Place) {
        audio_.play(game_.lastCaptured() ? "hieu_ung_bat_quan" : "hieu_ung_dat_quan");
    } else if (action == Action::Pass) {
        audio_.play("hieu_ung_bo_luot");
    } else if (action == Action::ScoreCompleted) {
        audio_.play("hieu_ung_xac_nhan_chot_diem");
    }
}

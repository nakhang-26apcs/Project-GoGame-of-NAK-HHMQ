#include "UI.h"

#include <QPushButton>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QListWidget>
#include <QSignalBlocker>

namespace {
QString color(int value) {
    return value == BLACK ? QStringLiteral("Đen") : QStringLiteral("Trắng");
}

QString moveError(Error error) {
    switch (error) {
        case Error::Occupied: return QStringLiteral("Giao điểm đã có quân.");
        case Error::Suicide: return QStringLiteral("Tự sát! Nước này khiến nhóm quân của bạn hết khí.");
        case Error::Superko: return QStringLiteral("Nước này lặp lại thế cờ đã xuất hiện trong trận.");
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
}/// local function, only in UI
UI::UI() {
    setWindowTitle(QStringLiteral("GoGame"));
    resize(900, 700);
    QVBoxLayout* layout = new QVBoxLayout(this);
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
    setup->addStretch();
    layout->addLayout(setup);

    QHBoxLayout* actions = new QHBoxLayout;
    pass_ = createButton(actions, QStringLiteral("Bỏ lượt"));
    resign_ = createButton(actions, QStringLiteral("Đầu hàng"));
    resume_ = createButton(actions, QStringLiteral("Chơi tiếp"));
    undo_ = createButton(actions, QStringLiteral("Undo"));
    redo_ = createButton(actions, QStringLiteral("Redo"));
    live_ = createButton(actions, QStringLiteral("Hiện tại"));
    actions->addStretch();
    layout->addLayout(actions);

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

    //decor history_
    QHBoxLayout* scoring = new QHBoxLayout;
    finalize_ = createButton(scoring, QStringLiteral("Chốt điểm"));
    layout->addLayout(scoring);
    history_ = new QListWidget;
    history_->setMaximumHeight(94);
    history_->setFlow(QListView::LeftToRight);
    history_->setWrapping(false);
    history_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    layout->addWidget(history_);
    
    
    board_.onIntersection = [this](int row, int col) {
        perform({Action::Place, row, col, game_.turn()});
    };
    
    connect(sizeChoice_, &QComboBox::currentIndexChanged, this, [this] {
        handicap_->setMaximum(sizeChoice_->currentData().toInt() == 9 ? 5 : 9);
    });
    connect(new_, &QPushButton::clicked, this, &UI::newGame);
    connect(pass_, &QPushButton::clicked, this, [this] {
        perform({Action::Pass, -1, -1, game_.turn()});
    });
    connect(resume_, &QPushButton::clicked, this, [this] {
        perform({Action::Resume});
    });
    connect(resign_, &QPushButton::clicked, this, [this] {
        // Xác thực 2 bước <(")
        if (QMessageBox::question(this, QStringLiteral("Đầu hàng"), QStringLiteral("Xác nhận đầu hàng?")) == QMessageBox::Yes)
            perform({Action::Resign, -1, -1, game_.turn()});
    });

    connect(finalize_, &QPushButton::clicked, this, [this] {perform({Action::ScoreCompleted});});
    connect(undo_, &QPushButton::clicked, this, [this] {
        if (!game_.undo()) return; // Chưa có chức năng không hợp lệ nút sẽ có màu khác, sẽ thêm sau
        notice_.clear();
        refresh();
    });
    connect(redo_, &QPushButton::clicked, this, [this] {
        if (!game_.redo()) return; // Chưa có chức năng không hợp lệ nút sẽ có màu khác, sẽ thêm sau
        notice_.clear();
        refresh();
    });
    connect(live_, &QPushButton::clicked, this, [this] {
        review_ = -1;
        notice_.clear();
        refresh();
    });
    connect(history_, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        review_ = item->data(Qt::UserRole).toInt();
        notice_.clear();
        refresh();
    });
    refresh();
}
bool UI::atLiveBoard() const {
    return review_ < 0;
}
void UI::newGame() {
    game_.newGame(sizeChoice_->currentData().toInt(), handicap_->value());
    review_ = -1;
    notice_.clear();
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
        case Action::Resign: ok = game_.resign(event.color); break;
        case Action::ScoreCompleted:
            ok = (game_.phase() == Phase::ScoringReview && game_.checkScore().canDeclareWinner && game_.completeScore());
            break;
    }
    if (!ok) {
        notice_.setText(moveError(event.action == Action::Place ? game_.lastError() : Error::NotPlaying));
        return;
    }
    notice_.clear();
    refresh();
}

// recalc status_ và redraw board_
void UI::refresh() {

    // Lấy trạng thái review_ hoặc bàn cờ đang đánh hiện tại
    const State& state = review_ >= 0 ? game_.stateAt(review_) : game_.state();
    const bool live = atLiveBoard();
    const bool playing = (state.phase == Phase::Playing);
    const bool scoring = (state.phase == Phase::ScoringReview);
    const bool finished = (state.phase == Phase::Finished);
    const ScoreCheck check = (scoring && live) ? game_.checkScore() : ScoreCheck{}; 

    // update heading và score trên status_
    QString heading = QStringLiteral("Lượt ") + color(game_.turn());
    if (scoring) heading = QStringLiteral("Hai lượt bỏ liên tiếp - kiểm tra cuối ván");
    if (finished) {
        const int winner = (state.winnerByResign != EMPTY) ? state.winnerByResign : state.finalScore.winner();
        heading = winner == EMPTY ? QStringLiteral("Hòa") : color(winner) + QStringLiteral(" thắng");
    }
    if (!live) heading = QStringLiteral("Xem lại - ") + heading;
    if ((scoring || finished) && state.winnerByResign == EMPTY) {
        const Score score = scoring ? countArea(state.board, game_.komi2()) : state.finalScore;
        heading += QStringLiteral("\nĐiểm %1 - Đen %2 / Trắng %3")
            .arg(scoring ? QStringLiteral("tạm tính") : QStringLiteral("số"))
            .arg(score.black2() / 2.0)
            .arg(score.white2() / 2.0);
        if (scoring && live && !check.canDeclareWinner) {
            heading += QStringLiteral(" - chưa thể chốt (%1 nhóm chưa rõ)")
                .arg(check.analysis.unresolvedGroups);
        }
    }
    status_.setText(heading + QStringLiteral("\nBàn %1 x %1 - Nước %2 - Bắt quân: Đen %3 / Trắng %4")
        .arg(state.board.size)
        .arg(state.moveCount)
        .arg(state.capturedBlack)
        .arg(state.capturedWhite));

    // vẽ lại trạng thái hiện tại
    board_.setPosition(state.board, state.lastRow, state.lastCol);

    // Bật/tắt các nút
    pass_->setEnabled(live && playing);
    resign_->setEnabled(live && !finished);
    resume_->setEnabled(live && scoring);
    finalize_->setEnabled(live && scoring && check.canDeclareWinner);
    undo_->setEnabled(live && game_.canUndo());
    redo_->setEnabled(live && game_.canRedo());
    live_->setEnabled(!live);

    // cập nhật thanh history_
    QSignalBlocker block(history_);
    history_->clear();
    QListWidgetItem* initial = new QListWidgetItem(QStringLiteral("Bắt đầu"), history_);
    initial->setData(Qt::UserRole, 0);
    for (int i = 0; i < game_.end(); ++i) {
        QString text = historyText(game_.record()[i], game_.stateAt(i + 1), state.board.size);
        if (i >= game_.cursor()) text += QStringLiteral(" [Redo]");
        QListWidgetItem* item = new QListWidgetItem(text, history_);
        item->setData(Qt::UserRole, i + 1);
    }
    history_->setCurrentRow(live ? game_.cursor() : review_);
}


#include "UI.h"

#include <QPushButton>
#include <QVBoxLayout>
#include <QMessageBox>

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
}/// local function, only in UI
UI::UI() {
    setWindowTitle(QStringLiteral("GoGame"));
    resize(720, 700);
    QVBoxLayout* layout = new QVBoxLayout(this);
    
    QHBoxLayout* setup = new QHBoxLayout;
    sizeChoice_ = new QComboBox;
    for (int size: {9, 13, 19}) {
        sizeChoice_->addItem(QString::number(size), size);
    }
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

    refresh();
}
bool UI::atLiveBoard() const {
    return true;
}
void UI::newGame() {
    game_.newGame(sizeChoice_->currentData().toInt(), handicap_->value());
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
        case Action::ScoreCompleted: break;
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
    const bool playing = (game_.phase() == Phase::Playing);
    const bool scoring = (game_.phase() == Phase::ScoringReview);

    QString heading = QStringLiteral("Lượt ") + color(game_.turn());
    if (scoring) heading = QStringLiteral("Hai lượt bỏ liên tiếp - kiểm tra cuối ván");
    if (game_.phase() == Phase::Finished) {
        const int winner = (game_.winnerByResign() != EMPTY) ? game_.winnerByResign() : game_.finalScore().winner();
        heading = winner == EMPTY ? QStringLiteral("Hòa") : color(winner) + QStringLiteral(" thắng");
    }

    status_.setText(heading + QStringLiteral("\nBàn %1 x %1 - Nước %2 - Bắt quân: Đen %3 / Trắng %4")
        .arg(game_.board().size).arg(game_.moveCount()).arg(game_.capturedBlack()).arg(game_.capturedWhite()));
    board_.setPosition(game_.board(), game_.lastRow(), game_.lastCol());

    bool live = atLiveBoard();
    pass_->setEnabled(live && playing);
    resign_->setEnabled(live && game_.phase() != Phase::Finished);
    resume_->setEnabled(live && scoring);
}


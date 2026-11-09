#include "UI.h"

#include <QPushButton>
#include <QVBoxLayout>
#include <QMessageBox>

void UI::mark(int row, int col) {
    Board stones(9);
    stones.set(row, col, BLACK);
    board_.setPosition(stones, row, col);
    status_.setText(QStringLiteral("Giao điểm %1   ·   row=%2, col=%3")
        .arg(QString::fromStdString(formatCoord(stones.size, row, col))).arg(row).arg(col));
}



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
    new_ = new QPushButton(QStringLiteral("Tạo ván"));

    setup->addWidget(new QLabel(QStringLiteral("Cỡ bàn")));
    setup->addWidget(sizeChoice_);
    setup->addWidget(handicap_);
    setup->addWidget(new_);

    layout->addLayout(setup);

    QHBoxLayout* actions = new QHBoxLayout;
    pass_ = new QPushButton(QStringLiteral("Bỏ lượt"));
    resign_ = new QPushButton(QStringLiteral("Đầu hàng"));
    resume_ = new QPushButton(QStringLiteral("Chơi tiếp"));
    
    actions->addWidget(pass_);
    actions->addWidget(resign_);
    actions->addWidget(resume_);

    layout->addLayout(actions);

    layout->addWidget(&status_);
    layout->addWidget(&board_);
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
        perform({Action::Resign, -1, -1, game_.turn()});
    });

    refresh();
}

void UI::newGame() {
    game_.newGame(sizeChoice_->currentData().toInt(), handicap_->value());
    notice_.clear();
    refresh();
}

void UI::perform(Event event) {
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

    pass_->setEnabled(playing);
    resign_->setEnabled(game_.phase() != Phase::Finished);
    resume_->setEnabled(scoring);
}


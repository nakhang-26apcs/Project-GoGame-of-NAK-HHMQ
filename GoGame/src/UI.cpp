#include "UI.h"

#include <QPushButton>
#include <QVBoxLayout>

void UI::mark(int row, int col) {
    Board stones(9);
    stones.set(row, col, BLACK);
    board_.setPosition(stones, row, col);
    status_.setText(QStringLiteral("Giao điểm %1   ·   row=%2, col=%3")
        .arg(QString::fromStdString(formatCoord(stones.size, row, col))).arg(row).arg(col));
}

UI::UI() {
    setWindowTitle(QStringLiteral("GoGame"));
    resize(640, 680);
    QVBoxLayout* layout = new QVBoxLayout(this);
    QLabel* title = new QLabel(QStringLiteral("BÀN CỜ 9 x 9"));
    QFont font = title->font(); // Hàm title->font() trả về hằng (const QFont&): Qt khóa không cho sửa trực tiếp thuộc tính phông chữ bên trong title
    font.setBold(true);
    font.setPointSize(16);
    title->setFont(font);
    layout->addWidget(title);
    layout->addWidget(new QLabel(QStringLiteral("Click một giao điểm để đặt quân thử và đọc tọa độ.")));
    layout->addWidget(&board_, 1);
    layout->addWidget(&status_);
    QPushButton* clear = new QPushButton(QStringLiteral("Xóa quân thử"));
    layout->addWidget(clear);

    board_.onIntersection = [this](int row, int col) { mark(row, col); };
    connect(clear, &QPushButton::clicked, this, [this]() {
        board_.setPosition(Board(9));
        status_.setText(QStringLiteral("Chờ click vào bàn."));
    });
}


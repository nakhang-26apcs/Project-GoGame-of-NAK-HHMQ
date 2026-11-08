#include "BoardWidget.h"
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>

BoardWidget::BoardWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(300, 300);
}

QRectF BoardWidget::grid() const {
    double side = std::min(width(), height()) - 64;
    return {(width() - side) / 2, (height() - side) / 2, side, side};
}

void BoardWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QRectF box = grid();
    const int size = board_.size;
    const double step = box.width() / (size - 1);

    auto pixel = [&](int row, int col) {
        return QPointF(box.left() + col * step, box.top() + row * step);
    };
    painter.fillRect(box.adjusted(-25, -25, 25, 25), QColor("#dfb77b"));
    painter.setPen(QColor("#604027"));
    for (int i = 0; i < size; ++i) {
        painter.drawLine(pixel(i, 0), pixel(i, size - 1));
        painter.drawLine(pixel(0, i), pixel(size - 1, i));
        painter.drawText(QRectF(pixel(0, i).x() - 9, box.top() - 24, 18, 20),
                         Qt::AlignCenter, QString(QChar(columnToChar(i))));
        painter.drawText(QRectF(box.left() - 23, pixel(i, 0).y() - 9, 20, 18),
                         Qt::AlignCenter, QString::number(size - i));
    }

    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            const int stone = board_.at(row, col);
            if (stone == EMPTY) continue;
            painter.setPen(QColor("#49443b"));
            painter.setBrush(stone == 1 ? QColor("#20282d") : QColor("#fff9e9"));
            painter.drawEllipse(pixel(row, col), step * .43, step * .43);
        }
    }
    if (lastRow_ >= 0 && lastCol_ >= 0) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor("#c98134"), 2));
        painter.drawEllipse(pixel(lastRow_, lastCol_), step * .15, step * .15);
    }
}
void BoardWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton || !onIntersection) return;
    const QRectF box = grid();
    const int size = board_.size;
    const double step = box.width() / (size - 1);
    const double x = (event->position().x() - box.left()) / step;
    const double y = (event->position().y() - box.top()) / step;
    const int col = int(std::lround(x));
    const int row = int(std::lround(y));
    if (row < 0 || row >= size || col < 0 || col >= size) return;
    if (std::hypot(x - col, y - row) <= .44) onIntersection(row, col);
}

void BoardWidget::setPosition(const Board& board, int lastRow, int lastCol) {
    board_ = board;
    lastRow_ = lastRow;
    lastCol_ = lastCol;
    update();
}

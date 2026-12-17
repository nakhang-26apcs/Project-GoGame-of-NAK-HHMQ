#include "BoardWidget.h"
#include "Assets.h"
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>

BoardWidget::BoardWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(300, 300);
}
void BoardWidget::animateMove() {
    if (!board_.inside(lastRow_, lastCol_)) return;
    // Mỗi quân mới có hiệu ứng riêng -> Qt tự xóa khi chạy xong và QPointer trở về null.
    auto* animation = new QVariantAnimation(this);
    placements_[lastRow_][lastCol_] = animation;
    animation->setDuration(140);
    animation->setStartValue(0.65);
    animation->setEndValue(1.0);
    connect(animation, &QVariantAnimation::valueChanged, this, [this] {update();});
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}
void BoardWidget::setTheme(int boardTheme, int stoneTheme) {
    theme_ = boardTheme;
    wood_ = themeImage(boardTheme, "board");
    black_ = trimTransparent(themeImage(stoneTheme, "black"));
    white_ = trimTransparent(themeImage(stoneTheme, "white"));
    stonePixels_ = 0;
    lastMove_ = themeImage(stoneTheme, "danh_dau_nuoc_vua_di.svg");
    update();
}

QRectF BoardWidget::grid() const {
    // Chừa chỗ cho cả quân ở rìa bàn và chữ tọa độ của bàn cờ khi phóng to window.
    const double length = std::min(width(), height());
    const double margin = std::max(29.0, length * .45 / (board_.size - 1) + 17);
    const double side = length - 2 * margin;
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
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    const double margin = (std::min(width(), height()) - box.width()) / 2 - 4;
    const double labelOffset = (margin + step * .43) / 2;
    QRect surface = box.adjusted(-margin, -margin, margin, margin).toAlignedRect();
    if (wood_.isNull()) painter.fillRect(surface, QColor("#dfb77b"));
    else painter.drawPixmap(surface, wood_);
    painter.setPen(QColor(theme_ == 0 || wood_.isNull() ? "#302116" : "#e4d2b4"));
    auto pieceRect = [&](int row, int col, double radius) {
        QPointF center = pixel(row, col);
        return QRectF(center.x() - radius, center.y() - radius, radius * 2, radius * 2);
    };
    for (int i = 0; i < size; ++i) {
        painter.drawLine(pixel(i, 0), pixel(i, size - 1));
        painter.drawLine(pixel(0, i), pixel(size - 1, i));
        painter.drawText(QRectF(pixel(0, i).x() - 9, box.top() - labelOffset - 10, 18, 20),
                         Qt::AlignCenter, QString(QChar(columnToChar(i))));
        painter.drawText(QRectF(box.left() - labelOffset - 10, pixel(i, 0).y() - 9, 20, 18),
                         Qt::AlignCenter, QString::number(size - i));
    }
    // tránh vỡ ảnh khi thay scale
    const int pixels = qMax(1, qRound(step * .86 * devicePixelRatioF()));
    if (stonePixels_ != pixels) {
        stonePixels_ = pixels;
        blackScaled_ = black_.scaled(pixels, pixels, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        whiteScaled_ = white_.scaled(pixels, pixels, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            const int stone = board_.at(row, col);
            if (stone == EMPTY) continue;
            double radius = step * .43;
            if (placements_[row][col])
                radius *= placements_[row][col]->currentValue().toDouble();
            const QPixmap& piece = stone == BLACK ? blackScaled_ : whiteScaled_;
            if (!piece.isNull()) {
                painter.drawPixmap(pieceRect(row, col, radius), piece, piece.rect());
                continue;
            }
            painter.setPen(QColor("#49443b"));
            painter.setBrush(stone == 1 ? QColor("#20282d") : QColor("#fff9e9"));
            painter.drawEllipse(pixel(row, col), radius, radius);
        }
    }
    if (lastRow_ >= 0 && lastCol_ >= 0) {
        if (!lastMove_.isNull()) {
            painter.drawPixmap(pieceRect(lastRow_, lastCol_, step * .20), lastMove_, lastMove_.rect());
            return;
        }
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
    // Chỉ bỏ hiệu ứng nếu quân đã mất,...
    for (int r = 0; r < board_.size; ++r) {
        for (int c = 0; c < board_.size; ++c) {
            if (!placements_[r][c]) continue;
            if (board.size != board_.size || board.at(r, c) != board_.at(r, c))
                delete placements_[r][c].data();
        }
    }
    board_ = board;
    lastRow_ = lastRow;
    lastCol_ = lastCol;
    update();
}

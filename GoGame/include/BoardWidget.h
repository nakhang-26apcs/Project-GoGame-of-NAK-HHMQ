#ifndef GO_BOARD_WIDGET_H
#define GO_BOARD_WIDGET_H

#include <QWidget>
#include <QPixmap>
#include "Board.h"
#include <functional>
#include <QPointer>
#include <QVariantAnimation>
class BoardWidget : public QWidget {
public:
    explicit BoardWidget(QWidget* parent = nullptr);
    void setTheme(int boardTheme, int stoneTheme);
    void setPosition(const Board& board, int lastRow = -1, int lastCol = -1);
    void animateMove();

    std::function<void(int row, int col)> onIntersection;

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
private:
    QRectF grid() const;
    Board board_;
    QPointer<QVariantAnimation> placements_[19][19];
    QPixmap wood_, black_, white_, lastMove_;
    QPixmap blackScaled_, whiteScaled_;
    int stonePixels_ = 0;
    int theme_ = 0;
    int lastRow_ = -1, lastCol_ = -1;

};

#endif

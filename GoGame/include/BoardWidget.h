#ifndef GO_BOARD_WIDGET_H
#define GO_BOARD_WIDGET_H

#include <QWidget>
#include <QPixmap>
#include "Board.h"
#include <functional>

class BoardWidget : public QWidget {
public:
    explicit BoardWidget(QWidget* parent = nullptr);
    void setTheme(int boardTheme, int stoneTheme);
    void setPosition(const Board& board, int lastRow = -1, int lastCol = -1);
    std::function<void(int row, int col)> onIntersection;

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
private:
    QRectF grid() const;
    Board board_;
    QPixmap wood_, black_, white_, lastMove_;
    int theme_ = 0;
    int lastRow_ = -1, lastCol_ = -1;

};

#endif

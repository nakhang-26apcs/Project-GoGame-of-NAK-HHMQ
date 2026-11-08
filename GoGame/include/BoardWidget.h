#ifndef GO_BOARD_WIDGET_H
#define GO_BOARD_WIDGET_H

#include <QWidget>
#include "Board.h"
#include <functional>

class BoardWidget : public QWidget {
public:
    explicit BoardWidget(QWidget* parent = nullptr);
    void setPosition(const Board& board, int lastRow = -1, int lastCol = -1);
    std::function<void(int row, int col)> onIntersection;

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
private:
    QRectF grid() const;
    Board board_;
    int lastRow_ = -1, lastCol_ = -1;

};

#endif

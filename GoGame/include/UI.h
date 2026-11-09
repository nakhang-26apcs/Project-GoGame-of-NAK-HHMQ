#ifndef GO_UI_H
#define GO_UI_H

#include "BoardWidget.h"
#include <QLabel>
#include "Game.h"

class UI : public QWidget {
public:
    UI();

private:
    BoardWidget board_;
    QLabel status_{QStringLiteral("Chờ click vào bàn.")};

    void mark(int row, int col);
};

#endif

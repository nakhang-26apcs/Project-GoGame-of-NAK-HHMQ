#ifndef GO_UI_H
#define GO_UI_H

#include "BoardWidget.h"
#include "Game.h"
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QSpinbox>
#include <QListWidget>

class UI : public QWidget {
public:
    UI();
protected:
    void closeEvent(QCloseEvent* event) override;

private:
    Game game_;
    BoardWidget board_;
    QLabel status_, notice_;
    QComboBox* sizeChoice_;
    QSpinBox* handicap_;
    QPushButton *new_, *pass_, *resume_, *resign_;

    QListWidget *history_;
    QPushButton *undo_, *redo_, *live_, *finalize_;
    int review_ = -1;
    QPushButton *save_, *load_;
    bool dirty_ = false; //false: chưa có thay đổi cần lưu | true: ván đã thay đổi và chưa lưu lại.
    QString matchId_, matchName_;
    bool confirmDiscard();
    void saveMatch();
    void loadMatch();

    void newGame();
    void perform(Event event);
    void refresh();
    bool atLiveBoard() const;
};

#endif

#ifndef GO_UI_H
#define GO_UI_H

#include "BoardWidget.h"
#include "Game.h"
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QSpinBox>
#include <QListWidget>
#include "Storage.h"
#include <QFutureWatcher>
#include "AI.h"
#include "Audio.h"
#include <QCheckBox>

class UI : public QWidget {
public:
    UI();
    ~UI() override;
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

    //option and AI
    MatchOptions options_;
    QComboBox *mode_, *human_, *difficulty_;
    QPushButton* continueAI_;
    QFutureWatcher<AIResult> search_;
    std::shared_ptr<std::atomic_bool> cancel_;
    bool thinking_ = false, paused_ = false;
    bool isAITurn() const;
    void startAI();
    void finishAI();

    Audio audio_;
    QComboBox* theme_;
    QCheckBox *music_, *effects_;
    QLabel blackAvatar_, whiteAvatar_;
    void updateTheme();
    void updateVolume();
    void playMoveSound(Action action);

    void newGame();
    void perform(Event event);
    void refresh();
    bool atLiveBoard() const;
};

#endif

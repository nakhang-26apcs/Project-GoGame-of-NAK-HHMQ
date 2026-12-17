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
#include <QVBoxLayout>
#include <QStackedWidget>
#include <QSlider>
#include <QHBoxLayout>
#include <QDialog>
#include <QLineEdit>
#include <QSettings>
class Avatar;

class UI : public QWidget {
public:
    UI();
    ~UI() override;
protected:
    void closeEvent(QCloseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    // Tạo widget và nối sự kiện tách riêng để dễ tìm phần cần sửa.
    void createSetup();
    void showRules();
    void createActions(QVBoxLayout* layout);
    void createBoardArea(QVBoxLayout* layout);
    void connectEvents();

    Game game_;
    BoardWidget board_;
    QLabel status_, notice_;
    QComboBox* sizeChoice_;
    QSpinBox* handicap_;
    QPushButton *pass_, *resume_, *resign_;
    QDialog *setup_, *settings_;
    QLineEdit coord_;
    QSettings prefs_{QSettings::IniFormat, QSettings::UserScope, "GoGame"};

    QListWidget *history_;
    QPushButton *undo_, *redo_, *live_, *finalize_;
    int review_ = -1;
    bool dirty_ = false; //false: chưa có thay đổi cần lưu | true: ván đã thay đổi và chưa lưu lại.
    QString matchId_, matchName_;
    bool confirmDiscard();
    bool saveMatch();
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

    QComboBox *theme_, *stoneTheme_, *appearancePreset_;
    BoardWidget* preview_;
    QLabel summary_;
    
    QSlider *musicVolume_, *effectsVolume_;
    void createSettings();
    
    QCheckBox *music_, *effects_;
    Avatar *blackAvatar_, *whiteAvatar_;
    QCheckBox *placeSound_, *captureSound_, *scoreSound_;
    QLabel blackInfo_, whiteInfo_;

    void updateTheme();
    void updateVolume();
    void playMoveSound(Action action);

    void newGame();
    void resetGame();
    void perform(Event event);
    void refresh();
    bool atLiveBoard() const;
    // Cập nhật trạng thái, nút bấm và lịch sử theo ván hiện tại hoặc vị trí xme lại
    void refreshStatus(const State& state, bool live, bool aiTurn, const ScoreCheck& check);
    void refreshButtons(Phase phase, bool live, bool aiTurn, bool canFinalize);
    void refreshHistory();

    // Home menu
    void createHome();
    void showGame();
    void goHome();

    QStackedWidget* pages_;
    QPixmap background_;
};

#endif

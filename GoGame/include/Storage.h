#ifndef GO_TEAM_STORAGE_H
#define GO_TEAM_STORAGE_H

#include "Game.h"
#include <QString>

struct MatchOptions {
    int mode = 0, difficulty = 0, human = BLACK;
};

struct SavedMatch {
    Game game;
    MatchOptions options;
    QString name, id, savedAt;
    bool aiPaused = false;
};

bool SaveMatch(const QString& path, const Game& game, MatchOptions options,
               const QString& name, const QString& id, bool paused, QString& error);
bool LoadMatch(const QString& path, SavedMatch& match, QString& error);

#endif

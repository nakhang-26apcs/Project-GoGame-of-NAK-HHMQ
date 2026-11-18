#ifndef STORAGE_H
#define STORAGE_H

#include "Game.h"
#include <QString>

struct MatchOptions {
    int mode = 0;       // 0: PvP, 1: PvAI
    int difficulty = 0; // 0: dễ, 1: vừa, 2: khó
    int human = BLACK;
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

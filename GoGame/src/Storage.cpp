#include "Storage.h"
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <stdexcept>

namespace {
int integer(const QJsonObject& object, const char* key, int min, int max) {
    const auto value = object[key];
    const int number = value.toInt(min - 1);
    if (!value.isDouble() || number < min || number > max)
        throw std::invalid_argument(key);
    return number;
}

void validateMetadata(const QString& name, const QString& id, MatchOptions options) {
    static const QRegularExpression idPattern("^[A-Za-z0-9_-]{1,80}$");
    if (name.trimmed().isEmpty() || name.size() > 100 || !idPattern.match(id).hasMatch())
        throw std::invalid_argument("Invalid match name or ID");
    if (options.mode < 0 || options.mode > 1 || options.difficulty < 0 ||
        options.difficulty > 2 || (options.human != BLACK && options.human != WHITE))
        throw std::invalid_argument("Invalid match options");
}
}

bool SaveMatch(const QString& path, const Game& game, MatchOptions options,
               const QString& name, const QString& id, bool paused, QString& error) {
    try {
        validateMetadata(name, id, options);
        if (game.end() > 4000) throw std::invalid_argument("Too many events");
        QJsonArray events;
        for (const Event& event : game.record()) {
            events.append(QJsonObject{{"action", int(event.action)}, {"row", event.row},
                {"col", event.col}, {"color", event.color}, {"captured", event.captured}});
        }
        const QJsonObject object{
            {"formatVersion", 1}, {"ruleProfileId", "TEAM-GO-v1"},
            {"name", name.trimmed()}, {"gameId", id},
            {"savedAtUtc", QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
            {"size", game.board().size}, {"handicap", game.handicap()},
            {"mode", options.mode}, {"difficulty", options.difficulty}, {"human", options.human},
            {"aiPaused", paused}, {"phase", int(game.phase())}, {"cursor", game.cursor()},
            {"events", events}
        };
        QSaveFile file(path);
        const QByteArray bytes = QJsonDocument(object).toJson();
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
            error = file.errorString();
            return false;
        }
        error.clear();
        return true;
    } catch (const std::exception& e) {
        error = QString::fromUtf8(e.what());
        return false;
    }
}

bool LoadMatch(const QString& path, SavedMatch& match, QString& error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > 4 * 1024 * 1024) {
        error = QStringLiteral("Cannot open the save file or the file is too large.");
        return false;
    }
    const auto doc = QJsonDocument::fromJson(file.readAll());
    const auto object = doc.object();
    if (object["ruleProfileId"] == "CN-APP-v2") {
        error = QStringLiteral("CN-APP-v2: open this file in the previous Arena build.");
        return false;
    }
    try {
        if (!doc.isObject() || object["ruleProfileId"] != "TEAM-GO-v1" ||
            integer(object, "formatVersion", 1, 1) != 1)
            throw std::invalid_argument("Unsupported save format");
        SavedMatch next;
        next.name = object["name"].toString();
        next.id = object["gameId"].toString();
        next.savedAt = object["savedAtUtc"].toString();
        next.options = {integer(object, "mode", 0, 1), integer(object, "difficulty", 0, 2),
                        integer(object, "human", BLACK, WHITE)};
        validateMetadata(next.name, next.id, next.options);
        if (!QDateTime::fromString(next.savedAt, Qt::ISODateWithMs).isValid() ||
            !object["events"].isArray() || !object["aiPaused"].isBool())
            throw std::invalid_argument("Invalid save metadata");
        next.aiPaused = object["aiPaused"].toBool();
        const int size = integer(object, "size", 9, 19);
        next.game.newGame(size, integer(object, "handicap", 0, 9));
        const QJsonArray events = object["events"].toArray();
        if (events.size() > 4000) throw std::invalid_argument("Too many events");
        std::vector<Event> record;
        for (const QJsonValue& value : events) {
            if (!value.isObject()) throw std::invalid_argument("Invalid event");
            const auto event = value.toObject();
            record.push_back({Action(integer(event, "action", 0, 4)),
                integer(event, "row", -1, size - 1), integer(event, "col", -1, size - 1),
                integer(event, "color", EMPTY, WHITE), integer(event, "captured", 0, size * size)});
        }
        if (!next.game.restoreRecord(record, integer(object, "cursor", 0, int(events.size()))) ||
            int(next.game.phase()) != integer(object, "phase", 0, 2))
            throw std::invalid_argument("Inconsistent event history");
        match = std::move(next);
        error.clear();
        return true;
    } catch (const std::exception& e) {
        error = QString::fromUtf8(e.what());
        return false;
    }
}

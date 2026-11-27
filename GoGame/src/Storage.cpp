#include "Storage.h"
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <cmath>
#include <utility>

using namespace std;

namespace {
const int MAX_EVENT = 4000;
const int MAX_FILE_SIZE = 4 * 1024 * 1024;

// Đọc một số nguyên trong [l, r]. Sai kiểu hoặc ngoài giới hạn thì trả false.
bool getInt(const QJsonObject& obj, const char* key, int l, int r, int& res) {
    QJsonValue value = obj[key];
    if (!value.isDouble()) return false;
    double x = value.toDouble();
    if (x < l || x > r || x != floor(x)) return false;
    res = (int)x;
    return true;
}

bool validInfo(const QString& name, const QString& id, MatchOptions options) {
    if (name.trimmed().isEmpty() || name.size() > 100) return false;
    if (id.isEmpty() || id.size() > 80) return false;
    for (QChar ch: id) {
        if (ch >= 'a' && ch <= 'z') continue;
        if (ch >= 'A' && ch <= 'Z') continue;
        if (ch >= '0' && ch <= '9') continue;
        if (ch == '_' || ch == '-') continue;
        return false;
    }
    if (options.mode < 0 || options.mode > 1) return false;
    if (options.difficulty < 0 || options.difficulty > 2) return false;
    if (options.human != BLACK && options.human != WHITE) return false;
    return true;
}
}

bool SaveMatch(const QString& path, const Game& game, MatchOptions options,
               const QString& name, const QString& id, bool paused, QString& error) {
    error.clear();
    if (!validInfo(name, id, options)) {
        error = QStringLiteral("Tên ván, ID hoặc tùy chọn ván không hợp lệ.");
        return false;
    }
    if (game.end() > MAX_EVENT) {
        error = QStringLiteral("Lịch sử ván vượt quá 4000 sự kiện.");
        return false;
    }

    // Ghi toàn bộ lịch sử, kể cả nhánh Redo sau vị trí hiện tại.
    QJsonArray events;
    for (const Event& event: game.record()) {
        QJsonObject obj;
        obj["action"] = (int)event.action;
        obj["row"] = event.row;
        obj["col"] = event.col;
        obj["color"] = event.color;
        obj["captured"] = event.captured;
        events.append(obj);
    }

    QJsonObject obj;
    obj["formatVersion"] = 1;
    obj["ruleProfileId"] = "TEAM-GO-v1";
    obj["name"] = name.trimmed();
    obj["gameId"] = id;
    obj["savedAtUtc"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    obj["size"] = game.board().size;
    obj["handicap"] = game.handicap();
    obj["mode"] = options.mode;
    obj["difficulty"] = options.difficulty;
    obj["human"] = options.human;
    obj["aiPaused"] = paused;
    obj["phase"] = (int)game.phase();
    obj["cursor"] = game.cursor();
    obj["events"] = events;

    QJsonDocument doc(obj);
    QByteArray data = doc.toJson();
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        error = file.errorString();
        return false;
    }
    if (file.write(data) != data.size()) {
        error = file.errorString();
        return false;
    }
    // Chỉ thay file cũ khi đã ghi xong toàn bộ dữ liệu.
    if (!file.commit()) {
        error = file.errorString();
        return false;
    }
    return true;
}

bool LoadMatch(const QString& path, SavedMatch& match, QString& error) {
    error.clear();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }
    if (file.size() > MAX_FILE_SIZE) {
        error = QStringLiteral("File lưu vượt quá 4 MB.");
        return false;
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        error = QStringLiteral("File không phải một ván cờ JSON hợp lệ.");
        return false;
    }
    QJsonObject obj = doc.object();
    if (obj["ruleProfileId"] == "CN-APP-v2") {
        error = QStringLiteral("File CN-APP-v2 cần mở bằng bản Arena cũ.");
        return false;
    }
    int version;
    if (obj["ruleProfileId"] != "TEAM-GO-v1" || !getInt(obj, "formatVersion", 1, 1, version)) {
        error = QStringLiteral("Phiên bản file lưu không được hỗ trợ.");
        return false;
    }

    // Đọc vào biến tạm. File sai thì không thay đổi ván đang mở.
    SavedMatch next;
    next.name = obj["name"].toString();
    next.id = obj["gameId"].toString();
    next.savedAt = obj["savedAtUtc"].toString();
    if (!getInt(obj, "mode", 0, 1, next.options.mode) ||
        !getInt(obj, "difficulty", 0, 2, next.options.difficulty) ||
        !getInt(obj, "human", BLACK, WHITE, next.options.human) ||
        !validInfo(next.name, next.id, next.options)) {
        error = QStringLiteral("Tên ván, ID hoặc tùy chọn ván không hợp lệ.");
        return false;
    }
    if (!QDateTime::fromString(next.savedAt, Qt::ISODateWithMs).isValid() ||
        !obj["events"].isArray() || !obj["aiPaused"].isBool()) {
        error = QStringLiteral("Ngày lưu, lịch sử hoặc trạng thái AI không hợp lệ.");
        return false;
    }
    next.aiPaused = obj["aiPaused"].toBool();

    int n, handicap, cursor, phase;
    if (!getInt(obj, "size", 9, 19, n) || (n != 9 && n != 13 && n != 19)) {
        error = QStringLiteral("Cỡ bàn phải là 9, 13 hoặc 19.");
        return false;
    }
    int maxHandicap = n == 9 ? 5 : 9;
    if (!getInt(obj, "handicap", 0, maxHandicap, handicap)) {
        error = QStringLiteral("Mức chấp không hợp lệ với cỡ bàn.");
        return false;
    }

    QJsonArray events = obj["events"].toArray();
    if (events.size() > MAX_EVENT) {
        error = QStringLiteral("Lịch sử ván vượt quá 4000 sự kiện.");
        return false;
    }
    if (!getInt(obj, "cursor", 0, (int)events.size(), cursor) || !getInt(obj, "phase", 0, 2, phase)) {
        error = QStringLiteral("Vị trí xem lại hoặc giai đoạn ván không hợp lệ.");
        return false;
    }

    vector<Event> record;
    for (const QJsonValue& value: events) {
        if (!value.isObject()) {
            error = QStringLiteral("Sự kiện trong lịch sử không hợp lệ.");
            return false;
        }
        QJsonObject item = value.toObject();
        Event event;
        int action;
        if (!getInt(item, "action", 0, 4, action) ||
            !getInt(item, "row", -1, n - 1, event.row) ||
            !getInt(item, "col", -1, n - 1, event.col) ||
            !getInt(item, "color", EMPTY, WHITE, event.color) ||
            !getInt(item, "captured", 0, n * n, event.captured)) {
            error = QStringLiteral("Dữ liệu nước đi trong lịch sử không hợp lệ.");
            return false;
        }
        event.action = (Action)action;
        record.push_back(event);
    }

    next.game.newGame(n, handicap);
    if (!next.game.restoreRecord(record, cursor)) {
        error = QStringLiteral("Không thể dựng lại ván từ lịch sử đã lưu.");
        return false;
    }
    if (next.game.end() != (int)record.size() || next.game.cursor() != cursor) {
        error = QStringLiteral("Game::restoreRecord() chưa khôi phục đúng lịch sử.");
        return false;
    }
    if ((int)next.game.phase() != phase) {
        error = QStringLiteral("Giai đoạn ván không khớp với lịch sử đã lưu.");
        return false;
    }
    match = std::move(next);
    return true;
}

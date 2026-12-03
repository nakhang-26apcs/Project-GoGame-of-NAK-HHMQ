#include "Assets.h"
#include <QFile>
#include <QCoreApplication>
#include <QResource>

bool loadAssets() {
    return QResource::registerResource(QCoreApplication::applicationDirPath() + "/GoGameAssets.rcc");
}


QString themeName(int theme) {
    if (theme == 1) return "naruto";
    if (theme == 2) return "batman";
    return "classic";
}

QString imagePath(int theme, const QString& name) {
    QString folder = ":/assets/" + themeName(theme) + "/hinh_anh/";
    QString file = name;
    if (name == "background") file = theme == 2 ? "hinh_nen_sanh_va_ban_co.jpg" : "hinh_nen_sanh_va_ban_co.png";
    if (name == "board") file = "mat_ban_co_khong_luoi.jpg";
    if (name == "black") file = "quan_den.svg";
    if (name == "white") file = "quan_trang.svg";
    if (name == "avatar_black") {
        if (theme == 1) file = "dai_dien_quan_den_sasuke.png";
        else if (theme == 2) file = "dai_dien_quan_den_batman.png";
        else file = "dai_dien_ben_den.svg";
    }
    if (name == "avatar_white") {
        if (theme == 1) file = "dai_dien_quan_trang_naruto.png";
        else if (theme == 2) file = "dai_dien_quan_trang_joker.png";
        else file = "dai_dien_ben_trang.svg";
    }
    QString path = folder + file;
    if (QFile::exists(path)) return path;
    // Bộ mới thiếu file có thể dùng lại Classic.
    if (theme != 0) return imagePath(0, name);
    return {};
}

QString soundPath(int theme, const QString& name) {
    QString path = ":/assets/" + themeName(theme) + "/am_thanh/" + name + ".wav";
    if (QFile::exists(path)) return path;
    if (theme != 0) return soundPath(0, name);
    return {};
}

QPixmap themeImage(int theme, const QString& name) {
    return QPixmap(imagePath(theme, name));
}

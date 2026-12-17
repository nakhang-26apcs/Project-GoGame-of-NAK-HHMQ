#include "Assets.h"
#include <QBitmap>
#include <QCoreApplication>
#include <QFile>
#include <QRegion>

QString themeName(int theme) {
    if (theme == 1) return "naruto";
    if (theme == 2) return "batman";
    return "classic";
}

QString imagePath(int theme, const QString& name) {
    QString folder = QCoreApplication::applicationDirPath() + "/assets/" + themeName(theme) + "/hinh_anh/";
    QString file = name;
    if (name == "background") file = "hinh_nen_sanh_va_ban_co.jpg";
    if (name == "board") file = "mat_ban_co_khong_luoi.jpg";
    if (name == "black") file = "quan_den.svg";
    if (name == "white") file = "quan_trang.svg";
    if (name == "avatar_black" || name == "avatar_white") file += ".png";
    return folder + file;
}

QString soundPath(int theme, const QString& name) {
    QString path = QCoreApplication::applicationDirPath() + "/assets/" + themeName(theme) + "/am_thanh/" + name + ".wav";
    if (QFile::exists(path)) return path;
    if (theme != 0) return soundPath(0, name);
    return {};
}

QPixmap themeImage(int theme, const QString& name) {
    return QPixmap(imagePath(theme, name));
}

// Cắt phần viền trong suốt, giữ nguyên tỉ lệ ảnh.
QPixmap trimTransparent(const QPixmap& pixmap) {
    if (!pixmap.hasAlphaChannel()) return pixmap;
    QImage mask = pixmap.toImage().createAlphaMask(Qt::ThresholdDither);
    QRect bounds = QRegion(QBitmap::fromImage(mask)).boundingRect();
    return pixmap.copy(bounds);
}

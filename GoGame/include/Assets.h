#ifndef ASSETS_H
#define ASSETS_H
#include <QString>
#include <QPixmap>

QString themeName(int theme);
QString imagePath(int theme, const QString& name);
QString soundPath(int theme, const QString& name);
QPixmap themeImage(int theme, const QString& name);
QPixmap trimTransparent(const QPixmap& pixmap);
#endif

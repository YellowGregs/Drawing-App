#ifndef ICONLIBRARY_H
#define ICONLIBRARY_H

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QString>

class IconLibrary
{
public:
    static QIcon icon(const QString &name);
    static QIcon icon(const QString &name, const QColor &color);
    static QIcon toolIcon(const QString &name);
    static QPixmap pixmap(const QString &name, const QColor &color, int size, qreal dpr = 2.0);
    static void clearCache();

private:
    static QString svgSource(const QString &name);
};

#endif

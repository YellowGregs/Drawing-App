#include "iconlibrary.h"
#include "thememanager.h"

#include <QFile>
#include <QHash>
#include <QPainter>
#include <QRectF>
#include <QSvgRenderer>

namespace {

QHash<QString, QString> &sourceCache()
{
    static QHash<QString, QString> cache;
    return cache;
}

QHash<QString, QPixmap> &pixmapCache()
{
    static QHash<QString, QPixmap> cache;
    return cache;
}

}

QString IconLibrary::svgSource(const QString &name)
{
    QHash<QString, QString> &cache = sourceCache();
    const auto cached = cache.constFind(name);
    if (cached != cache.constEnd()) {
        return cached.value();
    }

    QFile file(QStringLiteral(":/icons/%1.svg").arg(name));
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }

    const QString source = QString::fromUtf8(file.readAll());
    cache.insert(name, source);
    return source;
}

QPixmap IconLibrary::pixmap(const QString &name, const QColor &color, int size, qreal dpr)
{
    const int pixels = qMax(1, qRound(size * dpr));
    const QString key = QStringLiteral("%1|%2|%3|%4").arg(name, color.name(), QString::number(pixels), QString::number(color.alpha()));

    QHash<QString, QPixmap> &cache = pixmapCache();
    const auto cached = cache.constFind(key);
    if (cached != cache.constEnd()) {
        return cached.value();
    }

    QString source = svgSource(name);
    if (source.isEmpty()) {
        return QPixmap();
    }

    source.replace(QStringLiteral("currentColor"), color.name());

    QSvgRenderer renderer(source.toUtf8());
    QPixmap result(pixels, pixels);
    result.fill(Qt::transparent);

    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing, true);
    renderer.render(&painter, QRectF(0, 0, pixels, pixels));
    painter.end();

    result.setDevicePixelRatio(dpr);
    cache.insert(key, result);
    return result;
}

QIcon IconLibrary::icon(const QString &name, const QColor &color)
{
    QIcon result;
    for (int size : {18, 24, 32}) {
        result.addPixmap(pixmap(name, color, size), QIcon::Normal, QIcon::Off);
        result.addPixmap(pixmap(name, color, size), QIcon::Normal, QIcon::On);
        result.addPixmap(pixmap(name, color, size), QIcon::Active, QIcon::Off);
        result.addPixmap(pixmap(name, color, size), QIcon::Selected, QIcon::Off);
    }
    return result;
}

QIcon IconLibrary::icon(const QString &name)
{
    const ThemeManager *theme = ThemeManager::instance();
    const QColor normal = theme->textColor();
    const QColor active = theme->accentColor();
    const QColor onColor(Qt::white);
    QColor disabled = theme->textSecondaryColor();
    disabled.setAlpha(110);

    QIcon result;
    for (int size : {18, 24, 32}) {
        result.addPixmap(pixmap(name, normal, size), QIcon::Normal, QIcon::Off);
        result.addPixmap(pixmap(name, active, size), QIcon::Active, QIcon::Off);
        result.addPixmap(pixmap(name, onColor, size), QIcon::Normal, QIcon::On);
        result.addPixmap(pixmap(name, onColor, size), QIcon::Selected, QIcon::Off);
        result.addPixmap(pixmap(name, disabled, size), QIcon::Disabled, QIcon::Off);
    }
    return result;
}

QIcon IconLibrary::toolIcon(const QString &name)
{
    const ThemeManager *theme = ThemeManager::instance();
    const QColor normal = theme->textColor();
    const QColor onColor(Qt::white);

    QIcon result;
    for (int size : {18, 24, 32}) {
        result.addPixmap(pixmap(name, normal, size), QIcon::Normal, QIcon::Off);
        result.addPixmap(pixmap(name, onColor, size), QIcon::Normal, QIcon::On);
        result.addPixmap(pixmap(name, onColor, size), QIcon::Active, QIcon::On);
        result.addPixmap(pixmap(name, onColor, size), QIcon::Selected, QIcon::On);
    }
    return result;
}

void IconLibrary::clearCache()
{
    sourceCache().clear();
    pixmapCache().clear();
}

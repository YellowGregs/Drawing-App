#include "brandmark.h"

#include "../thememanager.h"

#include <QPainter>
#include <QPainterPath>

BrandMark::BrandMark(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(26, 26);
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setToolTip(tr("Drawing App 1.1"));
}

void BrandMark::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF box(0.5, 0.5, width() - 1.0, height() - 1.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(ThemeManager::instance()->accentColor());
    painter.drawRoundedRect(box, box.height() * 0.28, box.height() * 0.28);

    const QColor paper = ThemeManager::instance()->paperColor();
    const QColor accent = ThemeManager::instance()->accentColor();
    const qreal scale = width() / 22.0;
    const auto point = [scale](qreal x, qreal y) {
        return QPointF(x * scale, y * scale);
    };

    QPen handle(paper, 3.2 * scale, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(handle);
    painter.drawLine(point(12.9, 9.5), point(18.2, 4.2));

    QPainterPath bristles;
    bristles.moveTo(point(9.2, 10.6));
    bristles.lineTo(point(13.4, 14.8));
    bristles.lineTo(point(3.8, 20.3));
    bristles.closeSubpath();

    painter.setPen(Qt::NoPen);
    painter.setBrush(paper);
    painter.drawPath(bristles);

    QPen ferrule(accent, 1.25 * scale, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(ferrule);
    painter.drawLine(point(9.6, 10.2), point(13.6, 14.2));
}

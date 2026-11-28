#include "canvasitem.h"

#include <QLineF>
#include <QPainterPath>
#include <QPen>
#include <QtMath>

CanvasItem::CanvasItem(Type type)
    : m_type(type)
    , m_color(Qt::black)
    , m_opacity(1.0)
    , m_strokeWidth(2)
    , m_filled(false)
    , m_startPoint(0, 0)
    , m_endPoint(0, 0)
    , m_font("Segoe UI", 24)
    , m_alignment(Qt::AlignLeft)
{
}

QRectF CanvasItem::shapeRect() const
{
    return QRectF(m_startPoint, m_endPoint).normalized();
}

QRectF CanvasItem::textRect() const
{
    QFontMetricsF metrics(m_font);
    const qreal paddingX = 8.0;
    const qreal paddingY = 6.0;
    const qreal textWidth = qMax<qreal>(20.0, metrics.horizontalAdvance(m_text));
    const qreal textHeight = qMax<qreal>(metrics.height(), 20.0);
    qreal x = m_startPoint.x();
    if (m_alignment & Qt::AlignHCenter) {
        x -= textWidth / 2.0 + paddingX;
    } else if (m_alignment & Qt::AlignRight) {
        x -= textWidth + paddingX;
    }
    return QRectF(x, m_startPoint.y(),
                  textWidth + paddingX * 2.0,
                  textHeight + paddingY * 2.0);
}

QRectF CanvasItem::bounds() const
{
    switch (m_type) {
    case Text:
        return textRect();
    case Line:
        return QRectF(m_startPoint, m_endPoint).normalized().adjusted(-8.0, -8.0, 8.0, 8.0);
    case Rectangle:
    case Ellipse:
        return shapeRect().adjusted(-4.0, -4.0, 4.0, 4.0);
    }

    return QRectF();
}

QRectF CanvasItem::handleRect() const
{
    if (m_type == Line) {
        return QRectF(m_endPoint.x() - 6.0, m_endPoint.y() - 6.0, 12.0, 12.0);
    }

    const QRectF rect = (m_type == Text) ? textRect() : shapeRect();
    return QRectF(rect.right() - 6.0, rect.bottom() - 6.0, 12.0, 12.0);
}

bool CanvasItem::hitHandle(const QPointF &point, qreal size) const
{
    QRectF rect = handleRect();
    const QPointF center = rect.center();
    rect = QRectF(center.x() - size / 2.0, center.y() - size / 2.0, size, size);
    return rect.contains(point);
}

bool CanvasItem::hitTest(const QPointF &point, qreal tolerance) const
{
    switch (m_type) {
    case Text:
        return textRect().contains(point);
    case Rectangle:
        return shapeRect().adjusted(-tolerance, -tolerance, tolerance, tolerance).contains(point);
    case Ellipse: {
        QRectF rect = shapeRect();
        if (rect.isEmpty()) {
            return false;
        }
        const QPointF center = rect.center();
        const qreal rx = qMax(1.0, rect.width() / 2.0);
        const qreal ry = qMax(1.0, rect.height() / 2.0);
        const qreal dx = (point.x() - center.x()) / rx;
        const qreal dy = (point.y() - center.y()) / ry;
        return (dx * dx + dy * dy) <= 1.15;
    }
    case Line: {
        const QLineF line(m_startPoint, m_endPoint);
        if (qFuzzyIsNull(line.length())) {
            return QRectF(m_startPoint.x() - tolerance, m_startPoint.y() - tolerance,
                          tolerance * 2.0, tolerance * 2.0).contains(point);
        }

        const QPointF start = line.p1();
        const QPointF end = line.p2();
        const QPointF delta = end - start;
        const qreal t = qBound(0.0,
                               QPointF::dotProduct(point - start, delta) / QPointF::dotProduct(delta, delta),
                               1.0);
        const QPointF projection = start + delta * t;
        return QLineF(point, projection).length() <= tolerance;
    }
    }

    return false;
}

void CanvasItem::moveBy(const QPointF &delta)
{
    m_startPoint += delta;
    m_endPoint += delta;
}

void CanvasItem::resizeTo(const QPointF &point)
{
    if (m_type == Text) {
        const qreal paddingX = 8.0;
        const qreal targetWidth = qMax<qreal>(20.0, point.x() - m_startPoint.x() - paddingX * 2.0);
        QFont nextFont = m_font;
        const QFontMetricsF currentMetrics(nextFont);
        const qreal currentWidth = qMax<qreal>(1.0, currentMetrics.horizontalAdvance(m_text));
        const qreal scale = targetWidth / currentWidth;
        const int currentPointSize = nextFont.pointSize() > 0 ? nextFont.pointSize() : 24;
        nextFont.setPointSize(qMax(6, qRound(currentPointSize * scale)));
        m_font = nextFont;
        m_endPoint = point;
        return;
    }

    m_endPoint = point;
}

void CanvasItem::paint(QPainter &painter, bool selected) const
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setOpacity(m_opacity);

    switch (m_type) {
    case Text: {
        painter.setPen(m_color);
        painter.setFont(m_font);
        const QRectF rect = textRect();
        const QRectF contentRect = rect.adjusted(8.0, 6.0, -8.0, -6.0);
        painter.drawText(contentRect, Qt::AlignLeft | Qt::AlignVCenter, m_text);
        break;
    }
    case Rectangle: {
        painter.setPen(QPen(m_color, m_strokeWidth));
        painter.setBrush(m_filled ? QBrush(m_color) : Qt::NoBrush);
        painter.drawRect(shapeRect());
        break;
    }
    case Ellipse: {
        painter.setPen(QPen(m_color, m_strokeWidth));
        painter.setBrush(m_filled ? QBrush(m_color) : Qt::NoBrush);
        painter.drawEllipse(shapeRect());
        break;
    }
    case Line:
        painter.setPen(QPen(m_color, m_strokeWidth, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(m_startPoint, m_endPoint);
        break;
    }

    painter.restore();

    if (!selected) {
        return;
    }

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(QColor(20, 20, 20), 1, Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(bounds());
    painter.setPen(QPen(Qt::white, 1));
    painter.setBrush(QColor(0, 122, 204));
    painter.drawRect(handleRect());
    painter.restore();
}

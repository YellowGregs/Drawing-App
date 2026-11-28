#ifndef CANVASITEM_H
#define CANVASITEM_H

#include <QColor>
#include <Qt>
#include <QFont>
#include <QPainter>
#include <QPointF>
#include <QRectF>
#include <QString>

class CanvasItem
{
public:
    enum Type {
        Text,
        Rectangle,
        Ellipse,
        Line
    };

    explicit CanvasItem(Type type = Rectangle);

    Type type() const { return m_type; }

    void setColor(const QColor &color) { m_color = color; }
    QColor color() const { return m_color; }

    void setOpacity(qreal opacity) { m_opacity = qBound(0.0, opacity, 1.0); }
    qreal opacity() const { return m_opacity; }

    void setStrokeWidth(int width) { m_strokeWidth = qMax(1, width); }
    int strokeWidth() const { return m_strokeWidth; }

    void setFilled(bool filled) { m_filled = filled; }
    bool isFilled() const { return m_filled; }

    void setStartPoint(const QPointF &point) { m_startPoint = point; }
    QPointF startPoint() const { return m_startPoint; }

    void setEndPoint(const QPointF &point) { m_endPoint = point; }
    QPointF endPoint() const { return m_endPoint; }

    void setText(const QString &text) { m_text = text; }
    QString text() const { return m_text; }

    void setFont(const QFont &font) { m_font = font; }
    QFont font() const { return m_font; }

    void setAlignment(Qt::Alignment alignment) { m_alignment = alignment; }
    Qt::Alignment alignment() const { return m_alignment; }

    QRectF bounds() const;
    QRectF handleRect() const;
    bool hitTest(const QPointF &point, qreal tolerance = 8.0) const;
    bool hitHandle(const QPointF &point, qreal size = 10.0) const;

    void moveBy(const QPointF &delta);
    void resizeTo(const QPointF &point);
    void paint(QPainter &painter, bool selected = false) const;

private:
    QRectF shapeRect() const;
    QRectF textRect() const;

    Type m_type;
    QColor m_color;
    qreal m_opacity;
    int m_strokeWidth;
    bool m_filled;
    QPointF m_startPoint;
    QPointF m_endPoint;
    QString m_text;
    QFont m_font;
    Qt::Alignment m_alignment;
};

#endif // CANVASITEM_H

#include "rectangletool.h"
#include "../canvas.h"
#include <QPainter>

RectangleTool::RectangleTool(Canvas *canvas, QObject *parent)
    : Tool(canvas, parent)
    , m_filled(false)
{
    m_size = 2;
}

void RectangleTool::mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (event->button() == Qt::LeftButton) {
        m_isDrawing = true;
        m_startPoint = pos;
        m_endPoint = pos;
    }
}

void RectangleTool::mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (m_isDrawing) {
        m_endPoint = pos;
    }
}

void RectangleTool::mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (event->button() == Qt::LeftButton && m_isDrawing) {
        m_isDrawing = false;
        m_endPoint = pos;
        m_canvas->addShapeItem(QStringLiteral("rectangle"), m_startPoint, m_endPoint,
                               m_canvas->getPrimaryColor(), m_opacity, m_size, m_filled);
    }
}

void RectangleTool::drawOverlay(QPainter &painter)
{
    if (m_isDrawing) {
        painter.save();
        painter.setPen(QPen(Qt::black, 1, Qt::DashLine));
        QRect rect(m_startPoint, m_endPoint);
        painter.drawRect(rect.normalized());
        painter.restore();
    }
}

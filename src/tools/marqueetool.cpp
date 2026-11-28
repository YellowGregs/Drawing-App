#include "marqueetool.h"
#include "../canvas.h"

#include <QPainter>
#include <QPen>

MarqueeTool::MarqueeTool(Canvas *canvas, QObject *parent)
    : Tool(canvas, parent)
    , m_dragging(false)
{
}

void MarqueeTool::mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    Q_UNUSED(pressure)

    if (event->button() != Qt::LeftButton) {
        return;
    }

    m_dragging = true;
    m_startPoint = pos;
    m_currentPoint = pos;
    m_canvas->clearMarqueeSelection();
    m_canvas->update();
}

void MarqueeTool::mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    Q_UNUSED(event)
    Q_UNUSED(pressure)

    if (!m_dragging) {
        return;
    }

    m_currentPoint = pos;
    m_canvas->update();
}

void MarqueeTool::mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    Q_UNUSED(pressure)

    if (event->button() != Qt::LeftButton || !m_dragging) {
        return;
    }

    m_dragging = false;
    m_currentPoint = pos;

    const QRect rect = QRect(m_startPoint, m_currentPoint).normalized();
    if (rect.width() >= 3 && rect.height() >= 3) {
        m_canvas->setMarqueeSelection(rect);
    } else {
        m_canvas->clearMarqueeSelection();
    }
}

void MarqueeTool::drawOverlay(QPainter &painter)
{
    if (!m_dragging) {
        return;
    }

    const QRect rect = QRect(m_startPoint, m_currentPoint).normalized();
    painter.save();
    painter.setBrush(QColor(255, 255, 255, 18));
    painter.setPen(QPen(QColor(255, 255, 255, 220), 1, Qt::DashLine));
    painter.drawRect(rect);
    painter.setPen(QPen(QColor(0, 0, 0, 200), 1, Qt::DashLine));
    painter.drawRect(rect.adjusted(1, 1, -1, -1));
    painter.restore();
}

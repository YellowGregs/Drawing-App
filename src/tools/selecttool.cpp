#include "selecttool.h"
#include "../canvas.h"
#include <QPainter>

SelectTool::SelectTool(Canvas *canvas, QObject *parent)
    : Tool(canvas, parent)
    , m_selectMode(Rectangular)
{
}

void SelectTool::mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (event->button() != Qt::LeftButton) {
        return;
    }

    m_isDrawing = false;
    m_startPoint = pos;
    m_endPoint = pos;

    if (!m_canvas->selectItemAt(pos)) {
        m_canvas->clearSelection();
        return;
    }

    m_canvas->startItemInteraction(pos);
}

void SelectTool::mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    Q_UNUSED(event)
    m_endPoint = pos;
    m_canvas->updateItemInteraction(pos);
}

void SelectTool::mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (event->button() == Qt::LeftButton) {
        m_endPoint = pos;
        m_canvas->finishItemInteraction();
    }
}

void SelectTool::drawOverlay(QPainter &painter)
{
    Q_UNUSED(painter)
}

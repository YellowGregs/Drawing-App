#include "eyedroppertool.h"

#include "../canvas.h"

EyedropperTool::EyedropperTool(Canvas *canvas, QObject *parent)
    : Tool(canvas, parent)
{
    m_size = 1;
}

void EyedropperTool::mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    Q_UNUSED(pressure)

    if (event->button() != Qt::LeftButton) {
        return;
    }

    m_isDrawing = true;
    m_canvas->pickColor(pos);
}

void EyedropperTool::mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    Q_UNUSED(pressure)

    if (m_isDrawing && (event->buttons() & Qt::LeftButton)) {
        m_canvas->pickColor(pos);
    }
}

void EyedropperTool::mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    Q_UNUSED(pos)
    Q_UNUSED(pressure)

    if (event->button() == Qt::LeftButton) {
        m_isDrawing = false;
    }
}

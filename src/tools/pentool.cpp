#include "pentool.h"
#include "../canvas.h"
#include "../layermanager.h"
#include "../commandhistory.h"
#include "../commands/drawcommand.h"
#include "../layer.h"

#include <QPainter>

PenTool::PenTool(Canvas *canvas, QObject *parent)
    : Tool(canvas, parent)
{
    m_size = 2;
}

void PenTool::mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    Q_UNUSED(pressure)

    if (event->button() != Qt::LeftButton) {
        return;
    }

    Layer *layer = m_canvas->getLayerManager()->getCurrentLayer();
    if (!layer || layer->isLocked()) {
        return;
    }

    m_beforeImage = layer->getImage()->copy();
    m_isDrawing = true;
    m_lastPoint = pos;
    drawLine(pos, pos);
}

void PenTool::mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (m_isDrawing && (event->buttons() & Qt::LeftButton)) {
        drawLine(m_lastPoint, pos);
        m_lastPoint = pos;
    }
}

void PenTool::mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    Q_UNUSED(pos)
    Q_UNUSED(pressure)

    if (event->button() != Qt::LeftButton || !m_isDrawing) {
        return;
    }

    m_isDrawing = false;

    Layer *layer = m_canvas->getLayerManager()->getCurrentLayer();
    if (layer && m_canvas->getCommandHistory() && !m_beforeImage.isNull()) {
        m_canvas->getCommandHistory()->push(new DrawCommand(layer, m_beforeImage, layer->getImage()->copy()));
    }
    m_beforeImage = QImage();
}

void PenTool::drawLine(const QPoint &from, const QPoint &to)
{
    Layer *currentLayer = m_canvas->getLayerManager()->getCurrentLayer();
    if (!currentLayer || currentLayer->isLocked()) {
        return;
    }
    
    QPainter painter(currentLayer->getImage());
    painter.setRenderHint(QPainter::Antialiasing, true);
    m_canvas->clipPainterToMarquee(painter);
    painter.setPen(QPen(m_canvas->getPrimaryColor(), m_size, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setOpacity(m_opacity);

    const QVector<QPoint> starts = m_canvas->symmetryPoints(from);
    const QVector<QPoint> ends = m_canvas->symmetryPoints(to);
    for (int i = 0; i < starts.size() && i < ends.size(); ++i) {
        painter.drawLine(starts.at(i), ends.at(i));
    }
    
    if (m_canvas) {
        m_canvas->update();
    }
}

#include "penciltool.h"
#include "../canvas.h"
#include "../layermanager.h"
#include "../commandhistory.h"
#include "../commands/drawcommand.h"
#include "../layer.h"

#include <QPainter>

PencilTool::PencilTool(Canvas *canvas, QObject *parent)
    : Tool(canvas, parent)
{
    m_size = 1;
}

void PencilTool::mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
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
    drawPixel(pos);
}

void PencilTool::mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (m_isDrawing && (event->buttons() & Qt::LeftButton)) {
        drawLine(m_lastPoint, pos);
        m_lastPoint = pos;
    }
}

void PencilTool::mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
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

void PencilTool::drawPixel(const QPoint &pos)
{
    Layer *currentLayer = m_canvas->getLayerManager()->getCurrentLayer();
    if (!currentLayer || currentLayer->isLocked()) {
        return;
    }
    
    QImage *image = currentLayer->getImage();
    for (const QPoint &point : m_canvas->symmetryPoints(pos)) {
        if (point.x() >= 0 && point.x() < image->width() && point.y() >= 0 && point.y() < image->height()
            && m_canvas->isPointSelected(point)) {
            image->setPixelColor(point, m_canvas->getPrimaryColor());
        }
    }
}

void PencilTool::drawLine(const QPoint &from, const QPoint &to)
{
    Layer *currentLayer = m_canvas->getLayerManager()->getCurrentLayer();
    if (!currentLayer || currentLayer->isLocked()) {
        return;
    }
    
    QPainter painter(currentLayer->getImage());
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

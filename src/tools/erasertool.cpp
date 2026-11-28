#include "erasertool.h"
#include "../canvas.h"
#include "../layermanager.h"
#include "../commandhistory.h"
#include "../commands/drawcommand.h"
#include "../layer.h"

#include <QPainter>
#include <QtMath>

EraserTool::EraserTool(Canvas *canvas, QObject *parent)
    : Tool(canvas, parent)
{
    m_size = 20;
}

void EraserTool::mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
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
    erase(pos, pressure);
}

void EraserTool::mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (m_isDrawing && (event->buttons() & Qt::LeftButton)) {
        eraseStroke(m_lastPoint, pos, pressure);
        m_lastPoint = pos;
    }
}

void EraserTool::mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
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

void EraserTool::erase(const QPoint &pos, qreal pressure)
{
    Layer *currentLayer = m_canvas->getLayerManager()->getCurrentLayer();
    if (!currentLayer || currentLayer->isLocked()) {
        return;
    }
    
    int eraserSize = m_size * pressure;
    if (eraserSize < 1) eraserSize = 1;
    
    QPainter painter(currentLayer->getImage());
    m_canvas->clipPainterToMarquee(painter);
    painter.setCompositionMode(QPainter::CompositionMode_Clear);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::black);
    painter.setRenderHint(QPainter::Antialiasing, true);
    for (const QPoint &point : m_canvas->symmetryPoints(pos)) {
        painter.drawEllipse(point, eraserSize / 2, eraserSize / 2);
    }
}

void EraserTool::eraseStroke(const QPoint &from, const QPoint &to, qreal pressure)
{
    const qreal distance = qSqrt(qPow(to.x() - from.x(), 2) + qPow(to.y() - from.y(), 2));
    const qreal diameter = qMax(1.0, m_size * pressure);
    const qreal spacing = qMax(0.5, m_spacing * diameter);
    const int steps = qMax(1, static_cast<int>(qCeil(distance / spacing)));
    
    for (int i = 0; i <= steps; ++i) {
        qreal t = (qreal)i / steps;
        QPoint pos(
            from.x() + t * (to.x() - from.x()),
            from.y() + t * (to.y() - from.y())
        );
        erase(pos, pressure);
    }
    
    if (m_canvas) {
        m_canvas->update();
    }
}

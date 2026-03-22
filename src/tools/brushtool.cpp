#include "brushtool.h"
#include "../canvas.h"
#include "../layermanager.h"
#include "../layer.h"
#include "../commandhistory.h"
#include "../commands/drawcommand.h"
#include <QPainter>
#include <QtMath>

BrushTool::BrushTool(Canvas *canvas, QObject *parent)
    : Tool(canvas, parent)
    , m_strokeStyle(SoftRound)
{
    m_size = 20;
    m_hardness = 0.5;
    m_opacity = 1.0;
    m_brushDab = createBrushDab(m_size, m_hardness);
}

void BrushTool::setStrokeStyle(StrokeStyle style)
{
    if (m_strokeStyle == style) {
        return;
    }

    m_strokeStyle = style;
    m_brushDab = createBrushDab(m_size, m_hardness);
    emit propertyChanged();
}

BrushTool::~BrushTool()
{
}

void BrushTool::mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (event->button() == Qt::LeftButton) {
        m_isDrawing = true;
        m_lastPoint = pos;
        
        // Store the before image for undo
        Layer *currentLayer = m_canvas->getLayerManager()->getCurrentLayer();
        if (currentLayer && !currentLayer->isLocked()) {
            m_beforeImage = currentLayer->getImage()->copy();
        }
        
        m_strokeBuffer = QImage(m_canvas->getDocumentSize(), QImage::Format_ARGB32);
        m_strokeBuffer.fill(Qt::transparent);
        
        drawDab(pos, pressure);
    }
}

void BrushTool::mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (m_isDrawing && (event->buttons() & Qt::LeftButton)) {
        drawStroke(m_lastPoint, pos, pressure);
        m_lastPoint = pos;
        if (m_canvas) {
            m_canvas->update();
        }
    }
}

void BrushTool::mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (event->button() == Qt::LeftButton && m_isDrawing) {
        m_isDrawing = false;
        
        Layer *currentLayer = m_canvas->getLayerManager()->getCurrentLayer();
        if (currentLayer && !currentLayer->isLocked()) {
            QPainter painter(currentLayer->getImage());
            painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
            painter.drawImage(0, 0, m_strokeBuffer);
            painter.end();
            
            if (m_canvas->getCommandHistory()) {
                QImage afterImage = currentLayer->getImage()->copy();
                m_canvas->getCommandHistory()->push(
                    new DrawCommand(currentLayer, m_beforeImage, afterImage)
                );
            }
        }
        
        m_strokeBuffer = QImage();
        
        if (m_canvas) {
            m_canvas->update();
        }
    }
}

void BrushTool::drawOverlay(QPainter &painter)
{
    if (m_isDrawing && !m_strokeBuffer.isNull()) {
        painter.save();
        painter.drawImage(0, 0, m_strokeBuffer);
        painter.restore();
    }
}

void BrushTool::drawDab(const QPoint &pos, qreal pressure)
{
    if (!m_canvas) return;
    
    int dabSize = qMax(1, (int)(m_size * pressure));
    
    QImage dab = createBrushDab(dabSize, m_hardness);
    
    QPainter painter(&m_strokeBuffer);
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter.setOpacity(m_strokeStyle == Marker ? m_opacity * 0.75 : m_opacity);
    
    QColor color = m_canvas->getPrimaryColor();
    
    QImage coloredDab = dab;
    for (int y = 0; y < coloredDab.height(); ++y) {
        QRgb *line = reinterpret_cast<QRgb*>(coloredDab.scanLine(y));
        for (int x = 0; x < coloredDab.width(); ++x) {
            int alpha = qAlpha(line[x]);
            line[x] = qRgba(color.red(), color.green(), color.blue(), alpha);
        }
    }
    
    painter.drawImage(pos.x() - dabSize / 2, pos.y() - dabSize / 2, coloredDab);
    painter.end();
}

void BrushTool::drawStroke(const QPoint &from, const QPoint &to, qreal pressure)
{
    qreal distance = qSqrt(qPow(to.x() - from.x(), 2) + qPow(to.y() - from.y(), 2));
    const qreal effectiveSpacing = qMax(0.05, m_spacing);
    int steps = qMax(1, (int)(distance * (1.0 / effectiveSpacing)));
    
    for (int i = 0; i <= steps; ++i) {
        qreal t = (qreal)i / steps;
        QPoint pos(
            from.x() + t * (to.x() - from.x()),
            from.y() + t * (to.y() - from.y())
        );
        drawDab(pos, pressure);
    }
}

QImage BrushTool::createBrushDab(int size, qreal hardness) const
{
    QImage dab(size, size, QImage::Format_ARGB32);
    dab.fill(Qt::transparent);
    
    int center = size / 2;
    qreal radius = size / 2.0;
    
    for (int y = 0; y < size; ++y) {
        QRgb *line = reinterpret_cast<QRgb*>(dab.scanLine(y));
        for (int x = 0; x < size; ++x) {
            qreal dx = x - center;
            qreal dy = y - center;
            qreal distance = qSqrt(dx * dx + dy * dy);
            
            int alpha = 0;
            if (m_strokeStyle == Square) {
                const qreal maxDistance = qMax(qAbs(dx), qAbs(dy));
                if (maxDistance < radius) {
                    const qreal normalized = maxDistance / radius;
                    alpha = normalized < hardness
                        ? 255
                        : qBound(0, (int)(((1.0 - normalized) / qMax(0.01, 1.0 - hardness)) * 255), 255);
                }
            } else if (m_strokeStyle == Marker) {
                const qreal angle = qDegreesToRadians(18.0);
                const qreal rx = 0.9 * radius;
                const qreal ry = 0.45 * radius;
                const qreal rotatedX = dx * qCos(angle) - dy * qSin(angle);
                const qreal rotatedY = dx * qSin(angle) + dy * qCos(angle);
                const qreal ellipse = (rotatedX * rotatedX) / qMax(1.0, rx * rx)
                                    + (rotatedY * rotatedY) / qMax(1.0, ry * ry);
                if (ellipse <= 1.0) {
                    const qreal edge = qSqrt(ellipse);
                    alpha = edge < hardness ? 210 : qBound(0, (int)(((1.0 - edge) / qMax(0.01, 1.0 - hardness)) * 210), 210);
                }
            } else if (distance < radius) {
                qreal normalized = distance / radius;

                if (normalized < hardness) {
                    alpha = 255;
                } else {
                    qreal softEdge = (1.0 - normalized) / qMax(0.01, 1.0 - hardness);
                    alpha = qBound(0, (int)(softEdge * 255), 255);
                }
            }
            
            line[x] = qRgba(255, 255, 255, alpha);
        }
    }
    
    return dab;
}

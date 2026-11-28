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
    , m_dabStyle(SoftRound)
    , m_dabBase(0)
    , m_dabHardness(-1.0)
    , m_lastPressure(1.0)
{
    m_size = 20;
    m_hardness = 0.5;
    m_opacity = 1.0;
    m_spacing = 0.25;
}

BrushTool::~BrushTool()
{
}

void BrushTool::setStrokeStyle(StrokeStyle style)
{
    if (m_strokeStyle == style) {
        return;
    }

    m_strokeStyle = style;
    emit propertyChanged();
}

void BrushTool::mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (event->button() != Qt::LeftButton) {
        return;
    }

    Layer *currentLayer = m_canvas->getLayerManager()->getCurrentLayer();
    if (!currentLayer || currentLayer->isLocked()) {
        return;
    }

    m_isDrawing = true;
    m_lastPoint = pos;
    m_lastPressure = pressure;
    m_beforeImage = currentLayer->getImage()->copy();

    m_strokeBuffer = QImage(m_canvas->getDocumentSize(), QImage::Format_ARGB32_Premultiplied);
    m_strokeBuffer.fill(Qt::transparent);

    drawDab(QPointF(pos), pressure);
}

void BrushTool::mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (!m_isDrawing || !(event->buttons() & Qt::LeftButton)) {
        return;
    }

    drawStroke(QPointF(m_lastPoint), QPointF(pos), m_lastPressure, pressure);
    m_lastPoint = pos;
    m_lastPressure = pressure;

    if (m_canvas) {
        m_canvas->update();
    }
}

void BrushTool::mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    Q_UNUSED(pos)
    Q_UNUSED(pressure)

    if (event->button() != Qt::LeftButton || !m_isDrawing) {
        return;
    }

    m_isDrawing = false;

    Layer *currentLayer = m_canvas->getLayerManager()->getCurrentLayer();
    if (currentLayer && !currentLayer->isLocked() && !m_strokeBuffer.isNull()) {
        QPainter painter(currentLayer->getImage());
        painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
        m_canvas->clipPainterToMarquee(painter);
        painter.setOpacity(strokeOpacity());
        painter.drawImage(0, 0, m_strokeBuffer);
        painter.end();

        if (m_canvas->getCommandHistory() && !m_beforeImage.isNull()) {
            m_canvas->getCommandHistory()->push(new DrawCommand(currentLayer, m_beforeImage, currentLayer->getImage()->copy()));
        }
    }

    m_strokeBuffer = QImage();
    m_beforeImage = QImage();

    if (m_canvas) {
        m_canvas->update();
    }
}

void BrushTool::drawOverlay(QPainter &painter)
{
    if (!m_isDrawing || m_strokeBuffer.isNull()) {
        return;
    }

    painter.save();
    painter.setOpacity(strokeOpacity());
    painter.drawImage(0, 0, m_strokeBuffer);
    painter.restore();
}

qreal BrushTool::strokeOpacity() const
{
    return m_strokeStyle == Marker ? m_opacity * 0.82 : m_opacity;
}

void BrushTool::ensureDab()
{
    const QColor color = m_canvas ? m_canvas->getPrimaryColor() : QColor(Qt::black);
    const int base = qBound(16, m_size * 2, 1024);

    if (m_brushDab.isNull() || m_dabBase != base || m_dabColor != color
        || !qFuzzyCompare(m_dabHardness, m_hardness) || m_dabStyle != m_strokeStyle) {
        m_brushDab = buildDab();
        m_dabBase = base;
        m_dabColor = color;
        m_dabHardness = m_hardness;
        m_dabStyle = m_strokeStyle;
    }
}

QImage BrushTool::buildDab() const
{
    const int size = qBound(16, m_size * 2, 1024);
    QImage dab(size, size, QImage::Format_ARGB32_Premultiplied);
    dab.fill(Qt::transparent);

    const QColor color = m_canvas ? m_canvas->getPrimaryColor() : QColor(Qt::black);
    const qreal radius = size / 2.0;
    const qreal center = (size - 1) / 2.0;
    const qreal hardness = qBound(0.0, m_hardness, 1.0);

    for (int y = 0; y < size; ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(dab.scanLine(y));
        for (int x = 0; x < size; ++x) {
            const qreal dx = x - center;
            const qreal dy = y - center;
            qreal coverage = 0.0;
            qreal alpha = 0.0;

            if (m_strokeStyle == Square) {
                const qreal maxDistance = qMax(qAbs(dx), qAbs(dy));
                const qreal normalized = maxDistance / radius;
                coverage = qBound(0.0, radius - maxDistance + 0.5, 1.0);
                if (normalized < 1.0) {
                    alpha = normalized < hardness ? 1.0 : qMax(0.0, (1.0 - normalized) / qMax(0.01, 1.0 - hardness));
                }
            } else if (m_strokeStyle == Marker) {
                const qreal angle = qDegreesToRadians(18.0);
                const qreal rx = 0.9 * radius;
                const qreal ry = 0.45 * radius;
                const qreal rotatedX = dx * qCos(angle) - dy * qSin(angle);
                const qreal rotatedY = dx * qSin(angle) + dy * qCos(angle);
                const qreal ellipse = (rotatedX * rotatedX) / qMax(1.0, rx * rx)
                                    + (rotatedY * rotatedY) / qMax(1.0, ry * ry);
                coverage = qBound(0.0, (1.0 - qSqrt(ellipse)) * radius + 0.5, 1.0);
                if (ellipse <= 1.0) {
                    const qreal edge = qSqrt(ellipse);
                    alpha = edge < hardness ? 1.0 : qMax(0.0, (1.0 - edge) / qMax(0.01, 1.0 - hardness));
                }
            } else if (m_strokeStyle == HardRound) {
                const qreal distance = qSqrt(dx * dx + dy * dy);
                coverage = qBound(0.0, (radius - distance) / 1.2 + 0.5, 1.0);
                if (distance < radius) {
                    alpha = 1.0;
                }
            } else if (m_strokeStyle == Airbrush) {
                const qreal distance = qSqrt(dx * dx + dy * dy);
                const qreal normalized = distance / radius;
                coverage = qBound(0.0, (radius - distance) / 2.0 + 0.5, 1.0);
                if (normalized < 1.0) {
                    alpha = qPow(1.0 - normalized, 2.4);
                }
            } else if (m_strokeStyle == Chisel) {
                const qreal angle = qDegreesToRadians(45.0);
                const qreal rx = 0.95 * radius;
                const qreal ry = 0.30 * radius;
                const qreal rotatedX = dx * qCos(angle) - dy * qSin(angle);
                const qreal rotatedY = dx * qSin(angle) + dy * qCos(angle);
                const qreal ellipse = (rotatedX * rotatedX) / qMax(1.0, rx * rx)
                                    + (rotatedY * rotatedY) / qMax(1.0, ry * ry);
                coverage = qBound(0.0, (1.0 - qSqrt(ellipse)) * radius + 0.5, 1.0);
                if (ellipse <= 1.0) {
                    const qreal edge = qSqrt(ellipse);
                    alpha = edge < hardness ? 1.0 : qMax(0.0, (1.0 - edge) / qMax(0.01, 1.0 - hardness));
                }
            } else if (m_strokeStyle == Chalk) {
                const qreal distance = qSqrt(dx * dx + dy * dy);
                const qreal normalized = distance / radius;
                coverage = qBound(0.0, radius - distance + 0.5, 1.0);
                if (distance < radius) {
                    alpha = normalized < hardness ? 1.0 : qMax(0.0, (1.0 - normalized) / qMax(0.01, 1.0 - hardness));
                    quint32 hash = quint32(x / 6) * 374761393u + quint32(y / 6) * 668265263u;
                    hash = (hash ^ (hash >> 13)) * 1274126177u;
                    const qreal grain = 0.28 + 0.72 * (((hash ^ (hash >> 16)) & 0xff) / 255.0);
                    alpha *= grain;
                }
            } else if (m_strokeStyle == Watercolor) {
                const qreal distance = qSqrt(dx * dx + dy * dy);
                const qreal normalized = distance / radius;
                coverage = qBound(0.0, radius - distance + 0.5, 1.0);
                if (normalized < 1.0) {
                    alpha = qPow(1.0 - normalized, 1.35) * 0.66;
                    quint32 hash = quint32(x / 5) * 2246822519u + quint32(y / 5) * 3266489917u;
                    hash = (hash ^ (hash >> 15)) * 2654435761u;
                    alpha *= 0.55 + 0.45 * (((hash ^ (hash >> 13)) & 0xff) / 255.0);
                }
            } else if (m_strokeStyle == Ink) {
                const qreal angle = qDegreesToRadians(35.0);
                const qreal rx = 0.92 * radius;
                const qreal ry = 0.52 * radius;
                const qreal rotatedX = dx * qCos(angle) - dy * qSin(angle);
                const qreal rotatedY = dx * qSin(angle) + dy * qCos(angle);
                const qreal ellipse = (rotatedX * rotatedX) / qMax(1.0, rx * rx)
                                    + (rotatedY * rotatedY) / qMax(1.0, ry * ry);
                coverage = qBound(0.0, (1.0 - qSqrt(ellipse)) * radius + 0.5, 1.0);
                if (ellipse <= 1.0) {
                    alpha = 1.0;
                    quint32 hash = quint32(x) * 3266489917u + quint32(y) * 668265263u;
                    hash = (hash ^ (hash >> 13)) * 1274126177u;
                    if ((hash & 0xff) < 22) {
                        alpha *= 0.82;
                    }
                }
            } else if (m_strokeStyle == Bristle) {
                const qreal distance = qSqrt(dx * dx + dy * dy);
                const qreal normalized = distance / radius;
                coverage = qBound(0.0, radius - distance + 0.5, 1.0);
                if (distance < radius) {
                    alpha = normalized < hardness ? 1.0 : qMax(0.0, (1.0 - normalized) / qMax(0.01, 1.0 - hardness));
                    const qreal phase = dx + radius;
                    const qreal stripe = phase - 10.0 * qFloor(phase / 10.0);
                    if (stripe < 3.0) {
                        alpha *= 0.12;
                    }
                    quint32 hash = quint32(x) * 374761393u + quint32(y / 2) * 668265263u;
                    hash = (hash ^ (hash >> 13)) * 1274126177u;
                    if (((hash >> 8) & 0xff) < 35) {
                        alpha *= 0.28;
                    }
                }
            } else {
                const qreal distance = qSqrt(dx * dx + dy * dy);
                const qreal normalized = distance / radius;
                coverage = qBound(0.0, radius - distance + 0.5, 1.0);
                if (distance < radius) {
                    alpha = normalized < hardness ? 1.0 : qMax(0.0, (1.0 - normalized) / qMax(0.01, 1.0 - hardness));
                }
            }

            const int a = qRound(qBound(0.0, alpha * coverage, 1.0) * 255.0);
            line[x] = qPremultiply(qRgba(color.red(), color.green(), color.blue(), a));
        }
    }

    return dab;
}

void BrushTool::drawDab(const QPointF &pos, qreal pressure)
{
    if (!m_canvas || m_strokeBuffer.isNull()) {
        return;
    }

    ensureDab();

    const qreal dabSize = qMax(1.0, m_size * qBound(0.05, pressure, 1.0));
    QPainter painter(&m_strokeBuffer);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);

    for (const QPoint &point : m_canvas->symmetryPoints(pos.toPoint())) {
        const QRectF target(point.x() - dabSize / 2.0, point.y() - dabSize / 2.0, dabSize, dabSize);
        painter.drawImage(target, m_brushDab);
    }
}

void BrushTool::drawStroke(const QPointF &from, const QPointF &to, qreal pressureFrom, qreal pressureTo)
{
    if (!m_canvas || m_strokeBuffer.isNull()) {
        return;
    }

    const QPointF delta = to - from;
    const qreal distance = qSqrt(delta.x() * delta.x() + delta.y() * delta.y());
    qreal spacingScale = m_spacing;
    if (m_strokeStyle == Chalk) {
        spacingScale = qMax(spacingScale, 0.3);
    } else if (m_strokeStyle == Bristle) {
        spacingScale = qMax(spacingScale, 0.32);
    }
    const qreal spacing = qMax(0.5, spacingScale * qMax(1.0, m_size * qBound(0.05, pressureTo, 1.0)));
    const int steps = qMax(1, static_cast<int>(qCeil(distance / spacing)));

    for (int i = 0; i <= steps; ++i) {
        const qreal t = static_cast<qreal>(i) / steps;
        const QPointF pos(from.x() + delta.x() * t, from.y() + delta.y() * t);
        const qreal pressure = pressureFrom + (pressureTo - pressureFrom) * t;
        drawDab(pos, pressure);
    }
}

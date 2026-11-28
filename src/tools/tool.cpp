#include "tool.h"

Tool::Tool(Canvas *canvas, QObject *parent)
    : QObject(parent)
    , m_canvas(canvas)
    , m_size(10)
    , m_opacity(1.0)
    , m_hardness(0.5)
    , m_spacing(0.25)
    , m_stabilization(0.0)
    , m_isDrawing(false)
{
}

Tool::~Tool()
{
}

void Tool::drawOverlay(QPainter &painter)
{
    // Default: no overlay
}

void Tool::setSize(int size)
{
    const int clampedSize = qMax(1, size);
    if (m_size == clampedSize) {
        return;
    }

    m_size = clampedSize;
    emit propertyChanged();
}

void Tool::setOpacity(qreal opacity)
{
    const qreal clampedOpacity = qBound(0.0, opacity, 1.0);
    if (qFuzzyCompare(m_opacity, clampedOpacity)) {
        return;
    }

    m_opacity = clampedOpacity;
    emit propertyChanged();
}

void Tool::setHardness(qreal hardness)
{
    const qreal clampedHardness = qBound(0.0, hardness, 1.0);
    if (qFuzzyCompare(m_hardness, clampedHardness)) {
        return;
    }

    m_hardness = clampedHardness;
    emit propertyChanged();
}

void Tool::setSpacing(qreal spacing)
{
    const qreal clampedSpacing = qMax(0.01, spacing);
    if (qFuzzyCompare(m_spacing, clampedSpacing)) {
        return;
    }

    m_spacing = clampedSpacing;
    emit propertyChanged();
}

void Tool::setStabilization(qreal stabilization)
{
    const qreal clamped = qBound(0.0, stabilization, 1.0);
    if (qFuzzyCompare(m_stabilization, clamped)) {
        return;
    }

    m_stabilization = clamped;
    emit propertyChanged();
}

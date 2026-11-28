#include "canvas.h"

#include "commandhistory.h"
#include "commands/drawcommand.h"
#include "filters/filterbase.h"
#include "layer.h"
#include "layermanager.h"
#include "thememanager.h"
#include "tools/tool.h"

#include <QImageReader>
#include <QTimer>
#include <QImageWriter>
#include <QLineF>
#include <QMouseEvent>
#include <QNativeGestureEvent>
#include <QPainter>
#include <QVariantAnimation>
#include <QPainterPath>
#include <QRegion>
#include <QTabletEvent>
#include <QTouchEvent>
#include <QTransform>
#include <QWheelEvent>
#include <QtMath>

Canvas::Canvas(QWidget *parent)
    : QWidget(parent)
    , m_layerManager(nullptr)
    , m_currentTool(nullptr)
    , m_commandHistory(nullptr)
    , m_primaryColor(Qt::black)
    , m_secondaryColor(Qt::white)
    , m_documentSize(1080, 1080)
    , m_viewOffset(0, 0)
    , m_zoomLevel(1.0)
    , m_showGrid(false)
    , m_showRulers(false)
    , m_gridSize(20)
    , m_isPanning(false)
    , m_tabletPressure(1.0)
    , m_showBrushCursor(true)
    , m_touchMode(false)
    , m_touchActive(false)
    , m_isTouchDrawing(false)
    , m_isTouchNavigating(false)
    , m_altPicking(false)
    , m_touchLastDistance(0.0)
    , m_symmetryMode(SymmetryOff)
    , m_backgroundMode(TransparentBackground)
    , m_viewAnimation(nullptr)
    , m_hasMarquee(false)
    , m_marqueeInverted(false)
    , m_antsTimer(nullptr)
    , m_antsOffset(0)
    , m_selectedItemIndex(-1)
    , m_isDraggingItem(false)
    , m_isResizingItem(false)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_StaticContents);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAttribute(Qt::WA_AcceptTouchEvents, true);
    setCursor(Qt::CrossCursor);

    rebuildCheckerTile();

    m_antsTimer = new QTimer(this);
    m_antsTimer->setInterval(110);
    connect(m_antsTimer, &QTimer::timeout, this, [this]() {
        m_antsOffset = (m_antsOffset + 1) % 8;
        const QRegion dirty = marqueeUpdateRegion();
        if (dirty.isEmpty()) {
            update();
        } else {
            update(dirty);
        }
    });

    m_layerManager = new LayerManager(m_documentSize, this);
    m_layerManager->addLayer();
}

Canvas::~Canvas()
{
    delete m_currentTool;
}

void Canvas::rebuildCheckerTile()
{
    const int tileSize = 20;
    const int half = tileSize / 2;
    m_checkerTile = QPixmap(tileSize, tileSize);
    m_checkerTile.fill(QColor(247, 248, 250));

    QPainter painter(&m_checkerTile);
    painter.fillRect(0, 0, half, half, QColor(224, 227, 233));
    painter.fillRect(half, half, half, half, QColor(224, 227, 233));
}

void Canvas::newDocument(int width, int height, const QColor &backgroundColor)
{
    m_documentSize = QSize(width, height);
    m_layerManager->reset(m_documentSize);
    m_layerManager->addLayer();

    if (backgroundColor != Qt::transparent) {
        m_layerManager->getCurrentLayer()->getImage()->fill(backgroundColor);
    }

    m_items.clear();
    m_selectedItemIndex = -1;
    clearMarqueeSelection();
    emit itemSelectionChanged();
    zoomToFit();

    update();
    emit modified();
}

bool Canvas::loadDocument(const QString &filePath)
{
    QImageReader reader(filePath);
    QImage image = reader.read();
    if (image.isNull()) {
        return false;
    }

    m_documentSize = image.size();
    m_layerManager->reset(m_documentSize);

    Layer *layer = m_layerManager->addLayer();
    *layer->getImage() = image.convertToFormat(QImage::Format_ARGB32);

    m_items.clear();
    m_selectedItemIndex = -1;
    clearMarqueeSelection();
    emit itemSelectionChanged();
    zoomToFit();

    update();
    emit modified();
    return true;
}

bool Canvas::saveDocument(const QString &filePath)
{
    QImageWriter writer(filePath);
    return writer.write(getCompositeImage());
}

int Canvas::addTextItem(const QPoint &position, const QString &text, const QFont &font, const QColor &color, qreal opacity, Qt::Alignment alignment)
{
    if (text.trimmed().isEmpty()) {
        return -1;
    }

    CanvasItem item(CanvasItem::Text);
    item.setStartPoint(position);
    item.setEndPoint(position);
    item.setText(text);
    item.setFont(font);
    item.setColor(color);
    item.setOpacity(opacity);
    item.setAlignment(alignment);

    m_items.append(item);
    m_selectedItemIndex = m_items.size() - 1;
    update();
    emit modified();
    emit itemSelectionChanged();
    return m_selectedItemIndex;
}

int Canvas::addShapeItem(const QString &shapeType, const QPoint &start, const QPoint &end, const QColor &color, qreal opacity, int strokeWidth, bool filled)
{
    CanvasItem::Type type = CanvasItem::Rectangle;
    if (shapeType == QStringLiteral("ellipse")) {
        type = CanvasItem::Ellipse;
    } else if (shapeType == QStringLiteral("line")) {
        type = CanvasItem::Line;
    }

    CanvasItem item(type);
    item.setStartPoint(start);
    item.setEndPoint(end);
    item.setColor(color);
    item.setOpacity(opacity);
    item.setStrokeWidth(strokeWidth);
    item.setFilled(filled);

    m_items.append(item);
    m_selectedItemIndex = m_items.size() - 1;
    update();
    emit modified();
    return m_selectedItemIndex;
}

bool Canvas::selectItemAt(const QPoint &pos)
{
    m_selectedItemIndex = findItemAt(pos);
    update();
    emit itemSelectionChanged();
    return m_selectedItemIndex >= 0;
}

void Canvas::clearItemSelection()
{
    m_selectedItemIndex = -1;
    m_isDraggingItem = false;
    m_isResizingItem = false;
    update();
    emit itemSelectionChanged();
}

bool Canvas::startItemInteraction(const QPoint &pos)
{
    if (m_selectedItemIndex < 0 || m_selectedItemIndex >= m_items.size()) {
        return false;
    }

    CanvasItem &item = m_items[m_selectedItemIndex];
    const QPointF point(pos);

    if (item.hitHandle(point)) {
        m_isResizingItem = true;
        m_isDraggingItem = false;
        m_lastItemPoint = point;
        return true;
    }

    if (item.hitTest(point)) {
        m_isDraggingItem = true;
        m_isResizingItem = false;
        m_lastItemPoint = point;
        return true;
    }

    return false;
}

void Canvas::updateItemInteraction(const QPoint &pos)
{
    if (m_selectedItemIndex < 0 || m_selectedItemIndex >= m_items.size()) {
        return;
    }

    CanvasItem &item = m_items[m_selectedItemIndex];
    const QPointF point(pos);

    if (m_isDraggingItem) {
        item.moveBy(point - m_lastItemPoint);
        m_lastItemPoint = point;
        update();
        emit modified();
    } else if (m_isResizingItem) {
        item.resizeTo(point);
        m_lastItemPoint = point;
        update();
        emit modified();
    }
}

void Canvas::finishItemInteraction()
{
    m_isDraggingItem = false;
    m_isResizingItem = false;
    emit itemSelectionChanged();
}

bool Canvas::hasSelectedItem() const
{
    return m_selectedItemIndex >= 0 && m_selectedItemIndex < m_items.size();
}

bool Canvas::editSelectedText(const QString &text, const QFont &font)
{
    if (!hasSelectedItem()) {
        return false;
    }

    CanvasItem &item = m_items[m_selectedItemIndex];
    if (item.type() != CanvasItem::Text || text.trimmed().isEmpty()) {
        return false;
    }

    item.setText(text);
    item.setFont(font);
    update();
    emit modified();
    emit itemSelectionChanged();
    return true;
}

bool Canvas::updateSelectedShape(bool filled, int strokeWidth)
{
    if (!hasSelectedItem()) {
        return false;
    }

    CanvasItem &item = m_items[m_selectedItemIndex];
    if (item.type() != CanvasItem::Rectangle && item.type() != CanvasItem::Ellipse && item.type() != CanvasItem::Line) {
        return false;
    }

    item.setFilled(filled);
    item.setStrokeWidth(strokeWidth);
    update();
    emit modified();
    return true;
}

bool Canvas::updateSelectedTextFont(const QFont &font)
{
    if (!hasSelectedItem()) {
        return false;
    }

    CanvasItem &item = m_items[m_selectedItemIndex];
    if (item.type() != CanvasItem::Text) {
        return false;
    }

    item.setFont(font);
    update();
    emit modified();
    return true;
}

bool Canvas::hasSelectedText() const
{
    return hasSelectedItem() && m_items[m_selectedItemIndex].type() == CanvasItem::Text;
}

QFont Canvas::selectedTextFont() const
{
    return hasSelectedText() ? m_items[m_selectedItemIndex].font() : QFont();
}

Qt::Alignment Canvas::selectedTextAlignment() const
{
    return hasSelectedText() ? m_items[m_selectedItemIndex].alignment() : Qt::AlignLeft;
}

qreal Canvas::selectedTextOpacity() const
{
    return hasSelectedText() ? m_items[m_selectedItemIndex].opacity() : 1.0;
}

QPointF Canvas::selectedItemPosition() const
{
    return hasSelectedItem() ? m_items[m_selectedItemIndex].startPoint() : QPointF();
}

bool Canvas::moveSelectedItemTo(const QPointF &position)
{
    if (!hasSelectedItem()) {
        return false;
    }

    CanvasItem &item = m_items[m_selectedItemIndex];
    item.moveBy(position - item.startPoint());
    update();
    emit modified();
    return true;
}

bool Canvas::updateSelectedTextAlignment(Qt::Alignment alignment)
{
    if (!hasSelectedText()) {
        return false;
    }

    m_items[m_selectedItemIndex].setAlignment(alignment);
    update();
    emit modified();
    return true;
}

bool Canvas::updateSelectedTextOpacity(qreal opacity)
{
    if (!hasSelectedText()) {
        return false;
    }

    m_items[m_selectedItemIndex].setOpacity(opacity);
    update();
    emit modified();
    return true;
}

QString Canvas::selectedText() const
{
    if (!hasSelectedItem()) {
        return QString();
    }

    const CanvasItem &item = m_items[m_selectedItemIndex];
    return item.type() == CanvasItem::Text ? item.text() : QString();
}

bool Canvas::resizeDocument(const QSize &newSize, const QColor &fillColor)
{
    if (!newSize.isValid() || newSize.isEmpty() || newSize == m_documentSize) {
        return false;
    }

    for (int i = 0; i < m_layerManager->getLayerCount(); ++i) {
        Layer *layer = m_layerManager->getLayer(i);
        if (!layer) {
            continue;
        }

        QImage resized(newSize, QImage::Format_ARGB32);
        resized.fill(fillColor);

        QPainter painter(&resized);
        painter.drawImage(0, 0, *layer->getImage());
        painter.end();

        *layer->getImage() = resized;
    }

    m_documentSize = newSize;
    m_layerManager->setDocumentSize(m_documentSize);
    clearMarqueeSelection();
    updateViewport();
    update();
    emit modified();
    return true;
}

bool Canvas::cropDocument(const QRect &cropRect)
{
    const QRect normalizedRect = cropRect.normalized().intersected(QRect(QPoint(0, 0), m_documentSize));
    if (normalizedRect.isEmpty()) {
        return false;
    }

    for (int i = 0; i < m_layerManager->getLayerCount(); ++i) {
        Layer *layer = m_layerManager->getLayer(i);
        if (!layer) {
            continue;
        }
        *layer->getImage() = layer->getImage()->copy(normalizedRect);
    }

    for (CanvasItem &item : m_items) {
        item.moveBy(-normalizedRect.topLeft());
    }

    m_documentSize = normalizedRect.size();
    m_layerManager->setDocumentSize(m_documentSize);
    clearMarqueeSelection();
    emit itemSelectionChanged();
    updateViewport();
    update();
    emit modified();
    return true;
}

bool Canvas::rotateDocument90(bool clockwise)
{
    if (m_layerManager->getLayerCount() == 0) {
        return false;
    }

    const QSize oldSize = m_documentSize;
    QTransform transform;
    transform.rotate(clockwise ? 90 : -90);

    for (int i = 0; i < m_layerManager->getLayerCount(); ++i) {
        Layer *layer = m_layerManager->getLayer(i);
        if (!layer) {
            continue;
        }
        *layer->getImage() = layer->getImage()->transformed(transform, Qt::SmoothTransformation);
    }

    for (CanvasItem &item : m_items) {
        const QPointF start = item.startPoint();
        const QPointF end = item.endPoint();
        const auto rotatePoint = [clockwise, oldSize](const QPointF &point) {
            return clockwise ? QPointF(oldSize.height() - point.y(), point.x()) : QPointF(point.y(), oldSize.width() - point.x());
        };
        item.setStartPoint(rotatePoint(start));
        item.setEndPoint(rotatePoint(end));
    }

    m_documentSize.transpose();
    m_layerManager->setDocumentSize(m_documentSize);
    clearMarqueeSelection();
    emit itemSelectionChanged();
    updateViewport();
    update();
    emit modified();
    return true;
}

bool Canvas::flipDocument(bool horizontal, bool vertical)
{
    if ((!horizontal && !vertical) || m_layerManager->getLayerCount() == 0) {
        return false;
    }

    Qt::Orientations orientations;
    if (horizontal) {
        orientations |= Qt::Horizontal;
    }
    if (vertical) {
        orientations |= Qt::Vertical;
    }

    for (int i = 0; i < m_layerManager->getLayerCount(); ++i) {
        Layer *layer = m_layerManager->getLayer(i);
        if (!layer) {
            continue;
        }
        *layer->getImage() = layer->getImage()->flipped(orientations);
    }

    for (CanvasItem &item : m_items) {
        QPointF start = item.startPoint();
        QPointF end = item.endPoint();
        if (horizontal) {
            start.setX(m_documentSize.width() - start.x());
            end.setX(m_documentSize.width() - end.x());
        }
        if (vertical) {
            start.setY(m_documentSize.height() - start.y());
            end.setY(m_documentSize.height() - end.y());
        }
        item.setStartPoint(start);
        item.setEndPoint(end);
    }

    clearMarqueeSelection();
    emit itemSelectionChanged();
    update();
    emit modified();
    return true;
}

bool Canvas::applyFilterToCurrentLayer(FilterBase &filter)
{
    Layer *layer = m_layerManager->getCurrentLayer();
    if (!layer || layer->isLocked()) {
        return false;
    }

    const QImage beforeImage = layer->getImage()->copy();
    const QImage afterImage = filter.apply(beforeImage);
    *layer->getImage() = afterImage;

    if (m_commandHistory) {
        m_commandHistory->push(new DrawCommand(layer, beforeImage, afterImage));
    }

    update();
    emit modified();
    return true;
}

bool Canvas::clearCurrentLayer()
{
    Layer *layer = m_layerManager->getCurrentLayer();
    if (!layer || layer->isLocked()) {
        return false;
    }

    const QImage beforeImage = layer->getImage()->copy();
    layer->clear();
    const QImage afterImage = layer->getImage()->copy();

    if (m_commandHistory) {
        m_commandHistory->push(new DrawCommand(layer, beforeImage, afterImage));
    }

    update();
    emit modified();
    return true;
}

bool Canvas::placeImage(const QImage &image)
{
    if (image.isNull()) {
        return false;
    }

    QImage placed = image;
    if (placed.width() > m_documentSize.width() || placed.height() > m_documentSize.height()) {
        placed = placed.scaled(m_documentSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    Layer *layer = m_layerManager->addLayer(tr("Placed Image"));
    if (!layer) {
        return false;
    }

    QImage targetImage(m_documentSize, QImage::Format_ARGB32);
    targetImage.fill(Qt::transparent);

    QPainter painter(&targetImage);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.drawImage(QPoint((m_documentSize.width() - placed.width()) / 2, (m_documentSize.height() - placed.height()) / 2), placed);
    painter.end();

    *layer->getImage() = targetImage;
    update();
    emit modified();
    return true;
}

bool Canvas::pasteImage(const QImage &image)
{
    if (image.isNull()) {
        return false;
    }

    Layer *layer = m_layerManager->addLayer(tr("Pasted Layer"));
    if (!layer) {
        return false;
    }

    QImage targetImage(m_documentSize, QImage::Format_ARGB32);
    targetImage.fill(Qt::transparent);

    const QPoint topLeft((m_documentSize.width() - image.width()) / 2, (m_documentSize.height() - image.height()) / 2);

    QPainter painter(&targetImage);
    painter.drawImage(topLeft, image);
    painter.end();

    *layer->getImage() = targetImage;
    update();
    emit modified();
    return true;
}

void Canvas::setCurrentTool(Tool *tool)
{
    delete m_currentTool;
    m_currentTool = tool;

    if (!m_currentTool) {
        setCursor(Qt::ArrowCursor);
        return;
    }

    const QString name = m_currentTool->getName();
    if (name == tr("Select")) {
        setCursor(Qt::ArrowCursor);
    } else if (name == tr("Fill") || name == tr("Eyedropper")) {
        setCursor(Qt::PointingHandCursor);
    } else if (name == tr("Text")) {
        setCursor(Qt::IBeamCursor);
    } else {
        setCursor(Qt::CrossCursor);
    }
}

void Canvas::zoomIn()
{
    const QPointF anchor(width() / 2.0, height() / 2.0);
    const qreal target = qBound(0.05, m_zoomLevel * 1.25, 16.0);
    animateView(target, zoomTargetOffset(target, anchor));
}

void Canvas::zoomOut()
{
    const QPointF anchor(width() / 2.0, height() / 2.0);
    const qreal target = qBound(0.05, m_zoomLevel / 1.25, 16.0);
    animateView(target, zoomTargetOffset(target, anchor));
}

void Canvas::zoomToFit()
{
    if (m_documentSize.isEmpty() || width() <= 0 || height() <= 0) {
        return;
    }

    const qreal availableWidth = qMax(64.0, width() - 56.0);
    const qreal availableHeight = qMax(64.0, height() - 56.0);
    const qreal fitZoom = qBound(0.05, qMin(availableWidth / m_documentSize.width(), availableHeight / m_documentSize.height()), 8.0);

    const QSize scaledSize = m_documentSize * fitZoom;
    const QPoint fitOffset((width() - scaledSize.width()) / 2, (height() - scaledSize.height()) / 2);
    animateView(fitZoom, fitOffset);
}

void Canvas::zoomToActual()
{
    const QPointF anchor(width() / 2.0, height() / 2.0);
    animateView(1.0, zoomTargetOffset(1.0, anchor));
}

QPoint Canvas::zoomTargetOffset(qreal targetZoom, const QPointF &anchor) const
{
    const QPointF canvasPoint((anchor.x() - m_viewOffset.x()) / m_zoomLevel, (anchor.y() - m_viewOffset.y()) / m_zoomLevel);
    return QPoint(qRound(anchor.x() - canvasPoint.x() * targetZoom), qRound(anchor.y() - canvasPoint.y() * targetZoom));
}

void Canvas::animateView(qreal targetZoom, const QPoint &targetOffset, int duration)
{
    if (m_viewAnimation) {
        m_viewAnimation->stop();
        m_viewAnimation->deleteLater();
        m_viewAnimation = nullptr;
    }

    const qreal startZoom = m_zoomLevel;
    const QPoint startOffset = m_viewOffset;
    if (qFuzzyCompare(startZoom, targetZoom) && startOffset == targetOffset) {
        return;
    }

    auto *animation = new QVariantAnimation(this);
    m_viewAnimation = animation;
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    animation->setDuration(duration);
    animation->setEasingCurve(QEasingCurve::OutCubic);

    connect(animation, &QVariantAnimation::valueChanged, this, [this, startZoom, targetZoom, startOffset, targetOffset](const QVariant &value) {
        const qreal t = value.toReal();
        m_zoomLevel = startZoom + (targetZoom - startZoom) * t;
        m_viewOffset = QPoint(qRound(startOffset.x() + (targetOffset.x() - startOffset.x()) * t), qRound(startOffset.y() + (targetOffset.y() - startOffset.y()) * t));
        update();
        emit zoomChanged(m_zoomLevel);
    });
    connect(animation, &QAbstractAnimation::finished, this, [this, animation]() {
        if (m_viewAnimation == animation) {
            m_viewAnimation = nullptr;
        }
        animation->deleteLater();
    });
    animation->start();
}

void Canvas::setBackgroundMode(BackgroundMode mode)
{
    if (m_backgroundMode == mode) {
        return;
    }

    m_backgroundMode = mode;
    update();
}

void Canvas::setMarqueeSelection(const QRect &rect, bool inverted)
{
    const QRect clamped = rect.normalized().intersected(QRect(QPoint(0, 0), m_documentSize));
    if (clamped.width() < 2 || clamped.height() < 2) {
        clearMarqueeSelection();
        return;
    }

    m_marqueeRect = clamped;
    m_hasMarquee = true;
    m_marqueeInverted = inverted;
    if (m_antsTimer && !m_antsTimer->isActive()) {
        m_antsTimer->start();
    }
    update();
    emit marqueeSelectionChanged();
}

void Canvas::clearMarqueeSelection()
{
    if (!m_hasMarquee) {
        return;
    }

    m_hasMarquee = false;
    m_marqueeInverted = false;
    m_marqueeRect = QRect();
    if (m_antsTimer) {
        m_antsTimer->stop();
    }
    update();
    emit marqueeSelectionChanged();
}

void Canvas::selectAllMarquee()
{
    m_marqueeRect = QRect(QPoint(0, 0), m_documentSize);
    m_hasMarquee = true;
    m_marqueeInverted = false;
    if (m_antsTimer) {
        m_antsTimer->start();
    }
    update();
    emit marqueeSelectionChanged();
}

void Canvas::invertMarqueeSelection()
{
    if (!m_hasMarquee) {
        selectAllMarquee();
        return;
    }

    m_marqueeInverted = !m_marqueeInverted;
    update();
    emit marqueeSelectionChanged();
}

QPainterPath Canvas::marqueePath() const
{
    QPainterPath path;
    if (!m_hasMarquee) {
        return path;
    }

    const QRect docRect(QPoint(0, 0), m_documentSize);
    const QRect selection = m_marqueeRect.intersected(docRect);
    if (m_marqueeInverted) {
        path.addRect(docRect);
        QPainterPath hole;
        hole.addRect(selection);
        path = path.subtracted(hole);
    } else {
        path.addRect(selection);
    }
    return path;
}

QRegion Canvas::marqueeUpdateRegion() const
{
    QRegion region;
    if (!m_hasMarquee) {
        return region;
    }

    const auto borderRegion = [](const QRectF &viewRect) {
        const QRect outer = viewRect.toAlignedRect().adjusted(-4, -4, 4, 4);
        const QRect inner = outer.adjusted(4, 4, -4, -4);
        QRegion border(outer);
        border -= QRegion(inner);
        return border;
    };

    const QRectF selectionRect(m_viewOffset.x() + m_marqueeRect.x() * m_zoomLevel,
                               m_viewOffset.y() + m_marqueeRect.y() * m_zoomLevel,
                               m_marqueeRect.width() * m_zoomLevel,
                               m_marqueeRect.height() * m_zoomLevel);
    region = borderRegion(selectionRect);

    if (m_marqueeInverted) {
        const QRectF docRect(m_viewOffset.x(), m_viewOffset.y(),
                             m_documentSize.width() * m_zoomLevel,
                             m_documentSize.height() * m_zoomLevel);
        region += borderRegion(docRect);
    }

    return region.intersected(QRegion(rect()));
}

void Canvas::clipPainterToMarquee(QPainter &painter) const
{
    if (m_hasMarquee) {
        painter.setClipPath(marqueePath(), Qt::IntersectClip);
    }
}

bool Canvas::isPointSelected(const QPoint &point) const
{
    if (!m_hasMarquee) {
        return true;
    }

    const bool inside = m_marqueeRect.contains(point);
    return m_marqueeInverted ? !inside : inside;
}

void Canvas::setZoomLevel(qreal zoom)
{
    setZoomLevelAt(zoom, QPointF(width() / 2.0, height() / 2.0));
}

void Canvas::setZoomLevelAt(qreal zoom, const QPointF &anchor)
{
    if (m_viewAnimation) {
        m_viewAnimation->stop();
        m_viewAnimation->deleteLater();
        m_viewAnimation = nullptr;
    }

    const qreal clamped = qBound(0.05, zoom, 16.0);
    if (qFuzzyCompare(clamped, m_zoomLevel)) {
        return;
    }

    const QPointF canvasPoint((anchor.x() - m_viewOffset.x()) / m_zoomLevel, (anchor.y() - m_viewOffset.y()) / m_zoomLevel);
    m_zoomLevel = clamped;
    m_viewOffset = QPoint(qRound(anchor.x() - canvasPoint.x() * m_zoomLevel), qRound(anchor.y() - canvasPoint.y() * m_zoomLevel));

    update();
    emit zoomChanged(m_zoomLevel);
}

void Canvas::setGridVisible(bool visible)
{
    m_showGrid = visible;
    update();
}

void Canvas::setRulersVisible(bool visible)
{
    m_showRulers = visible;
    update();
}

void Canvas::setSymmetryMode(SymmetryMode mode)
{
    m_symmetryMode = mode;
    update();
}

QVector<QPoint> Canvas::symmetryPoints(const QPoint &point) const
{
    QVector<QPoint> points;
    points.append(point);
    if (m_symmetryMode == SymmetryOff) {
        return points;
    }

    const int lastX = m_documentSize.width() - 1;
    const int lastY = m_documentSize.height() - 1;

    if (m_symmetryMode == SymmetryVertical || m_symmetryMode == SymmetryBoth) {
        points.append(QPoint(lastX - point.x(), point.y()));
    }
    if (m_symmetryMode == SymmetryHorizontal || m_symmetryMode == SymmetryBoth) {
        points.append(QPoint(point.x(), lastY - point.y()));
    }
    if (m_symmetryMode == SymmetryBoth) {
        points.append(QPoint(lastX - point.x(), lastY - point.y()));
    }

    return points;
}

void Canvas::setTouchMode(bool enabled)
{
    m_touchMode = enabled;
    setMouseTracking(!enabled);
    update();
}

void Canvas::setBrushCursorVisible(bool visible)
{
    m_showBrushCursor = visible;
    update();
}

void Canvas::clearSelection()
{
    clearItemSelection();
    update();
}

QImage Canvas::getCompositeImage() const
{
    QImage composite = m_layerManager->getCompositeImage();
    QPainter painter(&composite);
    drawCanvasItems(painter, false);
    return composite;
}

QColor Canvas::colorAt(const QPoint &canvasPoint) const
{
    const QImage composite = getCompositeImage();
    if (!QRect(QPoint(0, 0), m_documentSize).contains(canvasPoint)) {
        return QColor();
    }
    return composite.pixelColor(canvasPoint);
}

void Canvas::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.fillRect(rect(), ThemeManager::instance()->canvasBackdrop());

    const QSize scaledSize = m_documentSize * m_zoomLevel;
    const QRect canvasRect(m_viewOffset, scaledSize);

    painter.setPen(Qt::NoPen);
    for (int i = 9; i >= 1; --i) {
        painter.fillRect(canvasRect.adjusted(-i, -i + 6, i, i + 6), QColor(0, 0, 0, 6));
    }

    if (m_backgroundMode == WhiteBackground) {
        painter.fillRect(canvasRect, QColor(252, 252, 250));
    } else if (m_backgroundMode == BlackBackground) {
        painter.fillRect(canvasRect, QColor(15, 16, 18));
    } else {
        painter.fillRect(canvasRect, QBrush(m_checkerTile));
    }

    painter.save();
    painter.setClipRect(canvasRect);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, m_zoomLevel < 4.0);
    painter.drawImage(canvasRect, getCompositeImage());
    painter.restore();

    if (m_showGrid) {
        drawGrid(painter);
    }

    painter.save();
    painter.setClipRect(canvasRect);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, m_zoomLevel < 4.0);
    painter.translate(m_viewOffset);
    painter.scale(m_zoomLevel, m_zoomLevel);
    drawCanvasItems(painter, true);
    if (m_currentTool) {
        painter.save();
        clipPainterToMarquee(painter);
        m_currentTool->drawOverlay(painter);
        painter.restore();
    }
    painter.restore();

    if (m_symmetryMode != SymmetryOff) {
        drawSymmetryGuides(painter, canvasRect);
    }

    if (m_showRulers) {
        drawRulers(painter);
    }

    painter.setPen(QPen(ThemeManager::instance()->borderColor(), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(canvasRect.adjusted(0, 0, -1, -1));

    if (m_hasMarquee) {
        const QRectF viewRect(m_viewOffset.x() + m_marqueeRect.x() * m_zoomLevel,
                              m_viewOffset.y() + m_marqueeRect.y() * m_zoomLevel,
                              m_marqueeRect.width() * m_zoomLevel,
                              m_marqueeRect.height() * m_zoomLevel);
        QRectF border = viewRect.adjusted(-0.5, -0.5, -0.5, -0.5);
        QPen light(Qt::white, 1, Qt::SolidLine);
        light.setDashPattern({4, 4});
        light.setDashOffset(m_antsOffset);
        painter.setPen(light);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(border);

        QPen dark(QColor(0, 0, 0, 220), 1, Qt::SolidLine);
        dark.setDashPattern({4, 4});
        dark.setDashOffset(m_antsOffset + 4);
        painter.setPen(dark);
        painter.drawRect(border);

        if (m_marqueeInverted) {
            const QRectF docBorder(m_viewOffset.x() - 0.5, m_viewOffset.y() - 0.5,
                                   m_documentSize.width() * m_zoomLevel, m_documentSize.height() * m_zoomLevel);
            painter.setPen(light);
            painter.drawRect(docBorder);
            painter.setPen(dark);
            painter.drawRect(docBorder);
        }
    }

    if (m_showBrushCursor && !m_touchMode && m_currentTool && shouldShowBrushCursor() && rect().contains(mapFromGlobal(QCursor::pos()))) {
        const QPoint cursorPos = mapFromGlobal(QCursor::pos());
        const qreal brushSize = qMax(1.0, m_currentTool->getSize() * m_zoomLevel);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(255, 255, 255, 200), 1));
        painter.drawEllipse(cursorPos, brushSize / 2.0, brushSize / 2.0);
        painter.setPen(QPen(QColor(0, 0, 0, 170), 1, Qt::DashLine));
        painter.drawEllipse(cursorPos, brushSize / 2.0, brushSize / 2.0);
    }
}

void Canvas::mousePressEvent(QMouseEvent *event)
{
    if (m_touchActive) {
        event->ignore();
        return;
    }

    m_tabletPressure = 1.0;

    if (event->button() == Qt::MiddleButton || (event->button() == Qt::LeftButton && (event->modifiers() & Qt::ShiftModifier))) {
        m_isPanning = true;
        m_lastPanPoint = event->pos();
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    const QPoint canvasPos = viewToCanvas(event->pos());
    m_cursorPosition = canvasPos;
    m_stabilizedPoint = QPointF(canvasPos);

    if (event->button() == Qt::LeftButton && (event->modifiers() & Qt::AltModifier)) {
        m_altPicking = true;
        pickColorAt(canvasPos);
        return;
    }

    if (!pointInDocument(canvasPos)) {
        return;
    }

    if (m_currentTool && m_currentTool->getName() == tr("Select") && startItemInteraction(canvasPos)) {
        update();
        return;
    }

    if (m_currentTool) {
        m_currentTool->mousePressEvent(event, canvasPos, m_tabletPressure);
        emit modified();
    }

    update();
}

void Canvas::mouseMoveEvent(QMouseEvent *event)
{
    if (m_touchActive) {
        event->ignore();
        return;
    }

    if (m_isPanning) {
        const QPoint delta = event->pos() - m_lastPanPoint;
        m_viewOffset += delta;
        m_lastPanPoint = event->pos();
        update();
        return;
    }

    const QPoint canvasPos = viewToCanvas(event->pos());
    m_cursorPosition = canvasPos;
    emit cursorPositionChanged(canvasPos);

    if (m_altPicking) {
        pickColorAt(canvasPos);
        return;
    }

    if (m_currentTool && m_currentTool->getName() == tr("Select") && (m_isDraggingItem || m_isResizingItem)) {
        updateItemInteraction(canvasPos);
        return;
    }

    const QPoint drawPos = stabilizedPoint(canvasPos);
    if (m_currentTool && pointInDocument(drawPos)) {
        m_currentTool->mouseMoveEvent(event, drawPos, m_tabletPressure);
    }

    update();
}

void Canvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_touchActive) {
        event->ignore();
        return;
    }

    if (m_isPanning) {
        m_isPanning = false;
        setCursor(Qt::CrossCursor);
        return;
    }

    const QPoint canvasPos = viewToCanvas(event->pos());

    if (m_altPicking) {
        m_altPicking = false;
        return;
    }

    if (m_currentTool && m_currentTool->getName() == tr("Select") && (m_isDraggingItem || m_isResizingItem)) {
        updateItemInteraction(canvasPos);
        finishItemInteraction();
        return;
    }

    if (m_currentTool) {
        finishStabilizedStroke(canvasPos, event->position(), event->globalPosition(), event->modifiers(), m_tabletPressure);
        m_currentTool->mouseReleaseEvent(event, canvasPos, m_tabletPressure);
    }

    update();
}

void Canvas::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier) {
        const qreal factor = 1.0 + event->angleDelta().y() / 600.0;
        setZoomLevelAt(m_zoomLevel * factor, event->position());
        event->accept();
        return;
    }

    if (event->modifiers() & Qt::ShiftModifier) {
        m_viewOffset.rx() += event->angleDelta().y() / 2;
    } else {
        m_viewOffset.ry() += event->angleDelta().y() / 2;
        m_viewOffset.rx() += event->angleDelta().x() / 2;
    }

    update();
    event->accept();
}

void Canvas::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateViewport();
}

void Canvas::tabletEvent(QTabletEvent *event)
{
    m_tabletPressure = event->pressure();
    m_tabletTilt = QPointF(event->xTilt(), event->yTilt());

    const QPointF localPos = event->position();
    const QPoint canvasPos = viewToCanvas(localPos.toPoint());
    m_cursorPosition = canvasPos;

    if (m_currentTool && pointInDocument(canvasPos)) {
        const QPoint drawPos = event->type() == QEvent::TabletMove ? stabilizedPoint(canvasPos) : canvasPos;
        QMouseEvent mouseEvent(
            event->type() == QEvent::TabletPress ? QEvent::MouseButtonPress :
            event->type() == QEvent::TabletRelease ? QEvent::MouseButtonRelease : QEvent::MouseMove,
            localPos,
            event->globalPosition(),
            Qt::LeftButton,
            Qt::LeftButton,
            event->modifiers()
        );

        if (event->type() == QEvent::TabletPress) {
            m_stabilizedPoint = QPointF(canvasPos);
            m_currentTool->mousePressEvent(&mouseEvent, canvasPos, m_tabletPressure);
        } else if (event->type() == QEvent::TabletMove) {
            m_currentTool->mouseMoveEvent(&mouseEvent, drawPos, m_tabletPressure);
        } else if (event->type() == QEvent::TabletRelease) {
            finishStabilizedStroke(canvasPos, QPointF(localPos), event->globalPosition(), event->modifiers(), m_tabletPressure);
            m_currentTool->mouseReleaseEvent(&mouseEvent, canvasPos, m_tabletPressure);
        }
    }

    update();
    event->accept();
}

bool Canvas::event(QEvent *event)
{
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
        return handleTouchEvent(static_cast<QTouchEvent *>(event));
    case QEvent::NativeGesture:
        return handleNativeGesture(static_cast<QNativeGestureEvent *>(event));
    default:
        return QWidget::event(event);
    }
}

bool Canvas::handleTouchEvent(QTouchEvent *event)
{
    QVector<QPointF> activePoints;
    for (const QTouchEvent::TouchPoint &point : event->points()) {
        if (point.state() != Qt::TouchPointReleased) {
            activePoints.append(point.position());
        }
    }

    const bool isBegin = event->type() == QEvent::TouchBegin;
    const bool isEnd = event->type() == QEvent::TouchEnd;

    if (isBegin) {
        m_touchActive = true;
        m_altPicking = false;
    }

    if (isEnd) {
        if (m_isTouchDrawing) {
            m_isTouchDrawing = false;
            if (m_currentTool) {
                const QPointF localPos(activePoints.isEmpty() ? QPointF(m_cursorPosition) : activePoints.first());
                QMouseEvent releaseEvent(QEvent::MouseButtonRelease, localPos, mapToGlobal(localPos.toPoint()), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
                m_currentTool->mouseReleaseEvent(&releaseEvent, viewToCanvas(localPos.toPoint()), 1.0);
            }
        }

        if (activePoints.size() < 2) {
            m_isTouchNavigating = false;
        }
        if (activePoints.isEmpty()) {
            m_touchActive = false;
        }

        update();
        return true;
    }

    if (activePoints.size() >= 2) {
        if (m_isTouchDrawing) {
            finishToolStroke(m_touchLastCanvasPoint);
        }

        if (!m_isTouchNavigating) {
            beginTouchNavigation(activePoints);
        } else {
            updateTouchNavigation(activePoints);
        }
        return true;
    }

    if (activePoints.isEmpty()) {
        return true;
    }

    const QPointF localPos = activePoints.first();
    const QPoint canvasPos = viewToCanvas(localPos.toPoint());

    if (!m_isTouchDrawing && !m_isTouchNavigating) {
        if (!pointInDocument(canvasPos) || !m_currentTool) {
            return true;
        }

        m_isTouchDrawing = true;
        m_touchLastCanvasPoint = canvasPos;
        m_cursorPosition = canvasPos;
        m_stabilizedPoint = QPointF(canvasPos);

        QMouseEvent pressEvent(QEvent::MouseButtonPress, localPos, mapToGlobal(localPos.toPoint()), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        m_currentTool->mousePressEvent(&pressEvent, canvasPos, 1.0);
        emit modified();
        update();
        return true;
    }

    if (m_isTouchDrawing) {
        const QPoint drawPos = stabilizedPoint(canvasPos);
        m_touchLastCanvasPoint = drawPos;
        m_cursorPosition = canvasPos;

        QMouseEvent moveEvent(QEvent::MouseMove, localPos, mapToGlobal(localPos.toPoint()), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        m_currentTool->mouseMoveEvent(&moveEvent, drawPos, 1.0);
        emit cursorPositionChanged(canvasPos);
        update();
    }

    return true;
}

bool Canvas::handleNativeGesture(QNativeGestureEvent *event)
{
    if (event->gestureType() == Qt::ZoomNativeGesture) {
        setZoomLevelAt(m_zoomLevel * (1.0 + event->value()), event->position());
        return true;
    }

    return QWidget::event(event);
}

void Canvas::beginTouchNavigation(const QVector<QPointF> &points)
{
    m_isTouchNavigating = true;
    m_isTouchDrawing = false;
    m_touchLastCenter = (points.at(0) + points.at(1)) / 2.0;
    m_touchLastDistance = QLineF(points.at(0), points.at(1)).length();
}

void Canvas::updateTouchNavigation(const QVector<QPointF> &points)
{
    const QPointF center = (points.at(0) + points.at(1)) / 2.0;
    const qreal distance = QLineF(points.at(0), points.at(1)).length();
    const QPointF delta = center - m_touchLastCenter;

    m_viewOffset += delta.toPoint();

    if (m_touchLastDistance > 1.0 && distance > 1.0) {
        setZoomLevelAt(m_zoomLevel * (distance / m_touchLastDistance), center);
    }

    m_touchLastCenter = center;
    m_touchLastDistance = distance;
    update();
}

void Canvas::finishToolStroke(const QPoint &canvasPoint)
{
    if (!m_isTouchDrawing) {
        return;
    }

    m_isTouchDrawing = false;
    if (m_currentTool) {
        const QPoint localPos = canvasToView(canvasPoint);
        finishStabilizedStroke(canvasPoint, QPointF(localPos), QPointF(mapToGlobal(localPos)), Qt::NoModifier, 1.0);
        QMouseEvent releaseEvent(QEvent::MouseButtonRelease, QPointF(localPos), QPointF(mapToGlobal(localPos)), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        m_currentTool->mouseReleaseEvent(&releaseEvent, canvasPoint, 1.0);
    }
    update();
}

void Canvas::pickColorAt(const QPoint &canvasPoint)
{
    const QColor color = colorAt(canvasPoint);
    if (!color.isValid()) {
        return;
    }

    m_primaryColor = color;
    emit colorPicked(color);
}

QPoint Canvas::stabilizedPoint(const QPoint &raw)
{
    if (!m_currentTool || !m_currentTool->supportsStabilization()) {
        m_stabilizedPoint = QPointF(raw);
        return raw;
    }

    const qreal amount = m_currentTool->getStabilization();
    if (amount < 0.01) {
        m_stabilizedPoint = QPointF(raw);
        return raw;
    }

    const qreal factor = qBound(0.06, 1.0 - amount * 0.85, 1.0);
    QPointF next = m_stabilizedPoint + (QPointF(raw) - m_stabilizedPoint) * factor;

    const QPointF delta = QPointF(raw) - next;
    const qreal distance = qSqrt(delta.x() * delta.x() + delta.y() * delta.y());
    if (distance > 24.0) {
        next = QPointF(raw) - delta * (24.0 / distance);
    }

    m_stabilizedPoint = next;
    return next.toPoint();
}

void Canvas::finishStabilizedStroke(const QPoint &canvasPos, const QPointF &viewPos, const QPointF &globalPos, Qt::KeyboardModifiers modifiers, qreal pressure)
{
    if (!m_currentTool || !m_currentTool->supportsStabilization() || m_currentTool->getStabilization() < 0.01) {
        return;
    }
    if (!pointInDocument(canvasPos)) {
        return;
    }

    const qreal stabilization = m_currentTool->getStabilization();
    m_currentTool->setStabilization(0.0);
    QMouseEvent finishEvent(QEvent::MouseMove, viewPos, globalPos, Qt::NoButton, Qt::LeftButton, modifiers);
    m_currentTool->mouseMoveEvent(&finishEvent, canvasPos, pressure);
    m_currentTool->setStabilization(stabilization);
    m_stabilizedPoint = QPointF(canvasPos);
}

QPoint Canvas::viewToCanvas(const QPoint &viewPoint) const
{
    const qreal x = (viewPoint.x() - m_viewOffset.x()) / m_zoomLevel;
    const qreal y = (viewPoint.y() - m_viewOffset.y()) / m_zoomLevel;
    return QPoint(qFloor(x), qFloor(y));
}

QPoint Canvas::canvasToView(const QPoint &canvasPoint) const
{
    return QPoint(qRound(canvasPoint.x() * m_zoomLevel) + m_viewOffset.x(), qRound(canvasPoint.y() * m_zoomLevel) + m_viewOffset.y());
}

void Canvas::updateViewport()
{
    const QSize scaledSize = m_documentSize * m_zoomLevel;
    if (scaledSize.width() < width() && scaledSize.height() < height()) {
        m_viewOffset.setX((width() - scaledSize.width()) / 2);
        m_viewOffset.setY((height() - scaledSize.height()) / 2);
    }
}

void Canvas::drawGrid(QPainter &painter)
{
    const QSize scaledSize = m_documentSize * m_zoomLevel;
    const int scaledGrid = qRound(m_gridSize * m_zoomLevel);
    if (scaledGrid < 4) {
        return;
    }

    const QRect canvasRect(m_viewOffset, scaledSize);
    painter.save();
    painter.setClipRect(canvasRect);
    painter.setPen(QPen(QColor(120, 130, 150, 90), 1));

    for (int x = 0; x < scaledSize.width(); x += scaledGrid) {
        painter.drawLine(m_viewOffset.x() + x, canvasRect.top(), m_viewOffset.x() + x, canvasRect.bottom());
    }
    for (int y = 0; y < scaledSize.height(); y += scaledGrid) {
        painter.drawLine(canvasRect.left(), m_viewOffset.y() + y, canvasRect.right(), m_viewOffset.y() + y);
    }

    painter.restore();
}

void Canvas::drawRulers(QPainter &painter)
{
    const int rulerSize = 24;
    const QColor rulerColor = ThemeManager::instance()->surfaceColor();
    const QColor lineColor = ThemeManager::instance()->textSecondaryColor();

    painter.save();
    painter.fillRect(0, 0, width(), rulerSize, rulerColor);
    painter.fillRect(0, 0, rulerSize, height(), rulerColor);
    painter.setPen(lineColor);

    for (int x = 0; x <= m_documentSize.width(); x += 25) {
        const int viewX = canvasToView(QPoint(x, 0)).x();
        if (viewX < rulerSize || viewX > width()) {
            continue;
        }
        const bool major = (x % 100) == 0;
        painter.drawLine(viewX, major ? rulerSize : rulerSize - 8, viewX, rulerSize);
        if (major) {
            painter.drawText(viewX + 2, 14, QString::number(x));
        }
    }

    for (int y = 0; y <= m_documentSize.height(); y += 25) {
        const int viewY = canvasToView(QPoint(0, y)).y();
        if (viewY < rulerSize || viewY > height()) {
            continue;
        }
        const bool major = (y % 100) == 0;
        painter.drawLine(major ? rulerSize : rulerSize - 8, viewY, rulerSize, viewY);
        if (major && y > 0) {
            painter.drawText(2, viewY - 2, QString::number(y));
        }
    }

    painter.restore();
}

void Canvas::drawSymmetryGuides(QPainter &painter, const QRect &canvasRect)
{
    painter.save();
    painter.setClipRect(canvasRect);
    QPen pen(ThemeManager::instance()->accentColor(), 1.4, Qt::DashLine);
    pen.setDashPattern({4, 4});
    painter.setPen(pen);

    if (m_symmetryMode == SymmetryVertical || m_symmetryMode == SymmetryBoth) {
        const int x = canvasRect.left() + qRound(canvasRect.width() / 2.0);
        painter.drawLine(x, canvasRect.top(), x, canvasRect.bottom());
    }

    if (m_symmetryMode == SymmetryHorizontal || m_symmetryMode == SymmetryBoth) {
        const int y = canvasRect.top() + qRound(canvasRect.height() / 2.0);
        painter.drawLine(canvasRect.left(), y, canvasRect.right(), y);
    }

    painter.restore();
}

void Canvas::drawCanvasItems(QPainter &painter, bool includeSelection) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        m_items[i].paint(painter, includeSelection && i == m_selectedItemIndex);
    }
}

int Canvas::findItemAt(const QPointF &pos) const
{
    for (int i = m_items.size() - 1; i >= 0; --i) {
        if (m_items[i].hitHandle(pos) || m_items[i].hitTest(pos)) {
            return i;
        }
    }
    return -1;
}

bool Canvas::pointInDocument(const QPoint &point) const
{
    return point.x() >= 0 && point.y() >= 0 && point.x() < m_documentSize.width() && point.y() < m_documentSize.height();
}

bool Canvas::shouldShowBrushCursor() const
{
    if (!m_currentTool) {
        return false;
    }

    const QString toolName = m_currentTool->getName();
    return toolName == tr("Brush") || toolName == tr("Pen") || toolName == tr("Pencil") ||
           toolName == tr("Eraser") || toolName == tr("Spray") || toolName == tr("Calligraphy");
}

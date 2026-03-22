#include "canvas.h"
#include "canvasitem.h"
#include "layermanager.h"
#include "layer.h"
#include "commands/drawcommand.h"
#include "filters/filterbase.h"
#include "tools/tool.h"
#include "commandhistory.h"
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QTabletEvent>
#include <QPainterPath>
#include <QImageReader>
#include <QImageWriter>
#include <QTransform>
#include <cmath>

Canvas::Canvas(QWidget *parent)
    : QWidget(parent)
    , m_layerManager(nullptr)
    , m_currentTool(nullptr)
    , m_commandHistory(nullptr)
    , m_primaryColor(Qt::black)
    , m_secondaryColor(Qt::white)
    , m_documentSize(800, 600)
    , m_viewOffset(0, 0)
    , m_zoomLevel(1.0)
    , m_showGrid(false)
    , m_showRulers(false)
    , m_gridSize(20)
    , m_isPanning(false)
    , m_tabletPressure(1.0)
    , m_showBrushCursor(true)
    , m_selectedItemIndex(-1)
    , m_isDraggingItem(false)
    , m_isResizingItem(false)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_StaticContents);
    setAttribute(Qt::WA_OpaquePaintEvent);
    
    m_layerManager = new LayerManager(m_documentSize, this);
    
    m_layerManager->addLayer();
}

Canvas::~Canvas()
{
    delete m_currentTool;
}

void Canvas::newDocument(int width, int height, const QColor &backgroundColor)
{
    m_documentSize = QSize(width, height);
    m_layerManager->reset(m_documentSize);
    m_layerManager->addLayer();
    
    if (backgroundColor != Qt::transparent) {
        QImage *layerImage = m_layerManager->getCurrentLayer()->getImage();
        layerImage->fill(backgroundColor);
    }
    
    m_viewOffset = QPoint(0, 0);
    m_zoomLevel = 1.0;
    m_items.clear();
    m_selectedItemIndex = -1;
    
    updateViewport();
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
    
    m_viewOffset = QPoint(0, 0);
    m_items.clear();
    m_selectedItemIndex = -1;
    zoomToFit();
    
    update();
    emit modified();
    return true;
}

bool Canvas::saveDocument(const QString &filePath)
{
    QImage composite = getCompositeImage();
    QImageWriter writer(filePath);
    return writer.write(composite);
}

int Canvas::addTextItem(const QPoint &position, const QString &text, const QFont &font, const QColor &color, qreal opacity)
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

    m_items.append(item);
    m_selectedItemIndex = m_items.size() - 1;
    update();
    emit modified();
    return m_selectedItemIndex;
}

int Canvas::addShapeItem(const QString &shapeType, const QPoint &start, const QPoint &end, const QColor &color,
                         qreal opacity, int strokeWidth, bool filled)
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
    return m_selectedItemIndex >= 0;
}

void Canvas::clearItemSelection()
{
    m_selectedItemIndex = -1;
    m_isDraggingItem = false;
    m_isResizingItem = false;
    update();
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
            return clockwise
                ? QPointF(oldSize.height() - point.y(), point.x())
                : QPointF(point.y(), oldSize.width() - point.x());
        };
        item.setStartPoint(rotatePoint(start));
        item.setEndPoint(rotatePoint(end));
    }

    m_documentSize.transpose();
    m_layerManager->setDocumentSize(m_documentSize);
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

    const QPoint topLeft((m_documentSize.width() - image.width()) / 2,
                         (m_documentSize.height() - image.height()) / 2);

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
    if (m_currentTool) {
        delete m_currentTool;
    }
    m_currentTool = tool;
}

void Canvas::zoomIn()
{
    setZoomLevel(m_zoomLevel * 1.2);
}

void Canvas::zoomOut()
{
    setZoomLevel(m_zoomLevel / 1.2);
}

void Canvas::zoomToFit()
{
    qreal zoomX = (qreal)width() / m_documentSize.width();
    qreal zoomY = (qreal)height() / m_documentSize.height();
    setZoomLevel(qMin(zoomX, zoomY) * 0.9);
    
    QSize scaledSize = m_documentSize * m_zoomLevel;
    m_viewOffset.setX((width() - scaledSize.width()) / 2);
    m_viewOffset.setY((height() - scaledSize.height()) / 2);
    update();
}

void Canvas::zoomToActual()
{
    setZoomLevel(1.0);
}

void Canvas::setZoomLevel(qreal zoom)
{
    m_zoomLevel = qBound(0.1, zoom, 10.0);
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

void Canvas::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    
    painter.fillRect(rect(), QColor(80, 80, 80));
    
    QSize scaledSize = m_documentSize * m_zoomLevel;
    QRect canvasRect(m_viewOffset, scaledSize);
    
    int checkSize = 10;
    for (int y = 0; y < scaledSize.height(); y += checkSize) {
        for (int x = 0; x < scaledSize.width(); x += checkSize) {
            if ((x / checkSize + y / checkSize) % 2 == 0) {
                painter.fillRect(m_viewOffset.x() + x, m_viewOffset.y() + y, 
                               checkSize, checkSize, QColor(200, 200, 200));
            } else {
                painter.fillRect(m_viewOffset.x() + x, m_viewOffset.y() + y, 
                               checkSize, checkSize, Qt::white);
            }
        }
    }
    
    QImage composite = getCompositeImage();
    QImage scaled = composite.scaled(scaledSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    painter.drawImage(m_viewOffset, scaled);
    
    if (m_showGrid) {
        drawGrid(painter);
    }
    
    if (m_showRulers) {
        drawRulers(painter);
    }
    
    painter.setPen(QPen(Qt::black, 1));
    painter.drawRect(canvasRect.adjusted(0, 0, -1, -1));
    
    if (m_currentTool) {
        painter.save();
        painter.translate(m_viewOffset);
        painter.scale(m_zoomLevel, m_zoomLevel);
        drawCanvasItems(painter, true);
        m_currentTool->drawOverlay(painter);
        painter.restore();
    } else {
        painter.save();
        painter.translate(m_viewOffset);
        painter.scale(m_zoomLevel, m_zoomLevel);
        drawCanvasItems(painter, true);
        painter.restore();
    }
    
    if (m_showBrushCursor && shouldShowBrushCursor() && rect().contains(mapFromGlobal(QCursor::pos()))) {
        QPoint cursorPos = mapFromGlobal(QCursor::pos());
        int brushSize = m_currentTool->getSize() * m_zoomLevel;
        
        painter.save();
        painter.setPen(QPen(Qt::white, 1));
        painter.drawEllipse(cursorPos, brushSize / 2, brushSize / 2);
        painter.setPen(QPen(Qt::black, 1, Qt::DashLine));
        painter.drawEllipse(cursorPos, brushSize / 2, brushSize / 2);
        painter.restore();
    }
}

void Canvas::mousePressEvent(QMouseEvent *event)
{
    // Space + Left mouse button for panning
    if (event->modifiers() & Qt::ShiftModifier || event->button() == Qt::MiddleButton) {
        m_isPanning = true;
        m_lastPanPoint = event->pos();
        setCursor(Qt::ClosedHandCursor);
        return;
    }
    
    QPoint canvasPos = viewToCanvas(event->pos());
    m_cursorPosition = canvasPos;

    const bool selectionInteraction = m_currentTool && m_currentTool->getName() == tr("Select");
    if (selectionInteraction && (event->button() == Qt::LeftButton) && startItemInteraction(canvasPos)) {
        update();
        return;
    }
    
    if (m_currentTool && canvasPos.x() >= 0 && canvasPos.y() >= 0 &&
        canvasPos.x() < m_documentSize.width() && canvasPos.y() < m_documentSize.height()) {
        m_currentTool->mousePressEvent(event, canvasPos, m_tabletPressure);
        emit modified();
    }
    
    update();
}

void Canvas::mouseMoveEvent(QMouseEvent *event)
{
    if (m_isPanning) {
        QPoint delta = event->pos() - m_lastPanPoint;
        m_viewOffset += delta;
        m_lastPanPoint = event->pos();
        update();
        return;
    }
    
    QPoint canvasPos = viewToCanvas(event->pos());
    m_cursorPosition = canvasPos;
    emit cursorPositionChanged(canvasPos);

    const bool selectionInteraction = m_currentTool && m_currentTool->getName() == tr("Select");
    if (selectionInteraction && (m_isDraggingItem || m_isResizingItem)) {
        updateItemInteraction(canvasPos);
        return;
    }
    
    if (m_currentTool && canvasPos.x() >= 0 && canvasPos.y() >= 0 &&
        canvasPos.x() < m_documentSize.width() && canvasPos.y() < m_documentSize.height()) {
        m_currentTool->mouseMoveEvent(event, canvasPos, m_tabletPressure);
    }
    
    update();
}

void Canvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_isPanning) {
        m_isPanning = false;
        setCursor(Qt::ArrowCursor);
        return;
    }
    
    QPoint canvasPos = viewToCanvas(event->pos());

    const bool selectionInteraction = m_currentTool && m_currentTool->getName() == tr("Select");
    if (selectionInteraction && (m_isDraggingItem || m_isResizingItem)) {
        updateItemInteraction(canvasPos);
        finishItemInteraction();
        return;
    }
    
    if (m_currentTool) {
        m_currentTool->mouseReleaseEvent(event, canvasPos, m_tabletPressure);
    }
    
    update();
}

void Canvas::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier) {
        qreal factor = 1.0 + event->angleDelta().y() / 1200.0;
        setZoomLevel(m_zoomLevel * factor);
        event->accept();
    } else {
        event->ignore();
    }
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
    QPoint canvasPos = viewToCanvas(localPos.toPoint());
    m_cursorPosition = canvasPos;
    
    if (m_currentTool && canvasPos.x() >= 0 && canvasPos.y() >= 0 &&
        canvasPos.x() < m_documentSize.width() && canvasPos.y() < m_documentSize.height()) {

        QMouseEvent mouseEvent(
            event->type() == QEvent::TabletPress ? QEvent::MouseButtonPress :
            event->type() == QEvent::TabletRelease ? QEvent::MouseButtonRelease :
            QEvent::MouseMove,
            localPos,
            event->globalPosition(),
            Qt::LeftButton,
            Qt::LeftButton,
            event->modifiers(),
            event->pointingDevice()
        );

        if (event->type() == QEvent::TabletPress) {
            m_currentTool->mousePressEvent(&mouseEvent, canvasPos, m_tabletPressure);
        } else if (event->type() == QEvent::TabletMove) {
            m_currentTool->mouseMoveEvent(&mouseEvent, canvasPos, m_tabletPressure);
        } else if (event->type() == QEvent::TabletRelease) {
            m_currentTool->mouseReleaseEvent(&mouseEvent, canvasPos, m_tabletPressure);
        }
    }
    
    update();
    event->accept();
}

QPoint Canvas::viewToCanvas(const QPoint &viewPoint) const
{
    QPoint canvasPoint = viewPoint - m_viewOffset;
    canvasPoint.setX(canvasPoint.x() / m_zoomLevel);
    canvasPoint.setY(canvasPoint.y() / m_zoomLevel);
    return canvasPoint;
}

QPoint Canvas::canvasToView(const QPoint &canvasPoint) const
{
    QPoint viewPoint = canvasPoint * m_zoomLevel;
    viewPoint += m_viewOffset;
    return viewPoint;
}

void Canvas::updateViewport()
{
    if (m_documentSize.width() * m_zoomLevel < width() &&
        m_documentSize.height() * m_zoomLevel < height()) {
        QSize scaledSize = m_documentSize * m_zoomLevel;
        m_viewOffset.setX((width() - scaledSize.width()) / 2);
        m_viewOffset.setY((height() - scaledSize.height()) / 2);
    }
}

void Canvas::drawGrid(QPainter &painter)
{
    painter.save();
    painter.setPen(QPen(QColor(150, 150, 150, 100), 1));
    
    QSize scaledSize = m_documentSize * m_zoomLevel;
    int scaledGridSize = qMax(1, qRound(m_gridSize * m_zoomLevel));
    
    // Vertical lines
    for (int x = 0; x < scaledSize.width(); x += scaledGridSize) {
        painter.drawLine(m_viewOffset.x() + x, m_viewOffset.y(),
                        m_viewOffset.x() + x, m_viewOffset.y() + scaledSize.height());
    }
    
    // Horizontal lines
    for (int y = 0; y < scaledSize.height(); y += scaledGridSize) {
        painter.drawLine(m_viewOffset.x(), m_viewOffset.y() + y,
                        m_viewOffset.x() + scaledSize.width(), m_viewOffset.y() + y);
    }
    
    painter.restore();
}

void Canvas::drawRulers(QPainter &painter)
{
    painter.save();
    const int rulerSize = 24;
    const QColor rulerColor(240, 240, 240);
    const QColor lineColor(90, 90, 90);
    const int majorTick = 100;
    const int minorTick = 25;

    painter.fillRect(0, 0, width(), rulerSize, rulerColor);
    painter.fillRect(0, 0, rulerSize, height(), rulerColor);
    painter.fillRect(0, 0, rulerSize, rulerSize, QColor(225, 225, 225));
    painter.setPen(lineColor);

    for (int x = 0; x <= m_documentSize.width(); x += minorTick) {
        const QPoint viewPoint = canvasToView(QPoint(x, 0));
        const int viewX = viewPoint.x();
        if (viewX < rulerSize || viewX > width()) {
            continue;
        }

        const bool major = (x % majorTick) == 0;
        const int tickBottom = major ? rulerSize : rulerSize - 8;
        painter.drawLine(viewX, tickBottom, viewX, rulerSize);
        if (major) {
            painter.drawText(viewX + 2, 14, QString::number(x));
        }
    }

    for (int y = 0; y <= m_documentSize.height(); y += minorTick) {
        const QPoint viewPoint = canvasToView(QPoint(0, y));
        const int viewY = viewPoint.y();
        if (viewY < rulerSize || viewY > height()) {
            continue;
        }

        const bool major = (y % majorTick) == 0;
        const int tickRight = major ? rulerSize : rulerSize - 8;
        painter.drawLine(tickRight, viewY, rulerSize, viewY);
        if (major && y > 0) {
            painter.drawText(2, viewY - 2, QString::number(y));
        }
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

bool Canvas::shouldShowBrushCursor() const
{
    if (!m_currentTool) {
        return false;
    }

    const QString toolName = m_currentTool->getName();
    return toolName == tr("Brush")
        || toolName == tr("Pen")
        || toolName == tr("Pencil")
        || toolName == tr("Eraser")
        || toolName == tr("Spray")
        || toolName == tr("Calligraphy");
}

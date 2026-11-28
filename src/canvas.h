#ifndef CANVAS_H
#define CANVAS_H

#include "canvasitem.h"

#include <QColor>
#include <QImage>
#include <QPixmap>
#include <QPoint>
#include <QRect>
#include <QVector>
#include <QWidget>

class CommandHistory;
class FilterBase;
class LayerManager;
class QNativeGestureEvent;
class QTouchEvent;
class QVariantAnimation;
class QPainterPath;
class QRegion;
class QTimer;
class Tool;

class Canvas : public QWidget
{
    Q_OBJECT

public:
    enum SymmetryMode {
        SymmetryOff,
        SymmetryVertical,
        SymmetryHorizontal,
        SymmetryBoth
    };

    enum BackgroundMode {
        TransparentBackground,
        WhiteBackground,
        BlackBackground
    };

    explicit Canvas(QWidget *parent = nullptr);
    ~Canvas() override;

    void newDocument(int width, int height, const QColor &backgroundColor = Qt::white);
    bool loadDocument(const QString &filePath);
    bool saveDocument(const QString &filePath);
    bool resizeDocument(const QSize &newSize, const QColor &fillColor = Qt::transparent);
    bool cropDocument(const QRect &cropRect);
    bool rotateDocument90(bool clockwise = true);
    bool flipDocument(bool horizontal, bool vertical);
    bool applyFilterToCurrentLayer(FilterBase &filter);
    bool clearCurrentLayer();
    bool pasteImage(const QImage &image);
    bool placeImage(const QImage &image);

    int addTextItem(const QPoint &position, const QString &text, const QFont &font, const QColor &color, qreal opacity, Qt::Alignment alignment = Qt::AlignLeft);
    int addShapeItem(const QString &shapeType, const QPoint &start, const QPoint &end, const QColor &color, qreal opacity, int strokeWidth, bool filled);
    bool selectItemAt(const QPoint &pos);
    void clearItemSelection();
    bool startItemInteraction(const QPoint &pos);
    void updateItemInteraction(const QPoint &pos);
    void finishItemInteraction();
    bool hasSelectedItem() const;
    bool editSelectedText(const QString &text, const QFont &font);
    bool updateSelectedShape(bool filled, int strokeWidth);
    bool updateSelectedTextFont(const QFont &font);
    bool hasSelectedText() const;
    QFont selectedTextFont() const;
    Qt::Alignment selectedTextAlignment() const;
    qreal selectedTextOpacity() const;
    QPointF selectedItemPosition() const;
    bool moveSelectedItemTo(const QPointF &position);
    bool updateSelectedTextAlignment(Qt::Alignment alignment);
    bool updateSelectedTextOpacity(qreal opacity);
    QString selectedText() const;

    LayerManager *getLayerManager() const { return m_layerManager; }

    void setCurrentTool(Tool *tool);
    Tool *getCurrentTool() const { return m_currentTool; }

    void setCommandHistory(CommandHistory *history) { m_commandHistory = history; }
    CommandHistory *getCommandHistory() const { return m_commandHistory; }

    void setPrimaryColor(const QColor &color) { m_primaryColor = color; }
    void setSecondaryColor(const QColor &color) { m_secondaryColor = color; }
    QColor getPrimaryColor() const { return m_primaryColor; }
    QColor getSecondaryColor() const { return m_secondaryColor; }
    QColor colorAt(const QPoint &canvasPoint) const;
    void pickColor(const QPoint &canvasPoint) { pickColorAt(canvasPoint); }

    void zoomIn();
    void zoomOut();
    void zoomToFit();
    void zoomToActual();
    void setZoomLevel(qreal zoom);
    void setZoomLevelAt(qreal zoom, const QPointF &anchor);
    qreal getZoomLevel() const { return m_zoomLevel; }

    void setBackgroundMode(BackgroundMode mode);
    BackgroundMode backgroundMode() const { return m_backgroundMode; }

    void setGridVisible(bool visible);
    void setRulersVisible(bool visible);
    bool isGridVisible() const { return m_showGrid; }
    bool areRulersVisible() const { return m_showRulers; }

    void setSymmetryMode(SymmetryMode mode);
    SymmetryMode symmetryMode() const { return m_symmetryMode; }
    QVector<QPoint> symmetryPoints(const QPoint &point) const;
    QPoint stabilizedPoint(const QPoint &raw);
    void finishStabilizedStroke(const QPoint &canvasPos, const QPointF &viewPos, const QPointF &globalPos, Qt::KeyboardModifiers modifiers, qreal pressure);

    void setTouchMode(bool enabled);
    bool isTouchMode() const { return m_touchMode; }
    void setBrushCursorVisible(bool visible);

    void clearSelection();

    void setMarqueeSelection(const QRect &rect, bool inverted = false);
    void clearMarqueeSelection();
    void selectAllMarquee();
    void invertMarqueeSelection();
    bool hasMarqueeSelection() const { return m_hasMarquee; }
    QRect marqueeSelectionRect() const { return m_marqueeRect; }
    bool isMarqueeInverted() const { return m_marqueeInverted; }
    QPainterPath marqueePath() const;
    QRegion marqueeUpdateRegion() const;
    void clipPainterToMarquee(QPainter &painter) const;
    bool isPointSelected(const QPoint &point) const;

    QSize getDocumentSize() const { return m_documentSize; }
    QPoint getCursorPosition() const { return m_cursorPosition; }
    QImage getCompositeImage() const;

signals:
    void modified();
    void cursorPositionChanged(const QPoint &pos);
    void zoomChanged(qreal zoom);
    void colorPicked(const QColor &color);
    void marqueeSelectionChanged();
    void itemSelectionChanged();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void tabletEvent(QTabletEvent *event) override;
    bool event(QEvent *event) override;

private:
    QPoint viewToCanvas(const QPoint &viewPoint) const;
    QPoint canvasToView(const QPoint &canvasPoint) const;
    void updateViewport();
    void drawGrid(QPainter &painter);
    void drawRulers(QPainter &painter);
    void drawCanvasItems(QPainter &painter, bool includeSelection = true) const;
    void drawSymmetryGuides(QPainter &painter, const QRect &canvasRect);
    void animateView(qreal targetZoom, const QPoint &targetOffset, int duration = 180);
    QPoint zoomTargetOffset(qreal targetZoom, const QPointF &anchor) const;
    int findItemAt(const QPointF &pos) const;
    bool shouldShowBrushCursor() const;
    bool pointInDocument(const QPoint &point) const;
    bool handleTouchEvent(QTouchEvent *event);
    bool handleNativeGesture(QNativeGestureEvent *event);
    void beginTouchNavigation(const QVector<QPointF> &points);
    void updateTouchNavigation(const QVector<QPointF> &points);
    void finishToolStroke(const QPoint &canvasPoint);
    void pickColorAt(const QPoint &canvasPoint);
    void rebuildCheckerTile();

    LayerManager *m_layerManager;
    Tool *m_currentTool;
    CommandHistory *m_commandHistory;

    QColor m_primaryColor;
    QColor m_secondaryColor;

    QSize m_documentSize;
    QPoint m_viewOffset;
    QPointF m_stabilizedPoint;
    qreal m_zoomLevel;

    bool m_showGrid;
    bool m_showRulers;
    int m_gridSize;

    QPoint m_cursorPosition;
    QPoint m_lastPanPoint;
    bool m_isPanning;

    qreal m_tabletPressure;
    QPointF m_tabletTilt;

    bool m_showBrushCursor;
    bool m_touchMode;
    bool m_touchActive;
    bool m_isTouchDrawing;
    bool m_isTouchNavigating;
    bool m_altPicking;
    QPoint m_touchLastCanvasPoint;
    QPointF m_touchLastCenter;
    qreal m_touchLastDistance;

    SymmetryMode m_symmetryMode;
    BackgroundMode m_backgroundMode;
    QPixmap m_checkerTile;
    QVariantAnimation *m_viewAnimation;
    QRect m_marqueeRect;
    bool m_hasMarquee;
    bool m_marqueeInverted;
    QTimer *m_antsTimer;
    int m_antsOffset;

    QVector<CanvasItem> m_items;
    int m_selectedItemIndex;
    bool m_isDraggingItem;
    bool m_isResizingItem;
    QPointF m_lastItemPoint;
};

#endif

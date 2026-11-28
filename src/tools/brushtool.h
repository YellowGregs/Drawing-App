#ifndef BRUSHTOOL_H
#define BRUSHTOOL_H

#include "tool.h"
#include <QImage>

class BrushTool : public Tool
{
    Q_OBJECT

public:
    enum StrokeStyle {
        SoftRound,
        Square,
        Marker,
        HardRound,
        Airbrush,
        Chisel,
        Chalk,
        Watercolor,
        Ink,
        Bristle
    };

    explicit BrushTool(Canvas *canvas, QObject *parent = nullptr);
    ~BrushTool();

    void mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    void mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    void mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    void drawOverlay(QPainter &painter) override;

    QString getName() const override { return tr("Brush"); }
    bool supportsStabilization() const override { return true; }

    void setStrokeStyle(StrokeStyle style);
    StrokeStyle strokeStyle() const { return m_strokeStyle; }

private:
    void drawDab(const QPointF &pos, qreal pressure);
    void drawStroke(const QPointF &from, const QPointF &to, qreal pressureFrom, qreal pressureTo);
    void ensureDab();
    QImage buildDab() const;
    qreal strokeOpacity() const;

    QImage m_brushDab;
    QImage m_strokeBuffer;
    QImage m_beforeImage;
    StrokeStyle m_strokeStyle;
    StrokeStyle m_dabStyle;
    QColor m_dabColor;
    int m_dabBase;
    qreal m_dabHardness;
    qreal m_lastPressure;
};

#endif // BRUSHTOOL_H

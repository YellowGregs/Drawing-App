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
        Marker
    };

    explicit BrushTool(Canvas *canvas, QObject *parent = nullptr);
    ~BrushTool();

    void mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    void mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    void mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    void drawOverlay(QPainter &painter) override;
    
    QString getName() const override { return tr("Brush"); }

    void setStrokeStyle(StrokeStyle style);
    StrokeStyle strokeStyle() const { return m_strokeStyle; }

private:
    void drawDab(const QPoint &pos, qreal pressure);
    void drawStroke(const QPoint &from, const QPoint &to, qreal pressure);
    QImage createBrushDab(int size, qreal hardness) const;
    
    QImage m_brushDab;
    QImage m_strokeBuffer;
    QImage m_beforeImage;  // For undo
    StrokeStyle m_strokeStyle;
};

#endif // BRUSHTOOL_H

#ifndef MARQUEETOOL_H
#define MARQUEETOOL_H

#include "tool.h"
#include <QRect>

class MarqueeTool : public Tool
{
    Q_OBJECT

public:
    explicit MarqueeTool(Canvas *canvas, QObject *parent = nullptr);

    void mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    void mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    void mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    void drawOverlay(QPainter &painter) override;

    QString getName() const override { return tr("Marquee"); }

private:
    QPoint m_startPoint;
    QPoint m_currentPoint;
    bool m_dragging;
};

#endif

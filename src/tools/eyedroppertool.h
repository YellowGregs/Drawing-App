#ifndef EYEDROPPERTOOL_H
#define EYEDROPPERTOOL_H

#include "tool.h"

class EyedropperTool : public Tool
{
    Q_OBJECT

public:
    explicit EyedropperTool(Canvas *canvas, QObject *parent = nullptr);

    void mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    void mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    void mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;

    QString getName() const override { return tr("Eyedropper"); }
};

#endif

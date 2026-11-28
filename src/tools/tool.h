#ifndef TOOL_H
#define TOOL_H

#include <QObject>
#include <QMouseEvent>
#include <QPainter>
#include <QColor>
#include <QIcon>

class Canvas;

class Tool : public QObject
{
    Q_OBJECT

public:
    explicit Tool(Canvas *canvas, QObject *parent = nullptr);
    virtual ~Tool();

    virtual void mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) = 0;
    virtual void mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) = 0;
    virtual void mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) = 0;
    
    virtual void drawOverlay(QPainter &painter);
    
    virtual QString getName() const = 0;
    virtual QIcon getIcon() const { return QIcon(); }
    
    void setSize(int size);
    int getSize() const { return m_size; }
    
    void setOpacity(qreal opacity);
    qreal getOpacity() const { return m_opacity; }
    
    void setHardness(qreal hardness);
    qreal getHardness() const { return m_hardness; }
    
    void setSpacing(qreal spacing);
    qreal getSpacing() const { return m_spacing; }

    void setStabilization(qreal stabilization);
    qreal getStabilization() const { return m_stabilization; }
    virtual bool supportsStabilization() const { return false; }

signals:
    void propertyChanged();

protected:
    Canvas *m_canvas;
    int m_size;
    qreal m_opacity;
    qreal m_hardness;
    qreal m_spacing;
    qreal m_stabilization;
    bool m_isDrawing;
    QPoint m_lastPoint;
};

#endif // TOOL_H

#ifndef BRUSHPREVIEW_H
#define BRUSHPREVIEW_H

#include <QColor>
#include <QWidget>

class BrushPreview : public QWidget
{
    Q_OBJECT

public:
    explicit BrushPreview(QWidget *parent = nullptr);

    void setSize(int size);
    void setHardness(qreal hardness);
    void setColor(const QColor &color);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_size;
    qreal m_hardness;
    QColor m_color;
};

#endif

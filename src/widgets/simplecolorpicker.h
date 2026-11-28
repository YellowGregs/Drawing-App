#ifndef SIMPLECOLORPICKER_H
#define SIMPLECOLORPICKER_H

#include <QColor>
#include <QWidget>

class QSlider;
class QSpinBox;

class SimpleColorPicker : public QWidget
{
    Q_OBJECT

public:
    explicit SimpleColorPicker(QWidget *parent = nullptr);

    QColor getColor() const { return m_color; }
    void setColor(const QColor &color);

signals:
    void colorChanged(const QColor &color);

private slots:
    void onChannelChanged();

private:
    QColor m_color;
    QSlider *m_redSlider;
    QSlider *m_greenSlider;
    QSlider *m_blueSlider;
    QSpinBox *m_redSpin;
    QSpinBox *m_greenSpin;
    QSpinBox *m_blueSpin;
    bool m_updating = false;
};

#endif

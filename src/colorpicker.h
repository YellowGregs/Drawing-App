#ifndef COLORPICKER_H
#define COLORPICKER_H

#include <QColor>
#include <QVector>
#include <QWidget>

class ColorPalette;
class QFrame;
class QLabel;
class QVBoxLayout;
class SimpleColorPicker;

class ColorPicker : public QWidget
{
    Q_OBJECT

public:
    explicit ColorPicker(QWidget *parent = nullptr);

    QColor getColor() const { return m_currentColor; }
    void setColor(const QColor &color);

signals:
    void colorChanged(const QColor &color);

private slots:
    void onColorChanged(const QColor &color);

private:
    void addRecentColor(const QColor &color);
    void rebuildRecentColors();
    void updateColorSummary();

    QColor m_currentColor;
    QVector<QColor> m_recentColors;
    SimpleColorPicker *m_simplePicker;
    ColorPalette *m_colorPalette;
    QFrame *m_swatch;
    QLabel *m_hexLabel;
    QLabel *m_recentLabel;
    QWidget *m_recentContainer;
    QVBoxLayout *m_recentLayout;
};

#endif

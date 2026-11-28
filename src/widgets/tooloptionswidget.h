#ifndef TOOLOPTIONSWIDGET_H
#define TOOLOPTIONSWIDGET_H

#include <QWidget>
#include <QScopedPointer>

class Tool;
class QSlider;
class QSpinBox;
class QCheckBox;
class QComboBox;
class QFontComboBox;
class QDoubleSpinBox;
class BrushPreview;
class QLabel;
class Canvas;

class ToolOptionsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ToolOptionsWidget(QWidget *parent = nullptr);
    ~ToolOptionsWidget();

    void setCanvas(Canvas *canvas);
    void setTool(Tool *tool);
    void refresh();

private slots:
    // Brush properties
    void onSizeChanged(int value);
    void onOpacityChanged(int value);
    void onHardnessChanged(int value);
    void onSpacingChanged(int value);
    void onStabilizationChanged(int value);

    // Shape properties
    void onFillToggled(bool checked);
    void onStrokeToggled(bool checked);
    void onFillColorChanged();
    void onStrokeWidthChanged(int value);
    void onAntiAliasToggled(bool checked);

    // Selection properties
    void onSelectionModeChanged(int index);
    void onFeatherRadiusChanged(int value);

    // Text properties
    void onFontSizeChanged(int value);
    void onFontFamilyChanged(const QString &family);
    void onTextBoldToggled(bool checked);
    void onTextItalicToggled(bool checked);
    void onTextPositionChanged();
    void onTextAlignmentChanged(int index);
    void onTextOpacityChanged(int value);

private:
    void setupUI();
    void createBrushSection();
    void createShapeSection();
    void createSelectionSection();
    void createTextSection();
    void updateFromTool();
    void updateVisibility();

    Tool *m_currentTool;
    Canvas *m_canvas;

    // Brush section
    QWidget *m_brushSection;
    QSpinBox *m_sizeSpinBox;
    QSlider *m_sizeSlider;
    QSlider *m_opacitySlider;
    QLabel *m_opacityLabel;
    QSlider *m_hardnessSlider;
    QLabel *m_hardnessLabel;
    QSlider *m_spacingSlider;
    QLabel *m_spacingLabel;
    QSlider *m_stabilizerSlider;
    QLabel *m_stabilizerLabel;
    QComboBox *m_brushStyleCombo;
    BrushPreview *m_brushPreview;

    // Shape section
    QWidget *m_shapeSection;
    QCheckBox *m_fillCheckBox;
    QCheckBox *m_strokeCheckBox;
    QSpinBox *m_strokeWidthSpinBox;
    QCheckBox *m_antiAliasCheckBox;

    // Selection section
    QWidget *m_selectionSection;
    QComboBox *m_selectionModeCombo;
    QSlider *m_featherSlider;
    QLabel *m_featherLabel;

    // Text section
    QWidget *m_textSection;
    QSpinBox *m_fontSizeSpinBox;
    QFontComboBox *m_fontFamilyCombo;
    QCheckBox *m_boldCheckBox;
    QCheckBox *m_italicCheckBox;
    QSpinBox *m_textXSpinBox;
    QSpinBox *m_textYSpinBox;
    QComboBox *m_textAlignCombo;
    QSlider *m_textOpacitySlider;
    QLabel *m_textOpacityLabel;

    // Layout helper
    QWidget* createSection(const QString &title);
    void addSeparator();
};

#endif // TOOLOPTIONSWIDGET_H

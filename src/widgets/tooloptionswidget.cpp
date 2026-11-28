#include "tooloptionswidget.h"
#include "../canvas.h"
#include "../tools/brushtool.h"
#include "../tools/texttool.h"
#include "../tools/rectangletool.h"
#include "../tools/ellipsetool.h"
#include "../tools/linetool.h"
#include "../tools/tool.h"
#include "../thememanager.h"
#include "brushpreview.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QSlider>
#include <QSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QFontComboBox>
#include <QPushButton>
#include <QColorDialog>
#include <QFontDatabase>
#include <QStyle>

ToolOptionsWidget::ToolOptionsWidget(QWidget *parent)
    : QWidget(parent)
    , m_currentTool(nullptr)
    , m_canvas(nullptr)
{
    setupUI();
}

ToolOptionsWidget::~ToolOptionsWidget() = default;

void ToolOptionsWidget::setupUI()
{
    setObjectName("toolOptionsWidget");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 10, 12, 12);
    mainLayout->setSpacing(10);

    QWidget *contentWidget = new QWidget(this);
    QVBoxLayout *contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);

    createBrushSection();
    createShapeSection();
    createSelectionSection();
    createTextSection();

    contentLayout->addWidget(m_brushSection);
    contentLayout->addWidget(m_shapeSection);
    contentLayout->addWidget(m_selectionSection);
    contentLayout->addWidget(m_textSection);
    contentLayout->addStretch();

    mainLayout->addWidget(contentWidget);
    updateVisibility();
}

void ToolOptionsWidget::createBrushSection()
{
    m_brushSection = createSection(tr("Brush"));
    QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(m_brushSection->layout());

    // Size
    QHBoxLayout *sizeLayout = new QHBoxLayout();
    sizeLayout->addWidget(new QLabel(tr("Size:"), this));
    m_sizeSpinBox = new QSpinBox(this);
    m_sizeSpinBox->setRange(1, 1000);
    m_sizeSpinBox->setSuffix(" px");
    m_sizeSpinBox->setFixedWidth(80);
    sizeLayout->addWidget(m_sizeSpinBox);
    layout->addLayout(sizeLayout);

    m_sizeSlider = new QSlider(Qt::Horizontal, this);
    m_sizeSlider->setRange(1, 500);
    layout->addWidget(m_sizeSlider);

    connect(m_sizeSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &ToolOptionsWidget::onSizeChanged);
    connect(m_sizeSlider, &QSlider::valueChanged,
            m_sizeSpinBox, &QSpinBox::setValue);
    connect(m_sizeSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            m_sizeSlider, &QSlider::setValue);


    // Opacity
    QHBoxLayout *opacityLayout = new QHBoxLayout();
    opacityLayout->addWidget(new QLabel(tr("Opacity:"), this));
    m_opacityLabel = new QLabel("100%", this);
    m_opacityLabel->setAlignment(Qt::AlignRight);
    opacityLayout->addWidget(m_opacityLabel);
    layout->addLayout(opacityLayout);

    m_opacitySlider = new QSlider(Qt::Horizontal, this);
    m_opacitySlider->setRange(0, 100);
    m_opacitySlider->setValue(100);
    layout->addWidget(m_opacitySlider);

    connect(m_opacitySlider, &QSlider::valueChanged, this, [this](int val) {
        m_opacityLabel->setText(QString("%1%").arg(val));
        onOpacityChanged(val);
    });


    // Hardness
    QHBoxLayout *hardnessLayout = new QHBoxLayout();
    hardnessLayout->addWidget(new QLabel(tr("Hardness:"), this));
    m_hardnessLabel = new QLabel("100%", this);
    m_hardnessLabel->setAlignment(Qt::AlignRight);
    hardnessLayout->addWidget(m_hardnessLabel);
    layout->addLayout(hardnessLayout);

    m_hardnessSlider = new QSlider(Qt::Horizontal, this);
    m_hardnessSlider->setRange(0, 100);
    m_hardnessSlider->setValue(100);
    layout->addWidget(m_hardnessSlider);

    connect(m_hardnessSlider, &QSlider::valueChanged, this, [this](int val) {
        m_hardnessLabel->setText(QString("%1%").arg(val));
        onHardnessChanged(val);
    });


    // Spacing
    QHBoxLayout *spacingLayout = new QHBoxLayout();
    spacingLayout->addWidget(new QLabel(tr("Spacing:"), this));
    m_spacingLabel = new QLabel("25%", this);
    m_spacingLabel->setAlignment(Qt::AlignRight);
    spacingLayout->addWidget(m_spacingLabel);
    layout->addLayout(spacingLayout);

    m_spacingSlider = new QSlider(Qt::Horizontal, this);
    m_spacingSlider->setRange(1, 200);
    m_spacingSlider->setValue(25);
    layout->addWidget(m_spacingSlider);

    connect(m_spacingSlider, &QSlider::valueChanged, this, [this](int val) {
        m_spacingLabel->setText(QString("%1%").arg(val));
        onSpacingChanged(val);
    });

    QHBoxLayout *stabilizerLayout = new QHBoxLayout();
    stabilizerLayout->addWidget(new QLabel(tr("Stabilizer:"), this));
    m_stabilizerLabel = new QLabel("0%", this);
    m_stabilizerLabel->setAlignment(Qt::AlignRight);
    stabilizerLayout->addWidget(m_stabilizerLabel);
    layout->addLayout(stabilizerLayout);

    m_stabilizerSlider = new QSlider(Qt::Horizontal, this);
    m_stabilizerSlider->setRange(0, 100);
    m_stabilizerSlider->setValue(0);
    m_stabilizerSlider->setToolTip(tr("Smooths strokes; higher values trail the cursor"));
    layout->addWidget(m_stabilizerSlider);

    connect(m_stabilizerSlider, &QSlider::valueChanged, this, [this](int val) {
        m_stabilizerLabel->setText(QString("%1%").arg(val));
        onStabilizationChanged(val);
    });


    QHBoxLayout *styleLayout = new QHBoxLayout();
    styleLayout->addWidget(new QLabel(tr("Stroke:"), this));
    m_brushStyleCombo = new QComboBox(this);
    m_brushStyleCombo->addItem(tr("Soft Round"), BrushTool::SoftRound);
    m_brushStyleCombo->addItem(tr("Hard Round"), BrushTool::HardRound);
    m_brushStyleCombo->addItem(tr("Airbrush"), BrushTool::Airbrush);
    m_brushStyleCombo->addItem(tr("Watercolor"), BrushTool::Watercolor);
    m_brushStyleCombo->addItem(tr("Ink"), BrushTool::Ink);
    m_brushStyleCombo->addItem(tr("Square"), BrushTool::Square);
    m_brushStyleCombo->addItem(tr("Marker"), BrushTool::Marker);
    m_brushStyleCombo->addItem(tr("Chisel"), BrushTool::Chisel);
    m_brushStyleCombo->addItem(tr("Chalk"), BrushTool::Chalk);
    m_brushStyleCombo->addItem(tr("Bristle"), BrushTool::Bristle);
    styleLayout->addWidget(m_brushStyleCombo);
    layout->addLayout(styleLayout);

    connect(m_brushStyleCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        if (BrushTool *brushTool = qobject_cast<BrushTool*>(m_currentTool)) {
            brushTool->setStrokeStyle(static_cast<BrushTool::StrokeStyle>(m_brushStyleCombo->currentData().toInt()));
            m_brushPreview->update();
        }
    });


    // Brush preview
    m_brushPreview = new BrushPreview(this);
    m_brushPreview->setFixedHeight(56);
    layout->addWidget(m_brushPreview);
}

void ToolOptionsWidget::createShapeSection()
{
    m_shapeSection = createSection(tr("Shape"));
    QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(m_shapeSection->layout());

    // Fill and stroke options
    m_fillCheckBox = new QCheckBox(tr("Fill"), this);
    m_fillCheckBox->setChecked(true);
    layout->addWidget(m_fillCheckBox);

    m_strokeCheckBox = new QCheckBox(tr("Stroke"), this);
    m_strokeCheckBox->setChecked(true);
    layout->addWidget(m_strokeCheckBox);

    QHBoxLayout *strokeWidthLayout = new QHBoxLayout();
    strokeWidthLayout->addWidget(new QLabel(tr("Stroke Width:"), this));
    m_strokeWidthSpinBox = new QSpinBox(this);
    m_strokeWidthSpinBox->setRange(1, 100);
    m_strokeWidthSpinBox->setValue(2);
    m_strokeWidthSpinBox->setSuffix(" px");
    strokeWidthLayout->addWidget(m_strokeWidthSpinBox);
    layout->addLayout(strokeWidthLayout);

    m_antiAliasCheckBox = new QCheckBox(tr("Anti-aliasing"), this);
    m_antiAliasCheckBox->setChecked(true);
    layout->addWidget(m_antiAliasCheckBox);

    connect(m_fillCheckBox, &QCheckBox::toggled, this, &ToolOptionsWidget::onFillToggled);
    connect(m_strokeCheckBox, &QCheckBox::toggled, this, &ToolOptionsWidget::onStrokeToggled);
    connect(m_strokeWidthSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &ToolOptionsWidget::onStrokeWidthChanged);
    connect(m_antiAliasCheckBox, &QCheckBox::toggled, this, &ToolOptionsWidget::onAntiAliasToggled);
}

void ToolOptionsWidget::createSelectionSection()
{
    m_selectionSection = createSection(tr("Selection"));
    QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(m_selectionSection->layout());

    // Selection mode
    QHBoxLayout *modeLayout = new QHBoxLayout();
    modeLayout->addWidget(new QLabel(tr("Mode:"), this));
    m_selectionModeCombo = new QComboBox(this);
    m_selectionModeCombo->addItem(tr("Replace"));
    m_selectionModeCombo->addItem(tr("Add"));
    m_selectionModeCombo->addItem(tr("Subtract"));
    m_selectionModeCombo->addItem(tr("Intersect"));
    modeLayout->addWidget(m_selectionModeCombo);
    layout->addLayout(modeLayout);

    // Feather
    QHBoxLayout *featherLayout = new QHBoxLayout();
    featherLayout->addWidget(new QLabel(tr("Feather:"), this));
    m_featherLabel = new QLabel("0 px", this);
    m_featherLabel->setAlignment(Qt::AlignRight);
    featherLayout->addWidget(m_featherLabel);
    layout->addLayout(featherLayout);

    m_featherSlider = new QSlider(Qt::Horizontal, this);
    m_featherSlider->setRange(0, 100);
    layout->addWidget(m_featherSlider);

    connect(m_selectionModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ToolOptionsWidget::onSelectionModeChanged);
    connect(m_featherSlider, &QSlider::valueChanged, this, [this](int val) {
        m_featherLabel->setText(QString("%1 px").arg(val));
        onFeatherRadiusChanged(val);
    });
}

void ToolOptionsWidget::createTextSection()
{
    m_textSection = createSection(tr("Text"));
    QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(m_textSection->layout());

    // Font family
    QHBoxLayout *fontLayout = new QHBoxLayout();
    fontLayout->addWidget(new QLabel(tr("Font:"), this));
    m_fontFamilyCombo = new QFontComboBox(this);
    fontLayout->addWidget(m_fontFamilyCombo);
    layout->addLayout(fontLayout);

    // Font size
    QHBoxLayout *sizeLayout = new QHBoxLayout();
    sizeLayout->addWidget(new QLabel(tr("Size:"), this));
    m_fontSizeSpinBox = new QSpinBox(this);
    m_fontSizeSpinBox->setRange(6, 288);
    m_fontSizeSpinBox->setValue(24);
    m_fontSizeSpinBox->setSuffix(" pt");
    sizeLayout->addWidget(m_fontSizeSpinBox);
    layout->addLayout(sizeLayout);

    // Style
    QHBoxLayout *styleLayout = new QHBoxLayout();
    m_boldCheckBox = new QCheckBox(tr("Bold"), this);
    m_italicCheckBox = new QCheckBox(tr("Italic"), this);
    styleLayout->addWidget(m_boldCheckBox);
    styleLayout->addWidget(m_italicCheckBox);
    styleLayout->addStretch();
    layout->addLayout(styleLayout);

    // Position
    QHBoxLayout *positionLayout = new QHBoxLayout();
    positionLayout->addWidget(new QLabel(tr("X:"), this));
    m_textXSpinBox = new QSpinBox(this);
    m_textXSpinBox->setRange(-20000, 20000);
    m_textXSpinBox->setEnabled(false);
    positionLayout->addWidget(m_textXSpinBox);
    positionLayout->addWidget(new QLabel(tr("Y:"), this));
    m_textYSpinBox = new QSpinBox(this);
    m_textYSpinBox->setRange(-20000, 20000);
    m_textYSpinBox->setEnabled(false);
    positionLayout->addWidget(m_textYSpinBox);
    layout->addLayout(positionLayout);

    // Alignment
    QHBoxLayout *alignLayout = new QHBoxLayout();
    alignLayout->addWidget(new QLabel(tr("Align:"), this));
    m_textAlignCombo = new QComboBox(this);
    m_textAlignCombo->addItem(tr("Left"), int(Qt::AlignLeft));
    m_textAlignCombo->addItem(tr("Center"), int(Qt::AlignHCenter));
    m_textAlignCombo->addItem(tr("Right"), int(Qt::AlignRight));
    alignLayout->addWidget(m_textAlignCombo);
    layout->addLayout(alignLayout);

    // Opacity
    QHBoxLayout *opacityLayout = new QHBoxLayout();
    opacityLayout->addWidget(new QLabel(tr("Opacity:"), this));
    m_textOpacitySlider = new QSlider(Qt::Horizontal, this);
    m_textOpacitySlider->setRange(0, 100);
    m_textOpacitySlider->setValue(100);
    opacityLayout->addWidget(m_textOpacitySlider);
    m_textOpacityLabel = new QLabel(tr("100%"), this);
    opacityLayout->addWidget(m_textOpacityLabel);
    layout->addLayout(opacityLayout);

    connect(m_fontFamilyCombo, &QFontComboBox::currentFontChanged, this, [this](const QFont &font) {
        onFontFamilyChanged(font.family());
    });
    connect(m_fontSizeSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &ToolOptionsWidget::onFontSizeChanged);
    connect(m_boldCheckBox, &QCheckBox::toggled, this, &ToolOptionsWidget::onTextBoldToggled);
    connect(m_italicCheckBox, &QCheckBox::toggled, this, &ToolOptionsWidget::onTextItalicToggled);
    connect(m_textXSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &ToolOptionsWidget::onTextPositionChanged);
    connect(m_textYSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &ToolOptionsWidget::onTextPositionChanged);
    connect(m_textAlignCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ToolOptionsWidget::onTextAlignmentChanged);
    connect(m_textOpacitySlider, &QSlider::valueChanged, this, &ToolOptionsWidget::onTextOpacityChanged);
}

QWidget* ToolOptionsWidget::createSection(const QString &title)
{
    QGroupBox *section = new QGroupBox(title, this);
    section->setFlat(true);
    QVBoxLayout *layout = new QVBoxLayout(section);
    layout->setContentsMargins(0, 2, 0, 0);
    layout->setSpacing(8);
    return section;
}

void ToolOptionsWidget::addSeparator()
{
    if (QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(m_brushSection->layout())) {
        QFrame *line = new QFrame(this);
        line->setFrameShape(QFrame::HLine);
        line->setStyleSheet("color: " + ThemeManager::instance()->borderColor().name() + ";");
        layout->addWidget(line);
    }
}

void ToolOptionsWidget::setCanvas(Canvas *canvas)
{
    m_canvas = canvas;
    if (m_canvas) {
        connect(m_canvas, &Canvas::itemSelectionChanged, this, [this]() {
            updateVisibility();
            updateFromTool();
        });
    }
}

void ToolOptionsWidget::refresh()
{
    updateFromTool();
}

void ToolOptionsWidget::setTool(Tool *tool)
{
    if (m_currentTool) {
        disconnect(m_currentTool, nullptr, this, nullptr);
    }

    m_currentTool = tool;
    updateFromTool();
    updateVisibility();

    if (m_currentTool) {
        connect(m_currentTool, &Tool::propertyChanged, this, &ToolOptionsWidget::updateFromTool);
    }
}

void ToolOptionsWidget::updateFromTool()
{
    if (!m_currentTool) return;

    // blocks signals to prevent feedback loops
    m_sizeSpinBox->blockSignals(true);
    m_sizeSlider->blockSignals(true);
    m_opacitySlider->blockSignals(true);
    m_hardnessSlider->blockSignals(true);
    m_spacingSlider->blockSignals(true);
    m_stabilizerSlider->blockSignals(true);
    m_brushStyleCombo->blockSignals(true);
    m_fontFamilyCombo->blockSignals(true);
    m_fontSizeSpinBox->blockSignals(true);
    m_boldCheckBox->blockSignals(true);
    m_italicCheckBox->blockSignals(true);
    m_textXSpinBox->blockSignals(true);
    m_textYSpinBox->blockSignals(true);
    m_textAlignCombo->blockSignals(true);
    m_textOpacitySlider->blockSignals(true);

    m_sizeSpinBox->setValue(m_currentTool->getSize());
    m_sizeSlider->setValue(qMin(m_currentTool->getSize(), 500));
    m_opacitySlider->setValue(qRound(m_currentTool->getOpacity() * 100));
    m_hardnessSlider->setValue(qRound(m_currentTool->getHardness() * 100));
    m_spacingSlider->setValue(qRound(m_currentTool->getSpacing() * 100));
    m_stabilizerSlider->setValue(qRound(m_currentTool->getStabilization() * 100));

    m_opacityLabel->setText(QString("%1%").arg(qRound(m_currentTool->getOpacity() * 100)));
    m_hardnessLabel->setText(QString("%1%").arg(qRound(m_currentTool->getHardness() * 100)));
    m_spacingLabel->setText(QString("%1%").arg(qRound(m_currentTool->getSpacing() * 100)));
    m_stabilizerLabel->setText(QString("%1%").arg(qRound(m_currentTool->getStabilization() * 100)));

    if (BrushTool *brushTool = qobject_cast<BrushTool*>(m_currentTool)) {
        const int styleIndex = m_brushStyleCombo->findData(brushTool->strokeStyle());
        if (styleIndex >= 0) {
            m_brushStyleCombo->setCurrentIndex(styleIndex);
        }
    }

    TextTool *textTool = qobject_cast<TextTool*>(m_currentTool);
    const bool textSelected = m_canvas && m_canvas->hasSelectedText();
    QFont textFont;
    if (textSelected) {
        textFont = m_canvas->selectedTextFont();
    } else if (textTool) {
        textFont = textTool->getFont();
    }
    if (textSelected || textTool) {
        m_fontFamilyCombo->setCurrentFont(textFont);
        m_fontSizeSpinBox->setValue(textFont.pointSize() > 0 ? textFont.pointSize() : 24);
        m_boldCheckBox->setChecked(textFont.bold());
        m_italicCheckBox->setChecked(textFont.italic());
    }

    m_textXSpinBox->setEnabled(textSelected);
    m_textYSpinBox->setEnabled(textSelected);
    m_textOpacitySlider->setEnabled(textSelected || textTool != nullptr);
    m_textOpacityLabel->setEnabled(textSelected || textTool != nullptr);
    if (textSelected) {
        if (textTool) {
            textTool->setAlignment(m_canvas->selectedTextAlignment());
        }
        const QPointF position = m_canvas->selectedItemPosition();
        m_textXSpinBox->setValue(qRound(position.x()));
        m_textYSpinBox->setValue(qRound(position.y()));
        m_textOpacitySlider->setValue(qRound(m_canvas->selectedTextOpacity() * 100));
        const int alignIndex = m_textAlignCombo->findData(int(m_canvas->selectedTextAlignment()));
        m_textAlignCombo->setCurrentIndex(qMax(0, alignIndex));
    } else {
        m_textXSpinBox->setValue(0);
        m_textYSpinBox->setValue(0);
        m_textOpacitySlider->setValue(textTool ? qRound(textTool->getOpacity() * 100) : 100);
        const int alignIndex = m_textAlignCombo->findData(int(textTool ? textTool->getAlignment() : Qt::AlignLeft));
        m_textAlignCombo->setCurrentIndex(qMax(0, alignIndex));
    }
    m_textOpacityLabel->setText(QString("%1%").arg(m_textOpacitySlider->value()));

    if (RectangleTool *rectangleTool = qobject_cast<RectangleTool*>(m_currentTool)) {
        m_fillCheckBox->setChecked(rectangleTool->isFilled());
        m_strokeWidthSpinBox->setValue(rectangleTool->getSize());
    } else if (EllipseTool *ellipseTool = qobject_cast<EllipseTool*>(m_currentTool)) {
        m_fillCheckBox->setChecked(ellipseTool->isFilled());
        m_strokeWidthSpinBox->setValue(ellipseTool->getSize());
    } else if (LineTool *lineTool = qobject_cast<LineTool*>(m_currentTool)) {
        m_strokeWidthSpinBox->setValue(lineTool->getSize());
    }

    m_sizeSpinBox->blockSignals(false);
    m_sizeSlider->blockSignals(false);
    m_opacitySlider->blockSignals(false);
    m_hardnessSlider->blockSignals(false);
    m_spacingSlider->blockSignals(false);
    m_stabilizerSlider->blockSignals(false);
    m_brushStyleCombo->blockSignals(false);
    m_fontFamilyCombo->blockSignals(false);
    m_fontSizeSpinBox->blockSignals(false);
    m_boldCheckBox->blockSignals(false);
    m_italicCheckBox->blockSignals(false);
    m_textXSpinBox->blockSignals(false);
    m_textYSpinBox->blockSignals(false);
    m_textAlignCombo->blockSignals(false);
    m_textOpacitySlider->blockSignals(false);

    m_brushPreview->setSize(qMin(m_currentTool->getSize(), 46));
    m_brushPreview->setHardness(m_currentTool->getHardness());
    if (m_canvas) {
        m_brushPreview->setColor(m_canvas->getPrimaryColor());
    }
}

void ToolOptionsWidget::updateVisibility()
{
    if (!m_currentTool) {
    m_brushSection->setVisible(true);
        m_stabilizerSlider->setEnabled(false);
        m_stabilizerLabel->setEnabled(false);
        m_shapeSection->setVisible(false);
        m_selectionSection->setVisible(false);
        m_textSection->setVisible(false);
        return;
    }

    const QString toolName = m_currentTool->getName();
    const bool brushBased = toolName == tr("Brush") || toolName == tr("Pen") || toolName == tr("Pencil") ||
                            toolName == tr("Eraser") || toolName == tr("Spray") || toolName == tr("Calligraphy");

    const bool textSelected = m_canvas && m_canvas->hasSelectedText();
    m_brushSection->setVisible(brushBased && !textSelected);

    const bool canStabilize = m_currentTool && m_currentTool->supportsStabilization();
    m_stabilizerSlider->setEnabled(canStabilize);
    m_stabilizerLabel->setEnabled(canStabilize);
    m_shapeSection->setVisible(toolName == tr("Rectangle") ||
                                  toolName == tr("Ellipse") ||
                                  toolName == tr("Line") ||
                                  toolName == tr("Polygon"));
    m_selectionSection->setVisible(toolName == tr("Select") && !textSelected);
    m_textSection->setVisible(toolName == tr("Text") || textSelected);
}

void ToolOptionsWidget::onSizeChanged(int value)
{
    if (m_currentTool) {
        m_currentTool->setSize(value);
        m_brushPreview->update();
    }
}

void ToolOptionsWidget::onOpacityChanged(int value)
{
    if (m_currentTool) {
        m_currentTool->setOpacity(value / 100.0);
        m_brushPreview->update();
    }
}

void ToolOptionsWidget::onHardnessChanged(int value)
{
    if (m_currentTool) {
        m_currentTool->setHardness(value / 100.0);
        m_brushPreview->update();
    }
}

void ToolOptionsWidget::onSpacingChanged(int value)
{
    if (m_currentTool) {
        m_currentTool->setSpacing(value / 100.0);
    }
}

void ToolOptionsWidget::onStabilizationChanged(int value)
{
    if (m_currentTool) {
        m_currentTool->setStabilization(value / 100.0);
    }
}

void ToolOptionsWidget::onFillToggled(bool checked)
{
    if (RectangleTool *tool = qobject_cast<RectangleTool*>(m_currentTool)) {
        tool->setFilled(checked);
    } else if (EllipseTool *tool = qobject_cast<EllipseTool*>(m_currentTool)) {
        tool->setFilled(checked);
    }

    if (m_canvas) {
        m_canvas->updateSelectedShape(checked, m_strokeWidthSpinBox->value());
    }
}

void ToolOptionsWidget::onStrokeToggled(bool checked) { Q_UNUSED(checked) }
void ToolOptionsWidget::onFillColorChanged() {}
void ToolOptionsWidget::onStrokeWidthChanged(int value)
{
    if (m_currentTool) {
        m_currentTool->setSize(value);
    }

    if (m_canvas) {
        m_canvas->updateSelectedShape(m_fillCheckBox->isChecked(), value);
    }
}
void ToolOptionsWidget::onAntiAliasToggled(bool checked) { Q_UNUSED(checked) }
void ToolOptionsWidget::onSelectionModeChanged(int index) { Q_UNUSED(index) }
void ToolOptionsWidget::onFeatherRadiusChanged(int value) { Q_UNUSED(value) }
void ToolOptionsWidget::onFontSizeChanged(int value)
{
    if (TextTool *textTool = qobject_cast<TextTool*>(m_currentTool)) {
        QFont font = textTool->getFont();
        font.setPointSize(value);
        textTool->setFont(font);
    }

    if (m_canvas) {
        QFont font(m_fontFamilyCombo->currentText(), value);
        font.setPointSize(value);
        font.setBold(m_boldCheckBox->isChecked());
        font.setItalic(m_italicCheckBox->isChecked());
        m_canvas->updateSelectedTextFont(font);
    }
}

void ToolOptionsWidget::onFontFamilyChanged(const QString &family)
{
    QFont font(family, m_fontSizeSpinBox->value());
    font.setBold(m_boldCheckBox->isChecked());
    font.setItalic(m_italicCheckBox->isChecked());

    if (TextTool *textTool = qobject_cast<TextTool*>(m_currentTool)) {
        textTool->setFont(font);
    }

    if (m_canvas) {
        m_canvas->updateSelectedTextFont(font);
    }
}

void ToolOptionsWidget::onTextBoldToggled(bool checked)
{
    Q_UNUSED(checked)
    onFontFamilyChanged(m_fontFamilyCombo->currentText());
}

void ToolOptionsWidget::onTextItalicToggled(bool checked)
{
    Q_UNUSED(checked)
    onFontFamilyChanged(m_fontFamilyCombo->currentText());
}

void ToolOptionsWidget::onTextPositionChanged()
{
    if (m_canvas && m_canvas->hasSelectedText()) {
        m_canvas->moveSelectedItemTo(QPointF(m_textXSpinBox->value(), m_textYSpinBox->value()));
    }
}

void ToolOptionsWidget::onTextAlignmentChanged(int index)
{
    Q_UNUSED(index)
    const Qt::Alignment alignment = Qt::Alignment(m_textAlignCombo->currentData().toInt());
    if (TextTool *textTool = qobject_cast<TextTool*>(m_currentTool)) {
        textTool->setAlignment(alignment);
    }
    if (m_canvas) {
        m_canvas->updateSelectedTextAlignment(alignment);
    }
}

void ToolOptionsWidget::onTextOpacityChanged(int value)
{
    if (TextTool *textTool = qobject_cast<TextTool*>(m_currentTool)) {
        textTool->setOpacity(value / 100.0);
    }
    if (m_canvas) {
        m_canvas->updateSelectedTextOpacity(value / 100.0);
    }
    m_textOpacityLabel->setText(QString("%1%").arg(value));
}

#include "colorpicker.h"

#include "thememanager.h"
#include "widgets/colorpalette.h"
#include "widgets/simplecolorpicker.h"

#include <QColorDialog>
#include <QComboBox>
#include <QCursor>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

namespace {
const int kRecentColorLimit = 12;
}

ColorPicker::ColorPicker(QWidget *parent)
    : QWidget(parent)
    , m_currentColor(Qt::black)
    , m_simplePicker(nullptr)
    , m_colorPalette(nullptr)
    , m_swatch(nullptr)
    , m_hexLabel(nullptr)
    , m_recentLabel(nullptr)
    , m_recentContainer(nullptr)
    , m_recentLayout(nullptr)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(14);

    auto *summary = new QHBoxLayout();
    summary->setSpacing(10);

    m_swatch = new QFrame(this);
    m_swatch->setObjectName(QStringLiteral("colorSwatch"));
    m_swatch->setFixedSize(46, 46);
    summary->addWidget(m_swatch);

    auto *summaryText = new QVBoxLayout();
    summaryText->setContentsMargins(0, 0, 0, 0);
    summaryText->setSpacing(2);

    m_hexLabel = new QLabel(this);
    QFont monoFont(ThemeManager::instance()->monoFontFamily());
    monoFont.setPointSize(11);
    m_hexLabel->setFont(monoFont);
    summaryText->addWidget(m_hexLabel);

    auto *colorName = new QLabel(tr("Current color"), this);
    colorName->setObjectName(QStringLiteral("panelHint"));
    summaryText->addWidget(colorName);
    summary->addLayout(summaryText, 1);

    auto *pickButton = new QPushButton(tr("Pick"), this);
    pickButton->setFixedSize(58, 28);
    pickButton->setCursor(Qt::PointingHandCursor);
    connect(pickButton, &QPushButton::clicked, this, [this]() {
        const QColor color = QColorDialog::getColor(m_currentColor, this, tr("Pick Color"));
        if (color.isValid()) {
            setColor(color);
        }
    });
    summary->addWidget(pickButton, 0, Qt::AlignVCenter);

    layout->addLayout(summary);

    m_simplePicker = new SimpleColorPicker(this);
    m_simplePicker->setColor(m_currentColor);
    connect(m_simplePicker, &SimpleColorPicker::colorChanged, this, &ColorPicker::onColorChanged);
    layout->addWidget(m_simplePicker);

    m_recentLabel = new QLabel(tr("Recent"), this);
    m_recentLabel->setObjectName(QStringLiteral("sectionLabel"));
    layout->addWidget(m_recentLabel);

    m_recentContainer = new QWidget(this);
    m_recentLayout = new QVBoxLayout(m_recentContainer);
    m_recentLayout->setContentsMargins(0, 0, 0, 0);
    m_recentLayout->setSpacing(6);
    layout->addWidget(m_recentContainer);

    auto *paletteLabel = new QLabel(tr("Palettes"), this);
    paletteLabel->setObjectName(QStringLiteral("sectionLabel"));
    layout->addWidget(paletteLabel);

    auto *paletteCombo = new QComboBox(this);
    paletteCombo->addItems({tr("Default"), tr("Pastel"), tr("Vibrant"), tr("Earth Tones"), tr("Grayscale")});
    layout->addWidget(paletteCombo);

    m_colorPalette = new ColorPalette(this);
    connect(m_colorPalette, &ColorPalette::colorSelected, this, &ColorPicker::setColor);
    connect(paletteCombo, &QComboBox::currentTextChanged, m_colorPalette, &ColorPalette::setPresetPalette);
    layout->addWidget(m_colorPalette);

    layout->addStretch();

    updateColorSummary();
    rebuildRecentColors();
}

void ColorPicker::setColor(const QColor &color)
{
    if (!color.isValid()) {
        return;
    }

    m_currentColor = color;
    if (m_simplePicker) {
        m_simplePicker->setColor(color);
    }

    updateColorSummary();
    emit colorChanged(color);
}

void ColorPicker::onColorChanged(const QColor &color)
{
    m_currentColor = color;
    updateColorSummary();
    addRecentColor(color);
    emit colorChanged(color);
}

void ColorPicker::addRecentColor(const QColor &color)
{
    const QColor normalized = color.toRgb();
    m_recentColors.removeAll(normalized);
    m_recentColors.prepend(normalized);

    while (m_recentColors.size() > kRecentColorLimit) {
        m_recentColors.removeLast();
    }

    rebuildRecentColors();
}

void ColorPicker::updateColorSummary()
{
    if (m_swatch) {
        m_swatch->setStyleSheet(QStringLiteral("QFrame#colorSwatch { background: %1; border: 1px solid %2; border-radius: 8px; }")
                                .arg(m_currentColor.name(), ThemeManager::instance()->borderColor().name()));
    }
    if (m_hexLabel) {
        m_hexLabel->setText(m_currentColor.name(QColor::HexRgb).toUpper());
    }
}

void ColorPicker::rebuildRecentColors()
{
    if (!m_recentLayout || !m_recentLabel) {
        return;
    }

    while (QLayoutItem *item = m_recentLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    const bool hasColors = !m_recentColors.isEmpty();
    m_recentLabel->setVisible(hasColors);
    m_recentContainer->setVisible(hasColors);
    if (!hasColors) {
        return;
    }

    auto *row = new QWidget(m_recentContainer);
    auto *grid = new QGridLayout(row);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(4);

    for (int i = 0; i < m_recentColors.size(); ++i) {
        const QColor color = m_recentColors.at(i);
        auto *swatch = new QToolButton(row);
        swatch->setFixedSize(26, 26);
        swatch->setToolTip(color.name(QColor::HexRgb).toUpper());
        swatch->setCursor(Qt::PointingHandCursor);
        swatch->setStyleSheet(QStringLiteral("QToolButton { background: %1; border: 1px solid %2; border-radius: 5px; }QToolButton:hover { border: 1px solid %3; }")
                              .arg(color.name(), ThemeManager::instance()->borderColor().name(), ThemeManager::instance()->accentColor().name()));
        connect(swatch, &QToolButton::clicked, this, [this, color]() {
            setColor(color);
        });
        grid->addWidget(swatch, i / 6, i % 6);
    }

    m_recentLayout->addWidget(row);
}

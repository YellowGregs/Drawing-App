#include "colorpalette.h"
#include "../thememanager.h"
#include <QCursor>
#include <QGridLayout>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>

ColorPalette::ColorPalette(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    m_gridLayout = new QGridLayout();
    m_gridLayout->setContentsMargins(0, 0, 0, 0);
    m_gridLayout->setSpacing(4);
    mainLayout->addLayout(m_gridLayout);
    
    createDefaultPalette();
}

void ColorPalette::addColor(const QColor &color)
{
    m_colors.append(color);
    createPaletteButton(color);
}

void ColorPalette::setPresetPalette(const QString &paletteName)
{
    QLayoutItem *item;
    while ((item = m_gridLayout->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }
    m_colors.clear();
    
    if (paletteName == "Default") {
        createDefaultPalette();
    } else if (paletteName == "Pastel") {
        // Pastel colors
        addColor(QColor(255, 179, 186)); // Pink
        addColor(QColor(255, 223, 186)); // Peach
        addColor(QColor(255, 255, 186)); // Yellow
        addColor(QColor(186, 255, 201)); // Mint
        addColor(QColor(186, 225, 255)); // Sky blue
        addColor(QColor(216, 191, 216)); // Lavender
        addColor(QColor(255, 200, 221)); // Rose
        addColor(QColor(221, 221, 221)); // Light gray
    } else if (paletteName == "Vibrant") {
        // Vibrant colors
        addColor(QColor(255, 0, 0));     // Red
        addColor(QColor(255, 127, 0));   // Orange
        addColor(QColor(255, 255, 0));   // Yellow
        addColor(QColor(0, 255, 0));     // Green
        addColor(QColor(0, 127, 255));   // Blue
        addColor(QColor(75, 0, 130));    // Indigo
        addColor(QColor(148, 0, 211));   // Violet
        addColor(QColor(255, 0, 255));   // Magenta
    } else if (paletteName == "Earth Tones") {
        // Earth tones
        addColor(QColor(139, 90, 43));   // Brown
        addColor(QColor(160, 120, 90));  // Tan
        addColor(QColor(194, 178, 128)); // Sand
        addColor(QColor(107, 142, 35));  // Olive
        addColor(QColor(85, 107, 47));   // Dark olive
        addColor(QColor(139, 69, 19));   // Saddle brown
        addColor(QColor(210, 180, 140)); // Tan
        addColor(QColor(188, 143, 143)); // Rosy brown
    } else if (paletteName == "Grayscale") {
        // Grayscale
        addColor(QColor(0, 0, 0));       // Black
        addColor(QColor(32, 32, 32));
        addColor(QColor(64, 64, 64));
        addColor(QColor(96, 96, 96));
        addColor(QColor(128, 128, 128));
        addColor(QColor(160, 160, 160));
        addColor(QColor(192, 192, 192));
        addColor(QColor(224, 224, 224));
        addColor(QColor(255, 255, 255)); // White
    }
}

void ColorPalette::onColorButtonClicked()
{
    QPushButton *button = qobject_cast<QPushButton*>(sender());
    if (button) {
        QColor color = button->property("color").value<QColor>();
        emit colorSelected(color);
    }
}

void ColorPalette::createDefaultPalette()
{
    QVector<QColor> defaultColors = {
        QColor(22, 24, 26),    // Ink
        QColor(245, 242, 235), // Paper
        QColor(210, 73, 47),   // Signal
        QColor(224, 138, 60),  // Ochre
        QColor(228, 192, 90),  // Gold
        QColor(124, 154, 91),  // Sage
        QColor(63, 122, 107),  // Teal
        QColor(62, 108, 158),  // Indigo
        QColor(107, 91, 149),  // Violet
        QColor(181, 86, 110),  // Rose
        QColor(140, 106, 79),  // Umber
        QColor(201, 195, 184), // Stone
        QColor(43, 46, 49),    // Charcoal
        QColor(110, 116, 122), // Slate
        QColor(168, 174, 180), // Ash
        QColor(240, 217, 201), // Blush
        QColor(159, 194, 183), // Mint
        QColor(216, 199, 168)  // Sand
    };
    
    for (const QColor &color : defaultColors) {
        addColor(color);
    }
}

void ColorPalette::createPaletteButton(const QColor &color)
{
    QPushButton *button = new QPushButton(this);
    button->setFixedHeight(26);
    button->setMinimumWidth(20);
    button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    button->setCursor(Qt::PointingHandCursor);
    button->setStyleSheet(QString("QPushButton { background-color: %1; border: 1px solid %2; border-radius: 5px; padding: 0; }QPushButton:hover { border: 1px solid %3; }")
        .arg(color.name(), ThemeManager::instance()->borderColor().name(), ThemeManager::instance()->accentColor().name()));
    button->setProperty("color", color);
    connect(button, &QPushButton::clicked, this, &ColorPalette::onColorButtonClicked);

    const int count = m_gridLayout->count();
    m_gridLayout->addWidget(button, count / 6, count % 6);
}

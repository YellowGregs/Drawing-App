#include "simplecolorpicker.h"

#include "../thememanager.h"

#include <QGridLayout>
#include <QLabel>
#include <QSlider>
#include <QSpinBox>

namespace {

QSlider *makeChannelSlider(QWidget *parent, const QString &objectName)
{
    auto *slider = new QSlider(Qt::Horizontal, parent);
    slider->setObjectName(objectName);
    slider->setRange(0, 255);
    slider->setValue(0);
    return slider;
}

QSpinBox *makeChannelSpin(QWidget *parent)
{
    auto *spin = new QSpinBox(parent);
    spin->setRange(0, 255);
    spin->setValue(0);
    spin->setFixedWidth(52);
    spin->setAlignment(Qt::AlignRight);
    spin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    return spin;
}

QLabel *makeChannelLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("toolValue"));
    label->setFixedWidth(14);
    return label;
}

}

SimpleColorPicker::SimpleColorPicker(QWidget *parent)
    : QWidget(parent)
    , m_color(Qt::black)
    , m_redSlider(nullptr)
    , m_greenSlider(nullptr)
    , m_blueSlider(nullptr)
    , m_redSpin(nullptr)
    , m_greenSpin(nullptr)
    , m_blueSpin(nullptr)
{
    auto *grid = new QGridLayout(this);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(10);

    m_redSlider = makeChannelSlider(this, QStringLiteral("redSlider"));
    m_greenSlider = makeChannelSlider(this, QStringLiteral("greenSlider"));
    m_blueSlider = makeChannelSlider(this, QStringLiteral("blueSlider"));

    m_redSpin = makeChannelSpin(this);
    m_greenSpin = makeChannelSpin(this);
    m_blueSpin = makeChannelSpin(this);

    grid->addWidget(makeChannelLabel(QStringLiteral("R"), this), 0, 0);
    grid->addWidget(m_redSlider, 0, 1);
    grid->addWidget(m_redSpin, 0, 2);
    grid->addWidget(makeChannelLabel(QStringLiteral("G"), this), 1, 0);
    grid->addWidget(m_greenSlider, 1, 1);
    grid->addWidget(m_greenSpin, 1, 2);
    grid->addWidget(makeChannelLabel(QStringLiteral("B"), this), 2, 0);
    grid->addWidget(m_blueSlider, 2, 1);
    grid->addWidget(m_blueSpin, 2, 2);
    grid->setColumnStretch(1, 1);

    connect(m_redSlider, &QSlider::valueChanged, m_redSpin, &QSpinBox::setValue);
    connect(m_greenSlider, &QSlider::valueChanged, m_greenSpin, &QSpinBox::setValue);
    connect(m_blueSlider, &QSlider::valueChanged, m_blueSpin, &QSpinBox::setValue);
    connect(m_redSpin, QOverload<int>::of(&QSpinBox::valueChanged), m_redSlider, &QSlider::setValue);
    connect(m_greenSpin, QOverload<int>::of(&QSpinBox::valueChanged), m_greenSlider, &QSlider::setValue);
    connect(m_blueSpin, QOverload<int>::of(&QSpinBox::valueChanged), m_blueSlider, &QSlider::setValue);

    connect(m_redSlider, &QSlider::valueChanged, this, &SimpleColorPicker::onChannelChanged);
    connect(m_greenSlider, &QSlider::valueChanged, this, &SimpleColorPicker::onChannelChanged);
    connect(m_blueSlider, &QSlider::valueChanged, this, &SimpleColorPicker::onChannelChanged);

    update();
}

void SimpleColorPicker::setColor(const QColor &color)
{
    if (!color.isValid()) {
        return;
    }

    m_updating = true;
    m_color = color.toRgb();

    m_redSlider->setValue(m_color.red());
    m_greenSlider->setValue(m_color.green());
    m_blueSlider->setValue(m_color.blue());

    m_redSpin->setValue(m_color.red());
    m_greenSpin->setValue(m_color.green());
    m_blueSpin->setValue(m_color.blue());
    m_updating = false;
}

void SimpleColorPicker::onChannelChanged()
{
    if (m_updating) {
        return;
    }

    m_color = QColor(m_redSlider->value(), m_greenSlider->value(), m_blueSlider->value());
    m_updating = true;
    m_redSpin->setValue(m_color.red());
    m_greenSpin->setValue(m_color.green());
    m_blueSpin->setValue(m_color.blue());
    m_updating = false;

    emit colorChanged(m_color);
}

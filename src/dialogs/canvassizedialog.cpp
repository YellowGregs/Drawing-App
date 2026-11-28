#include "canvassizedialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

CanvasSizeDialog::CanvasSizeDialog(const QSize &currentSize, QWidget *parent)
    : QDialog(parent)
    , m_ratio(currentSize.height() > 0 ? static_cast<qreal>(currentSize.width()) / currentSize.height() : 1.0)
    , m_updating(false)
{
    setWindowTitle(tr("Canvas Size"));
    setMinimumWidth(350);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);

    auto *form = new QFormLayout();
    form->setSpacing(10);

    m_presetCombo = new QComboBox(this);
    m_presetCombo->addItem(tr("Custom"));
    m_presetCombo->addItem(tr("Square 1080"), QSize(1080, 1080));
    m_presetCombo->addItem(tr("Square 2048"), QSize(2048, 2048));
    m_presetCombo->addItem(tr("HD 1920 x 1080"), QSize(1920, 1080));
    m_presetCombo->addItem(tr("Portrait 1080 x 1350"), QSize(1080, 1350));
    m_presetCombo->addItem(tr("A4 300 dpi"), QSize(2480, 3508));
    m_presetCombo->addItem(tr("4K 3840 x 2160"), QSize(3840, 2160));
    form->addRow(tr("Preset"), m_presetCombo);

    m_widthSpinBox = new QSpinBox(this);
    m_widthSpinBox->setRange(1, 10000);
    m_widthSpinBox->setSuffix(QStringLiteral(" px"));
    m_widthSpinBox->setValue(currentSize.width());
    form->addRow(tr("Width"), m_widthSpinBox);

    m_heightSpinBox = new QSpinBox(this);
    m_heightSpinBox->setRange(1, 10000);
    m_heightSpinBox->setSuffix(QStringLiteral(" px"));
    m_heightSpinBox->setValue(currentSize.height());
    form->addRow(tr("Height"), m_heightSpinBox);

    layout->addLayout(form);

    m_lockCheckBox = new QCheckBox(tr("Keep proportions"), this);
    m_lockCheckBox->setChecked(true);
    layout->addWidget(m_lockCheckBox);

    auto *hint = new QLabel(tr("Existing artwork stays anchored at the top-left; new area is transparent."), this);
    hint->setObjectName(QStringLiteral("panelHint"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Resize"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(m_presetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &CanvasSizeDialog::applyPreset);

    connect(m_widthSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int value) {
        if (m_updating) {
            return;
        }
        if (m_lockCheckBox->isChecked() && m_ratio > 0.0) {
            m_updating = true;
            m_heightSpinBox->setValue(qBound(1, qRound(value / m_ratio), 10000));
            m_updating = false;
        }
        m_presetCombo->blockSignals(true);
        m_presetCombo->setCurrentIndex(0);
        m_presetCombo->blockSignals(false);
    });

    connect(m_heightSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int value) {
        if (m_updating) {
            return;
        }
        if (m_lockCheckBox->isChecked() && m_ratio > 0.0) {
            m_updating = true;
            m_widthSpinBox->setValue(qBound(1, qRound(value * m_ratio), 10000));
            m_updating = false;
        }
        m_presetCombo->blockSignals(true);
        m_presetCombo->setCurrentIndex(0);
        m_presetCombo->blockSignals(false);
    });

    connect(m_lockCheckBox, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked && m_heightSpinBox->value() > 0) {
            m_ratio = static_cast<qreal>(m_widthSpinBox->value()) / m_heightSpinBox->value();
        }
    });
}

QSize CanvasSizeDialog::canvasSize() const
{
    return QSize(m_widthSpinBox->value(), m_heightSpinBox->value());
}

void CanvasSizeDialog::applyPreset(int index)
{
    if (index <= 0) {
        return;
    }

    const QSize size = m_presetCombo->itemData(index).toSize();
    if (!size.isValid()) {
        return;
    }

    m_updating = true;
    m_widthSpinBox->setValue(size.width());
    m_heightSpinBox->setValue(size.height());
    m_ratio = static_cast<qreal>(size.width()) / size.height();
    m_updating = false;
}

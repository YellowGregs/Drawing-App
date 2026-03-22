#include "layerwidget.h"
#include "../layermanager.h"
#include "../layer.h"
#include "../thememanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QListWidget>
#include <QComboBox>
#include <QStyle>
#include <QMenu>
#include <QAction>
#include <QApplication>

LayerWidget::LayerWidget(LayerManager *layerManager, QWidget *parent)
    : QWidget(parent)
    , m_layerManager(layerManager)
{
    setupUI();
    updateLayerList();
}

void LayerWidget::setupUI()
{
    setObjectName("layerWidget");
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(8);

    // Header
    QHBoxLayout *headerLayout = new QHBoxLayout();
    QLabel *titleLabel = new QLabel(tr("Layers"), this);
    QFont titleFont = titleLabel->font();
    titleFont.setBold(true);
    titleFont.setPointSize(10);
    titleLabel->setFont(titleFont);
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();

    // Add layer button (main action)
    QPushButton *newLayerBtn = new QPushButton("+", this);
    newLayerBtn->setToolTip(tr("New Layer"));
    newLayerBtn->setFixedSize(24, 24);
    newLayerBtn->setStyleSheet(
        "QPushButton { background: " + ThemeManager::instance()->accentColor().name() +
        "; color: white; border-radius: 12px; font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background: " + ThemeManager::instance()->accentColor().lighter().name() + "; }"
    );
    connect(newLayerBtn, &QPushButton::clicked, this, &LayerWidget::addLayer);
    headerLayout->addWidget(newLayerBtn);
    mainLayout->addLayout(headerLayout);

    // Layer list
    m_layerList = new QListWidget(this);
    m_layerList->setDragDropMode(QAbstractItemView::InternalMove);
    m_layerList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_layerList->setAlternatingRowColors(true);
    m_layerList->setStyleSheet(
        "QListWidget { border: 1px solid " + ThemeManager::instance()->borderColor().name() +
        "; border-radius: 4px; background: " + ThemeManager::instance()->surfaceColor().name() + "; }"
        "QListWidget::item { padding: 8px; border-radius: 2px; }"
        "QListWidget::item:selected { background: " + ThemeManager::instance()->accentColor().name() +
        "; color: white; }"
        "QListWidget::item:hover:!selected { background: " +
        ThemeManager::instance()->accentColor().lighter(180).name() + "; }"
    );
    connect(m_layerList, &QListWidget::currentRowChanged,
            this, &LayerWidget::onLayerSelectionChanged);
    connect(m_layerList, &QListWidget::itemClicked,
            this, &LayerWidget::onLayerClicked);
    mainLayout->addWidget(m_layerList, 1);

    // Layer Properties Section
    QWidget *propertiesWidget = new QWidget(this);
    propertiesWidget->setObjectName("propertiesSection");
    QVBoxLayout *propsLayout = new QVBoxLayout(propertiesWidget);
    propsLayout->setContentsMargins(8, 8, 8, 8);
    propsLayout->setSpacing(8);
    propsLayout->setAlignment(Qt::AlignTop);

    // Opacity
    QHBoxLayout *opacityLayout = new QHBoxLayout();
    QLabel *opacityIcon = new QLabel(tr("Op:"), this);
    opacityIcon->setToolTip(tr("Opacity"));
    opacityLayout->addWidget(opacityIcon);

    m_opacitySlider = new QSlider(Qt::Horizontal, this);
    m_opacitySlider->setRange(0, 100);
    m_opacitySlider->setValue(100);
    m_opacitySlider->setStyleSheet(
        "QSlider::groove:horizontal { height: 4px; background: " +
        ThemeManager::instance()->borderColor().name() + "; border-radius: 2px; }"
        "QSlider::handle:horizontal { width: 14px; height: 14px; margin: -5px 0; "
        "   background: " + ThemeManager::instance()->accentColor().name() + "; border-radius: 7px; }"
        "QSlider::sub-page:horizontal { background: " +
        ThemeManager::instance()->accentColor().name() + "; border-radius: 2px; }"
    );
    connect(m_opacitySlider, &QSlider::valueChanged, this, &LayerWidget::onOpacityChanged);
    opacityLayout->addWidget(m_opacitySlider, 1);

    m_opacityLabel = new QLabel("100%", this);
    m_opacityLabel->setFixedWidth(40);
    opacityLayout->addWidget(m_opacityLabel);
    propsLayout->addLayout(opacityLayout);

    // Blend Mode
    QHBoxLayout *blendLayout = new QHBoxLayout();
    QLabel *blendLabel = new QLabel(tr("Mode:"), this);
    blendLayout->addWidget(blendLabel);

    m_blendModeCombo = new QComboBox(this);
    m_blendModeCombo->addItem(tr("Normal"), Layer::Normal);
    m_blendModeCombo->addItem(tr("Multiply"), Layer::Multiply);
    m_blendModeCombo->addItem(tr("Screen"), Layer::Screen);
    m_blendModeCombo->addItem(tr("Overlay"), Layer::Overlay);
    m_blendModeCombo->addItem(tr("Darken"), Layer::Darken);
    m_blendModeCombo->addItem(tr("Lighten"), Layer::Lighten);
    m_blendModeCombo->addItem(tr("Color Dodge"), Layer::ColorDodge);
    m_blendModeCombo->addItem(tr("Color Burn"), Layer::ColorBurn);
    m_blendModeCombo->addItem(tr("Hard Light"), Layer::HardLight);
    m_blendModeCombo->addItem(tr("Soft Light"), Layer::SoftLight);
    m_blendModeCombo->addItem(tr("Difference"), Layer::Difference);
    m_blendModeCombo->addItem(tr("Exclusion"), Layer::Exclusion);
    connect(m_blendModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &LayerWidget::onBlendModeChanged);
    blendLayout->addWidget(m_blendModeCombo, 1);
    propsLayout->addLayout(blendLayout);

    mainLayout->addWidget(propertiesWidget);

    // Layer Controls
    QWidget *controlsWidget = new QWidget(this);
    QHBoxLayout *controlsLayout = new QHBoxLayout(controlsWidget);
    controlsLayout->setContentsMargins(0, 0, 0, 0);
    controlsLayout->setSpacing(4);

    // Visibility toggle
    m_visibilityButton = createControlButton(tr("V"), tr("Toggle Visibility"));
    m_visibilityButton->setCheckable(true);
    m_visibilityButton->setChecked(true);
    connect(m_visibilityButton, &QPushButton::toggled, this, &LayerWidget::onVisibilityToggled);
    controlsLayout->addWidget(m_visibilityButton);

    // Lock toggle
    m_lockButton = createControlButton(tr("L"), tr("Toggle Lock"));
    m_lockButton->setCheckable(true);
    connect(m_lockButton, &QPushButton::toggled, this, &LayerWidget::onLockToggled);
    controlsLayout->addWidget(m_lockButton);

    controlsLayout->addStretch();

    // Action buttons
    m_duplicateButton = createControlButton(tr("D"), tr("Duplicate Layer"));
    connect(m_duplicateButton, &QPushButton::clicked, this, &LayerWidget::duplicateLayer);
    controlsLayout->addWidget(m_duplicateButton);

    m_deleteButton = createControlButton(tr("X"), tr("Delete Layer"));
    connect(m_deleteButton, &QPushButton::clicked, this, &LayerWidget::deleteLayer);
    controlsLayout->addWidget(m_deleteButton);

    m_mergeButton = createControlButton(tr("M"), tr("Merge Down"));
    connect(m_mergeButton, &QPushButton::clicked, this, &LayerWidget::mergeDown);
    controlsLayout->addWidget(m_mergeButton);

    mainLayout->addWidget(controlsWidget);

    // Connect to layer manager signals
    connect(m_layerManager, &LayerManager::layersChanged,
            this, &LayerWidget::updateLayerList);
    connect(m_layerManager, &LayerManager::currentLayerChanged,
            this, &LayerWidget::updateLayerList);
}

QPushButton* LayerWidget::createControlButton(const QString &text, const QString &tooltip)
{
    QPushButton *btn = new QPushButton(text, this);
    btn->setToolTip(tooltip);
    btn->setFixedSize(28, 28);
    btn->setStyleSheet(
        "QPushButton { background: transparent; border: 1px solid " +
        ThemeManager::instance()->borderColor().name() +
        "; border-radius: 4px; font-size: 10px; font-weight: bold; }"
        "QPushButton:hover { background: " +
        ThemeManager::instance()->accentColor().lighter(180).name() +
        "; border-color: " + ThemeManager::instance()->accentColor().name() + "; }"
        "QPushButton:pressed { background: " +
        ThemeManager::instance()->accentColor().lighter(150).name() + "; }"
        "QPushButton:checked { background: " + ThemeManager::instance()->accentColor().name() +
        "; color: white; border-color: " + ThemeManager::instance()->accentColor().darker().name() + "; }"
    );
    return btn;
}

void LayerWidget::updateLayerList()
{
    m_layerList->blockSignals(true);
    m_layerList->clear();

    for (int i = m_layerManager->getLayerCount() - 1; i >= 0; --i) {
        Layer *layer = m_layerManager->getLayer(i);
        if (layer) {
            QString text = layer->getName();
            QString prefix;
            if (!layer->isVisible()) prefix += "[H] ";
            if (layer->isLocked()) prefix += "[L] ";

            QListWidgetItem *item = new QListWidgetItem(prefix + text, m_layerList);
            item->setData(Qt::UserRole, i);

            if (layer->getOpacity() < 1.0) {
                QFont f = item->font();
                f.setItalic(true);
                item->setFont(f);
                item->setToolTip(tr("Opacity: %1%").arg(qRound(layer->getOpacity() * 100)));
            }
        }
    }

    int currentIndex = m_layerManager->getLayerCount() - 1 - m_layerManager->getCurrentLayerIndex();
    m_layerList->setCurrentRow(currentIndex);

    Layer *currentLayer = m_layerManager->getCurrentLayer();
    if (currentLayer) {
        m_opacitySlider->blockSignals(true);
        m_opacitySlider->setValue(qRound(currentLayer->getOpacity() * 100));
        m_opacitySlider->blockSignals(false);
        m_opacityLabel->setText(QString("%1%").arg(qRound(currentLayer->getOpacity() * 100)));

        m_visibilityButton->setChecked(currentLayer->isVisible());
        m_lockButton->setChecked(currentLayer->isLocked());

        m_blendModeCombo->blockSignals(true);
        m_blendModeCombo->setCurrentIndex(static_cast<int>(currentLayer->getBlendMode()));
        m_blendModeCombo->blockSignals(false);
    }

    m_layerList->blockSignals(false);
}

void LayerWidget::onLayerSelectionChanged()
{
    int selectedRow = m_layerList->currentRow();
    if (selectedRow >= 0) {
        int layerIndex = m_layerManager->getLayerCount() - 1 - selectedRow;
        m_layerManager->setCurrentLayer(layerIndex);
    }
}

void LayerWidget::onLayerClicked(QListWidgetItem *item)
{
    Q_UNUSED(item)
    if (QApplication::mouseButtons() & Qt::RightButton) {
        showLayerContextMenu(item);
    }
}

void LayerWidget::showLayerContextMenu(QListWidgetItem *item)
{
    Q_UNUSED(item)
    QMenu menu(this);
    menu.setStyleSheet(
        "QMenu { background: " + ThemeManager::instance()->surfaceColor().name() +
        "; border: 1px solid " + ThemeManager::instance()->borderColor().name() +
        "; padding: 6px; }"
        "QMenu::item { padding: 6px 24px; border-radius: 4px; }"
        "QMenu::item:selected { background: " +
        ThemeManager::instance()->accentColor().name() + "; color: white; }"
    );

    QAction *duplicateAction = menu.addAction(tr("Duplicate Layer"));
    QAction *deleteAction = menu.addAction(tr("Delete Layer"));
    menu.addSeparator();
    QAction *mergeDownAction = menu.addAction(tr("Merge Down"));
    QAction *mergeAllAction = menu.addAction(tr("Merge All Visible"));
    menu.addSeparator();
    QAction *flattenAction = menu.addAction(tr("Flatten Image"));

    QAction *selected = menu.exec(QCursor::pos());

    if (selected == duplicateAction) {
        duplicateLayer();
    } else if (selected == deleteAction) {
        deleteLayer();
    } else if (selected == mergeDownAction) {
        mergeDown();
    } else if (selected == mergeAllAction) {
        m_layerManager->mergeAllVisible();
    } else if (selected == flattenAction) {
        m_layerManager->flattenImage();
    }
}

void LayerWidget::onOpacityChanged(int value)
{
    Layer *currentLayer = m_layerManager->getCurrentLayer();
    if (currentLayer) {
        currentLayer->setOpacity(value / 100.0);
        m_opacityLabel->setText(QString("%1%").arg(value));
        emit m_layerManager->layersChanged();
    }
}

void LayerWidget::onBlendModeChanged(int index)
{
    Q_UNUSED(index)
    Layer *currentLayer = m_layerManager->getCurrentLayer();
    if (currentLayer) {
        Layer::BlendMode mode = static_cast<Layer::BlendMode>(m_blendModeCombo->currentData().toInt());
        currentLayer->setBlendMode(mode);
        emit m_layerManager->layersChanged();
    }
}

void LayerWidget::onVisibilityToggled()
{
    Layer *currentLayer = m_layerManager->getCurrentLayer();
    if (currentLayer) {
        currentLayer->setVisible(m_visibilityButton->isChecked());
        emit m_layerManager->layersChanged();
        updateLayerList();
    }
}

void LayerWidget::onLockToggled()
{
    Layer *currentLayer = m_layerManager->getCurrentLayer();
    if (currentLayer) {
        currentLayer->setLocked(m_lockButton->isChecked());
        updateLayerList();
    }
}

void LayerWidget::addLayer()
{
    m_layerManager->addLayer();
}

void LayerWidget::deleteLayer()
{
    m_layerManager->deleteCurrentLayer();
}

void LayerWidget::duplicateLayer()
{
    m_layerManager->duplicateCurrentLayer();
}

void LayerWidget::mergeDown()
{
    m_layerManager->mergeDown();
}

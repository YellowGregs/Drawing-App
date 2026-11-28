#include "layerwidget.h"

#include "../icons/iconlibrary.h"
#include "../layer.h"
#include "../layermanager.h"
#include "../thememanager.h"

#include <QAbstractItemModel>
#include <QComboBox>
#include <QStyledItemDelegate>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPainter>
#include <QSlider>
#include <QSpinBox>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

constexpr int kThumbnailRole = Qt::UserRole + 1;

class LayerItemDelegate : public QStyledItemDelegate
{
public:
    explicit LayerItemDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent)
    {
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);

        const ThemeManager *theme = ThemeManager::instance();
        const QPixmap thumbnail = index.data(kThumbnailRole).value<QPixmap>();
        const bool selected = opt.state & QStyle::State_Selected;
        const QRect row = opt.rect.adjusted(0, 1, 0, -1);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        if (selected || (opt.state & QStyle::State_MouseOver)) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(theme->raisedColor());
            painter->drawRoundedRect(row, 4, 4);
        }

        if (selected) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(theme->accentColor());
            painter->drawRect(QRectF(row.left() + 1, row.top() + 3, 2, row.height() - 6));
        }

        const QRect thumbnailRect(row.left() + 8, row.center().y() - 18, 48, 36);
        if (!thumbnail.isNull()) {
            painter->drawPixmap(thumbnailRect, thumbnail);
        }

        painter->setFont(opt.font);
        painter->setPen(selected ? theme->textColor() : opt.palette.color(QPalette::Text));

        const QRect textRect(thumbnailRect.right() + 10, row.top(), row.width() - thumbnailRect.width() - 28, row.height());
        const QString text = opt.fontMetrics.elidedText(opt.text, Qt::ElideRight, textRect.width());
        painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, text);

        painter->restore();
    }
};

}

LayerWidget::LayerWidget(LayerManager *layerManager, QWidget *parent)
    : QWidget(parent)
    , m_layerManager(layerManager)
{
    setupUI();
    updateLayerList();

    connect(m_layerManager, &LayerManager::layersChanged, this, &LayerWidget::updateLayerList);
    connect(m_layerManager, &LayerManager::currentLayerChanged, this, &LayerWidget::updateLayerList);
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, &LayerWidget::refreshIcons);
}

void LayerWidget::setupUI()
{
    setObjectName(QStringLiteral("layerWidget"));

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    auto *headerLayout = new QHBoxLayout();
    headerLayout->setSpacing(4);
    headerLayout->addStretch();

    QToolButton *addButton = createIconButton(QStringLiteral("layer-add"), tr("New Layer (Ctrl+Shift+N)"));
    connect(addButton, &QToolButton::clicked, this, &LayerWidget::addLayer);
    headerLayout->addWidget(addButton);

    QToolButton *duplicateButton = createIconButton(QStringLiteral("copy"), tr("Duplicate Layer"));
    connect(duplicateButton, &QToolButton::clicked, this, &LayerWidget::duplicateLayer);
    headerLayout->addWidget(duplicateButton);

    QToolButton *mergeButton = createIconButton(QStringLiteral("layer-merge"), tr("Merge Down (Ctrl+E)"));
    connect(mergeButton, &QToolButton::clicked, this, &LayerWidget::mergeDown);
    headerLayout->addWidget(mergeButton);

    QToolButton *deleteButton = createIconButton(QStringLiteral("layer-delete"), tr("Delete Layer"));
    connect(deleteButton, &QToolButton::clicked, this, &LayerWidget::deleteLayer);
    headerLayout->addWidget(deleteButton);

    mainLayout->addLayout(headerLayout);

    m_layerList = new QListWidget(this);
    m_layerList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_layerList->setDragDropMode(QAbstractItemView::InternalMove);
    m_layerList->setDefaultDropAction(Qt::MoveAction);
    m_layerList->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_layerList->setIconSize(QSize(48, 36));
    m_layerList->setItemDelegate(new LayerItemDelegate(m_layerList));
    m_layerList->setUniformItemSizes(true);
    m_layerList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    connect(m_layerList, &QListWidget::currentRowChanged, this, &LayerWidget::onLayerSelectionChanged);
    connect(m_layerList, &QListWidget::itemChanged, this, &LayerWidget::onItemChanged);
    connect(m_layerList, &QListWidget::customContextMenuRequested, this, &LayerWidget::showLayerContextMenu);
    connect(m_layerList->model(), &QAbstractItemModel::rowsMoved, this, [this](const QModelIndex &, int start, int, const QModelIndex &, int destination) {
        if (m_updating) {
            return;
        }

        const int count = m_layerManager->getLayerCount();
        if (count == 0) {
            return;
        }

        const int toRow = qBound(0, destination > start ? destination - 1 : destination, count - 1);
        const int fromIndex = count - 1 - start;
        const int toIndex = count - 1 - toRow;
        if (fromIndex == toIndex) {
            return;
        }

        QTimer::singleShot(0, this, [this, fromIndex, toIndex]() {
            m_layerManager->moveLayer(fromIndex, toIndex);
        });
    });
    m_layerList->setContextMenuPolicy(Qt::CustomContextMenu);
    mainLayout->addWidget(m_layerList, 1);

    auto *opacityLayout = new QHBoxLayout();
    opacityLayout->setSpacing(8);
    opacityLayout->addWidget(new QLabel(tr("Opacity"), this));

    m_opacitySlider = new QSlider(Qt::Horizontal, this);
    m_opacitySlider->setRange(0, 100);
    m_opacitySlider->setValue(100);
    m_opacitySlider->setToolTip(tr("Layer opacity: 100% is opaque, 0% is fully transparent"));
    connect(m_opacitySlider, &QSlider::valueChanged, this, &LayerWidget::onOpacityChanged);
    opacityLayout->addWidget(m_opacitySlider, 1);

    m_opacitySpinBox = new QSpinBox(this);
    m_opacitySpinBox->setRange(0, 100);
    m_opacitySpinBox->setValue(100);
    m_opacitySpinBox->setSuffix(QStringLiteral("%"));
    m_opacitySpinBox->setFixedWidth(64);
    m_opacitySpinBox->setAlignment(Qt::AlignRight);
    m_opacitySpinBox->setToolTip(tr("Layer opacity: 100% is opaque, 0% is fully transparent"));
    connect(m_opacitySpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &LayerWidget::onOpacityChanged);
    opacityLayout->addWidget(m_opacitySpinBox);
    mainLayout->addLayout(opacityLayout);

    auto *blendLayout = new QHBoxLayout();
    blendLayout->setSpacing(8);
    blendLayout->addWidget(new QLabel(tr("Blend"), this));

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
    connect(m_blendModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &LayerWidget::onBlendModeChanged);
    blendLayout->addWidget(m_blendModeCombo, 1);
    mainLayout->addLayout(blendLayout);

    auto *footerLayout = new QHBoxLayout();
    footerLayout->setSpacing(6);

    m_visibilityButton = createIconButton(QStringLiteral("eye"), tr("Toggle Visibility"), true);
    connect(m_visibilityButton, &QToolButton::toggled, this, &LayerWidget::onVisibilityToggled);
    footerLayout->addWidget(m_visibilityButton);

    m_lockButton = createIconButton(QStringLiteral("unlock"), tr("Toggle Lock"), true);
    connect(m_lockButton, &QToolButton::toggled, this, &LayerWidget::onLockToggled);
    footerLayout->addWidget(m_lockButton);
    footerLayout->addStretch();
    mainLayout->addLayout(footerLayout);
}

QToolButton *LayerWidget::createIconButton(const QString &iconName, const QString &tooltip, bool checkable)
{
    auto *button = new QToolButton(this);
    button->setToolTip(tooltip);
    button->setIcon(IconLibrary::icon(iconName));
    button->setIconSize(QSize(18, 18));
    button->setFixedSize(30, 30);
    button->setAutoRaise(true);
    button->setCheckable(checkable);
    button->setCursor(Qt::PointingHandCursor);
    button->setFocusPolicy(Qt::NoFocus);
    m_iconButtons.append(qMakePair(button, iconName));
    return button;
}

void LayerWidget::refreshIcons()
{
    for (const auto &entry : m_iconButtons) {
        if (entry.first == m_visibilityButton) {
            continue;
        }
        if (entry.first == m_lockButton) {
            continue;
        }
        entry.first->setIcon(IconLibrary::icon(entry.second));
    }

    updateLayerList();
}

QPixmap LayerWidget::makeThumbnail(Layer *layer) const
{
    const int width = 48;
    const int height = 36;
    QPixmap pixmap(width, height);
    pixmap.fill(QColor(238, 240, 244));

    QPainter painter(&pixmap);
    for (int y = 0; y < height; y += 6) {
        for (int x = 0; x < width; x += 6) {
            if (((x / 6) + (y / 6)) % 2 == 0) {
                painter.fillRect(x, y, 6, 6, QColor(220, 223, 229));
            }
        }
    }

    if (layer) {
        QImage image = *layer->getImage();
        image = image.scaled(width, height, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        painter.drawImage((width - image.width()) / 2, (height - image.height()) / 2, image);
    }

    painter.setPen(QPen(ThemeManager::instance()->borderColor(), 1));
    painter.drawRect(0, 0, width - 1, height - 1);
    return pixmap;
}

void LayerWidget::updateLayerList()
{
    m_updating = true;
    m_layerList->blockSignals(true);
    m_layerList->clear();

    const int count = m_layerManager->getLayerCount();
    for (int i = count - 1; i >= 0; --i) {
        Layer *layer = m_layerManager->getLayer(i);
        if (!layer) {
            continue;
        }

        auto *item = new QListWidgetItem(m_layerList);
        item->setData(Qt::UserRole, i);

        item->setData(kThumbnailRole, makeThumbnail(layer));
        item->setSizeHint(QSize(0, 46));
        item->setFlags(item->flags() | Qt::ItemIsEditable);

        item->setText(layer->getName());

        QStringList details;
        details.append(tr("Opacity %1%").arg(qRound(layer->getOpacity() * 100)));
        details.append(m_blendModeCombo->itemText(m_blendModeCombo->findData(static_cast<int>(layer->getBlendMode()))));
        if (!layer->isVisible()) {
            details.append(tr("Hidden"));
            item->setForeground(QBrush(ThemeManager::instance()->textSecondaryColor()));
        }
        if (layer->isLocked()) {
            details.append(tr("Locked"));
        }
        item->setToolTip(details.join(QStringLiteral(" - ")));

        if (!layer->isVisible()) {
            QFont font = item->font();
            font.setItalic(true);
            item->setFont(font);
        }
    }

    m_layerList->setCurrentRow(count - 1 - m_layerManager->getCurrentLayerIndex());

    Layer *currentLayer = m_layerManager->getCurrentLayer();
    if (currentLayer) {
        m_opacitySlider->blockSignals(true);
        m_opacitySpinBox->blockSignals(true);
        const int opacityValue = qRound(currentLayer->getOpacity() * 100);
        m_opacitySlider->setValue(opacityValue);
        m_opacitySpinBox->setValue(opacityValue);
        m_opacitySlider->blockSignals(false);
        m_opacitySpinBox->blockSignals(false);

        m_visibilityButton->blockSignals(true);
        m_visibilityButton->setChecked(currentLayer->isVisible());
        m_visibilityButton->setIcon(IconLibrary::icon(currentLayer->isVisible() ? QStringLiteral("eye") : QStringLiteral("eye-off")));
        m_visibilityButton->blockSignals(false);

        m_lockButton->blockSignals(true);
        m_lockButton->setChecked(currentLayer->isLocked());
        m_lockButton->setIcon(IconLibrary::icon(currentLayer->isLocked() ? QStringLiteral("lock") : QStringLiteral("unlock")));
        m_lockButton->blockSignals(false);

        m_blendModeCombo->blockSignals(true);
        m_blendModeCombo->setCurrentIndex(m_blendModeCombo->findData(static_cast<int>(currentLayer->getBlendMode())));
        m_blendModeCombo->blockSignals(false);
    }

    m_layerList->blockSignals(false);
    m_updating = false;
}

void LayerWidget::onLayerSelectionChanged()
{
    if (m_updating) {
        return;
    }

    const int row = m_layerList->currentRow();
    if (row < 0) {
        return;
    }

    const int layerIndex = m_layerManager->getLayerCount() - 1 - row;
    m_layerManager->setCurrentLayer(layerIndex);
}

void LayerWidget::onItemChanged(QListWidgetItem *item)
{
    if (m_updating || !item) {
        return;
    }

    const int index = item->data(Qt::UserRole).toInt();
    Layer *layer = m_layerManager->getLayer(index);
    if (!layer) {
        return;
    }

    QString name = item->text().trimmed();
    if (name.isEmpty()) {
        updateLayerList();
        return;
    }

    if (layer->getName() != name) {
        layer->setName(name);
        emit m_layerManager->layersChanged();
    }
}

void LayerWidget::onOpacityChanged(int value)
{
    Layer *layer = m_layerManager->getCurrentLayer();
    if (!layer) {
        return;
    }

    layer->setOpacity(value / 100.0);
    m_opacitySlider->blockSignals(true);
    m_opacitySpinBox->blockSignals(true);
    m_opacitySlider->setValue(value);
    m_opacitySpinBox->setValue(value);
    m_opacitySlider->blockSignals(false);
    m_opacitySpinBox->blockSignals(false);
    emit m_layerManager->layersChanged();
}

void LayerWidget::onBlendModeChanged(int index)
{
    Q_UNUSED(index)

    Layer *layer = m_layerManager->getCurrentLayer();
    if (!layer) {
        return;
    }

    layer->setBlendMode(static_cast<Layer::BlendMode>(m_blendModeCombo->currentData().toInt()));
    emit m_layerManager->layersChanged();
}

void LayerWidget::onVisibilityToggled()
{
    Layer *layer = m_layerManager->getCurrentLayer();
    if (!layer) {
        return;
    }

    layer->setVisible(m_visibilityButton->isChecked());
    emit m_layerManager->layersChanged();
}

void LayerWidget::onLockToggled()
{
    Layer *layer = m_layerManager->getCurrentLayer();
    if (!layer) {
        return;
    }

    layer->setLocked(m_lockButton->isChecked());
    updateLayerList();
}

void LayerWidget::addLayer()
{
    m_layerManager->addLayer();
}

void LayerWidget::duplicateLayer()
{
    m_layerManager->duplicateCurrentLayer();
}

void LayerWidget::deleteLayer()
{
    m_layerManager->deleteCurrentLayer();
}

void LayerWidget::mergeDown()
{
    m_layerManager->mergeDown();
}

void LayerWidget::showLayerContextMenu(const QPoint &position)
{
    QListWidgetItem *item = m_layerList->itemAt(position);
    if (item) {
        m_layerList->setCurrentItem(item);
    }

    QMenu menu(this);
    QAction *duplicateAction = menu.addAction(tr("Duplicate Layer"));
    QAction *deleteAction = menu.addAction(tr("Delete Layer"));
    menu.addSeparator();
    QAction *mergeAction = menu.addAction(tr("Merge Down"));
    QAction *mergeVisibleAction = menu.addAction(tr("Merge Visible"));
    menu.addSeparator();
    QAction *flattenAction = menu.addAction(tr("Flatten Image"));

    QAction *selected = menu.exec(m_layerList->viewport()->mapToGlobal(position));
    if (selected == duplicateAction) {
        duplicateLayer();
    } else if (selected == deleteAction) {
        deleteLayer();
    } else if (selected == mergeAction) {
        mergeDown();
    } else if (selected == mergeVisibleAction) {
        m_layerManager->mergeAllVisible();
    } else if (selected == flattenAction) {
        m_layerManager->flattenImage();
    }
}

#ifndef LAYERWIDGET_H
#define LAYERWIDGET_H

#include <QList>
#include <QPair>
#include <QWidget>

class Layer;
class LayerManager;
class QComboBox;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QSlider;
class QToolButton;

class LayerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LayerWidget(LayerManager *layerManager, QWidget *parent = nullptr);

private slots:
    void updateLayerList();
    void onLayerSelectionChanged();
    void onItemChanged(QListWidgetItem *item);
    void onOpacityChanged(int value);
    void onBlendModeChanged(int index);
    void onVisibilityToggled();
    void onLockToggled();
    void addLayer();
    void duplicateLayer();
    void deleteLayer();
    void mergeDown();
    void refreshIcons();

private:
    void setupUI();
    void showLayerContextMenu(const QPoint &position);
    QToolButton *createIconButton(const QString &iconName, const QString &tooltip, bool checkable = false);
    QPixmap makeThumbnail(Layer *layer) const;

    LayerManager *m_layerManager;
    QListWidget *m_layerList;
    QSlider *m_opacitySlider;
    QLabel *m_opacityLabel;
    QComboBox *m_blendModeCombo;
    QToolButton *m_visibilityButton;
    QToolButton *m_lockButton;
    QList<QPair<QToolButton *, QString>> m_iconButtons;
    bool m_updating = false;
};

#endif

#ifndef LAYERWIDGET_H
#define LAYERWIDGET_H

#include <QWidget>
#include <QListWidget>

class LayerManager;
class QPushButton;
class QSlider;
class QComboBox;
class QLabel;
class QListWidgetItem;
class QMenu;

class LayerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LayerWidget(LayerManager *layerManager, QWidget *parent = nullptr);

private slots:
    void updateLayerList();
    void onLayerSelectionChanged();
    void onLayerClicked(QListWidgetItem *item);
    void onOpacityChanged(int value);
    void onBlendModeChanged(int index);
    void onVisibilityToggled();
    void onLockToggled();
    void addLayer();
    void deleteLayer();
    void duplicateLayer();
    void mergeDown();

private:
    void setupUI();
    QPushButton* createControlButton(const QString &text, const QString &tooltip);
    void showLayerContextMenu(QListWidgetItem *item);

    LayerManager *m_layerManager;
    QListWidget *m_layerList;
    QSlider *m_opacitySlider;
    QLabel *m_opacityLabel;
    QComboBox *m_blendModeCombo;
    QPushButton *m_visibilityButton;
    QPushButton *m_lockButton;
    QPushButton *m_duplicateButton;
    QPushButton *m_deleteButton;
    QPushButton *m_mergeButton;
};

#endif // LAYERWIDGET_H

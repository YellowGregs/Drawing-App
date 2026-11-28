#ifndef CANVASSIZEDIALOG_H
#define CANVASSIZEDIALOG_H

#include <QDialog>
#include <QSize>

class QCheckBox;
class QComboBox;
class QSpinBox;

class CanvasSizeDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CanvasSizeDialog(const QSize &currentSize, QWidget *parent = nullptr);

    QSize canvasSize() const;

private:
    void applyPreset(int index);

    QSpinBox *m_widthSpinBox;
    QSpinBox *m_heightSpinBox;
    QComboBox *m_presetCombo;
    QCheckBox *m_lockCheckBox;
    qreal m_ratio;
    bool m_updating;
};

#endif

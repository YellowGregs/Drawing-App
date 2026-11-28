#ifndef CANVASPANEL_H
#define CANVASPANEL_H

#include <QSize>
#include <QWidget>

class QLabel;
class QPixmap;
class QToolButton;

class CanvasPanel : public QWidget
{
    Q_OBJECT

public:
    enum class Background {
        Transparent,
        White,
        Black
    };
    Q_ENUM(Background)

    explicit CanvasPanel(QWidget *parent = nullptr);

    void setCanvasSize(const QSize &size);
    void setBackground(Background background);
    void setGridVisible(bool visible);
    void setRulersVisible(bool visible);

signals:
    void backgroundChanged(CanvasPanel::Background background);
    void gridToggled(bool visible);
    void rulersToggled(bool visible);
    void resizeRequested();

private:
    QToolButton *createBackgroundTile(Background background, const QString &text);
    void refreshTiles();
    QPixmap tilePixmap(Background background) const;

    QLabel *m_sizeLabel;
    QToolButton *m_transparentTile;
    QToolButton *m_whiteTile;
    QToolButton *m_blackTile;
    QToolButton *m_gridButton;
    QToolButton *m_rulersButton;
    Background m_background;
    bool m_updating;
};

#endif

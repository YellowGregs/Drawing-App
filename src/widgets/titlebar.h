#ifndef TITLEBAR_H
#define TITLEBAR_H

#include <QPoint>
#include <QWidget>

class QFrame;
class QHBoxLayout;
class QLabel;
class QToolButton;

class TitleBar : public QWidget
{
    Q_OBJECT

public:
    explicit TitleBar(QWidget *parent = nullptr);

    QHBoxLayout *menuLayout() const { return m_menuLayout; }
    QLabel *titleLabel() const { return m_titleLabel; }
    QLabel *appLabel() const { return m_appLabel; }
    QLabel *versionLabel() const { return m_versionLabel; }
    QFrame *brandDivider() const { return m_brandDivider; }

    void setMaximized(bool maximized);

signals:
    void minimizeRequested();
    void maximizeRequested();
    void closeRequested();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    QToolButton *createControl(const QString &objectName);
    void refreshWindowIcons();

    QHBoxLayout *m_layout;
    QHBoxLayout *m_menuLayout;
    QLabel *m_titleLabel;
    QLabel *m_appLabel;
    QLabel *m_versionLabel;
    QFrame *m_brandDivider;
    QToolButton *m_minimizeButton;
    QToolButton *m_maximizeButton;
    QToolButton *m_closeButton;
    QPoint m_pressPosition;
    bool m_dragPending;
    bool m_maximized;
};

#endif

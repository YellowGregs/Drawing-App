#include "titlebar.h"

#include "../thememanager.h"
#include "brandmark.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QToolButton>
#include <QWindow>

namespace {

enum class ControlIcon {
    Minimize,
    Maximize,
    Restore,
    Close
};

QIcon controlIcon(ControlIcon type)
{
    const QColor color = ThemeManager::instance()->textColor();

    QPixmap pixmap(28, 28);
    pixmap.setDevicePixelRatio(2.0);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(color, 1.1));
    painter.setBrush(Qt::NoBrush);

    switch (type) {
    case ControlIcon::Minimize:
        painter.drawLine(QPointF(4.5, 7.0), QPointF(9.5, 7.0));
        break;
    case ControlIcon::Maximize:
        painter.drawRoundedRect(QRectF(4.0, 4.0, 6.0, 6.0), 0.6, 0.6);
        break;
    case ControlIcon::Restore:
        painter.drawRoundedRect(QRectF(3.5, 5.0, 4.8, 4.8), 0.6, 0.6);
        painter.drawRoundedRect(QRectF(5.7, 3.0, 4.8, 4.8), 0.6, 0.6);
        break;
    case ControlIcon::Close:
        painter.drawLine(QPointF(4.0, 4.0), QPointF(10.0, 10.0));
        painter.drawLine(QPointF(10.0, 4.0), QPointF(4.0, 10.0));
        break;
    }

    painter.end();
    return QIcon(pixmap);
}

}

TitleBar::TitleBar(QWidget *parent)
    : QWidget(parent)
    , m_layout(nullptr)
    , m_menuLayout(nullptr)
    , m_titleLabel(nullptr)
    , m_appLabel(nullptr)
    , m_versionLabel(nullptr)
    , m_brandDivider(nullptr)
    , m_minimizeButton(nullptr)
    , m_maximizeButton(nullptr)
    , m_closeButton(nullptr)
    , m_dragPending(false)
    , m_maximized(false)
{
    setObjectName(QStringLiteral("titleBar"));
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedHeight(40);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(12, 0, 0, 0);
    m_layout->setSpacing(9);

    auto *mark = new BrandMark(this);
    mark->setFixedSize(22, 22);
    mark->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_layout->addWidget(mark, 0, Qt::AlignVCenter);

    m_appLabel = new QLabel(tr("Drawing App"), this);
    m_appLabel->setObjectName(QStringLiteral("titleApp"));
    m_appLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_layout->addWidget(m_appLabel, 0, Qt::AlignVCenter);

    m_versionLabel = new QLabel(QStringLiteral("v1.1"), this);
    m_versionLabel->setObjectName(QStringLiteral("titleVersion"));
    m_versionLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_layout->addWidget(m_versionLabel, 0, Qt::AlignVCenter);

    m_brandDivider = new QFrame(this);
    m_brandDivider->setObjectName(QStringLiteral("titleDivider"));
    m_brandDivider->setAttribute(Qt::WA_StyledBackground, true);
    m_brandDivider->setFixedSize(1, 16);
    m_layout->addWidget(m_brandDivider, 0, Qt::AlignVCenter);

    m_titleLabel = new QLabel(tr("Untitled"), this);
    m_titleLabel->setObjectName(QStringLiteral("titleText"));
    m_titleLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_layout->addWidget(m_titleLabel, 0, Qt::AlignVCenter);

    auto *menuHost = new QWidget(this);
    m_menuLayout = new QHBoxLayout(menuHost);
    m_menuLayout->setContentsMargins(0, 0, 0, 0);
    m_menuLayout->setSpacing(8);
    m_layout->addWidget(menuHost, 0, Qt::AlignVCenter);

    m_layout->addStretch(1);

    auto *controls = new QWidget(this);
    auto *controlsLayout = new QHBoxLayout(controls);
    controlsLayout->setContentsMargins(0, 0, 0, 0);
    controlsLayout->setSpacing(0);

    m_minimizeButton = createControl(QStringLiteral("windowButton"));
    m_minimizeButton->setToolTip(tr("Minimize"));
    m_maximizeButton = createControl(QStringLiteral("windowButton"));
    m_maximizeButton->setToolTip(tr("Maximize"));
    m_closeButton = createControl(QStringLiteral("windowCloseButton"));
    m_closeButton->setToolTip(tr("Close"));

    controlsLayout->addWidget(m_minimizeButton);
    controlsLayout->addWidget(m_maximizeButton);
    controlsLayout->addWidget(m_closeButton);
    m_layout->addWidget(controls, 0, Qt::AlignVCenter);

    connect(m_minimizeButton, &QToolButton::clicked, this, &TitleBar::minimizeRequested);
    connect(m_maximizeButton, &QToolButton::clicked, this, &TitleBar::maximizeRequested);
    connect(m_closeButton, &QToolButton::clicked, this, &TitleBar::closeRequested);
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, &TitleBar::refreshWindowIcons);

    setMaximized(false);
}

QToolButton *TitleBar::createControl(const QString &objectName)
{
    auto *button = new QToolButton(this);
    button->setObjectName(objectName);
    button->setFixedSize(44, 40);
    button->setIconSize(QSize(14, 14));
    button->setCursor(Qt::ArrowCursor);
    button->setFocusPolicy(Qt::NoFocus);
    return button;
}

void TitleBar::refreshWindowIcons()
{
    m_minimizeButton->setIcon(controlIcon(ControlIcon::Minimize));
    m_maximizeButton->setIcon(controlIcon(m_maximized ? ControlIcon::Restore : ControlIcon::Maximize));
    m_closeButton->setIcon(controlIcon(ControlIcon::Close));
}

void TitleBar::setMaximized(bool maximized)
{
    m_maximized = maximized;
    m_maximizeButton->setToolTip(maximized ? tr("Restore") : tr("Maximize"));
    refreshWindowIcons();
}

void TitleBar::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_pressPosition = event->globalPosition().toPoint();
        m_dragPending = true;
    }
    QWidget::mousePressEvent(event);
}

void TitleBar::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragPending && (event->buttons() & Qt::LeftButton)) {
        const QPoint delta = event->globalPosition().toPoint() - m_pressPosition;
        if (delta.manhattanLength() > 4) {
            m_dragPending = false;
            if (QWindow *handle = window()->windowHandle()) {
                handle->startSystemMove();
            }
        }
    }
    QWidget::mouseMoveEvent(event);
}

void TitleBar::mouseReleaseEvent(QMouseEvent *event)
{
    m_dragPending = false;
    QWidget::mouseReleaseEvent(event);
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit maximizeRequested();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

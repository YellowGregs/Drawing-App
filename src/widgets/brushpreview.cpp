#include "brushpreview.h"

#include "../thememanager.h"

#include <QPainter>
#include <QRadialGradient>

BrushPreview::BrushPreview(QWidget *parent)
    : QWidget(parent)
    , m_size(20)
    , m_hardness(0.5)
    , m_color(Qt::black)
{
    setMinimumHeight(56);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void BrushPreview::setSize(int size)
{
    m_size = size;
    update();
}

void BrushPreview::setHardness(qreal hardness)
{
    m_hardness = hardness;
    update();
}

void BrushPreview::setColor(const QColor &color)
{
    m_color = color;
    update();
}

void BrushPreview::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const ThemeManager *theme = ThemeManager::instance();
    const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

    painter.setPen(QPen(theme->borderColor(), 1));
    painter.setBrush(theme->paperColor());
    painter.drawRoundedRect(frame, 5, 5);

    painter.setPen(Qt::NoPen);
    painter.setBrush(theme->accentColor());
    painter.drawRect(QRectF(frame.left() + 1, frame.top() + 1, 2.0, frame.height() - 2));

    painter.setClipRect(frame.adjusted(3, 2, -2, -2));

    const QPointF center = frame.center();
    const qreal available = qMin(frame.width(), frame.height()) - 14.0;
    const qreal diameter = qBound(2.0, qreal(m_size), qMax(2.0, available));

    QRadialGradient gradient(center, diameter / 2.0);
    QColor edge = m_color;
    edge.setAlpha(0);
    gradient.setColorAt(0.0, m_color);
    gradient.setColorAt(qBound(0.0, m_hardness * 0.95, 0.95), m_color);
    gradient.setColorAt(1.0, edge);

    painter.setBrush(gradient);
    painter.drawEllipse(center, diameter / 2.0, diameter / 2.0);
}

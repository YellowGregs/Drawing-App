#include "canvaspanel.h"

#include "../thememanager.h"

#include <QButtonGroup>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

QLabel *sectionLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("sectionLabel"));
    return label;
}

}

CanvasPanel::CanvasPanel(QWidget *parent)
    : QWidget(parent)
    , m_sizeLabel(nullptr)
    , m_transparentTile(nullptr)
    , m_whiteTile(nullptr)
    , m_blackTile(nullptr)
    , m_gridButton(nullptr)
    , m_rulersButton(nullptr)
    , m_background(Background::Transparent)
    , m_updating(false)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(8);

    layout->addWidget(sectionLabel(tr("Background"), this));

    auto *backgroundRow = new QGridLayout();
    backgroundRow->setSpacing(8);
    backgroundRow->setColumnStretch(0, 1);
    backgroundRow->setColumnStretch(1, 1);
    backgroundRow->setColumnStretch(2, 1);

    auto *group = new QButtonGroup(this);
    group->setExclusive(true);

    m_transparentTile = createBackgroundTile(Background::Transparent, tr("Transparent"));
    m_whiteTile = createBackgroundTile(Background::White, tr("White"));
    m_blackTile = createBackgroundTile(Background::Black, tr("Black"));

    group->addButton(m_transparentTile);
    group->addButton(m_whiteTile);
    group->addButton(m_blackTile);
    backgroundRow->addWidget(m_transparentTile, 0, 0);
    backgroundRow->addWidget(m_whiteTile, 0, 1);
    backgroundRow->addWidget(m_blackTile, 0, 2);
    layout->addLayout(backgroundRow);

    layout->addSpacing(10);
    layout->addWidget(sectionLabel(tr("Canvas"), this));

    auto *sizeRow = new QHBoxLayout();
    sizeRow->setSpacing(8);
    m_sizeLabel = new QLabel(QStringLiteral("1080 x 1080"), this);
    m_sizeLabel->setObjectName(QStringLiteral("toolValue"));
    sizeRow->addWidget(m_sizeLabel, 1);

    auto *resizeButton = new QPushButton(tr("Resize"), this);
    resizeButton->setCursor(Qt::PointingHandCursor);
    connect(resizeButton, &QPushButton::clicked, this, &CanvasPanel::resizeRequested);
    sizeRow->addWidget(resizeButton);
    layout->addLayout(sizeRow);

    layout->addSpacing(10);
    layout->addWidget(sectionLabel(tr("Guides"), this));

    auto *guidesRow = new QHBoxLayout();
    guidesRow->setSpacing(8);

    m_gridButton = new QToolButton(this);
    m_gridButton->setObjectName(QStringLiteral("guideToggle"));
    m_gridButton->setText(tr("Grid"));
    m_gridButton->setCheckable(true);
    m_gridButton->setCursor(Qt::PointingHandCursor);
    m_gridButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_gridButton->setFixedHeight(30);
    guidesRow->addWidget(m_gridButton);

    m_rulersButton = new QToolButton(this);
    m_rulersButton->setObjectName(QStringLiteral("guideToggle"));
    m_rulersButton->setText(tr("Rulers"));
    m_rulersButton->setCheckable(true);
    m_rulersButton->setCursor(Qt::PointingHandCursor);
    m_rulersButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_rulersButton->setFixedHeight(30);
    guidesRow->addWidget(m_rulersButton);

    connect(m_gridButton, &QToolButton::toggled, this, [this](bool checked) {
        if (!m_updating) {
            emit gridToggled(checked);
        }
    });
    connect(m_rulersButton, &QToolButton::toggled, this, [this](bool checked) {
        if (!m_updating) {
            emit rulersToggled(checked);
        }
    });

    layout->addLayout(guidesRow);
    layout->addStretch();

    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, &CanvasPanel::refreshTiles);

    setBackground(Background::Transparent);
}

QToolButton *CanvasPanel::createBackgroundTile(Background background, const QString &text)
{
    auto *tile = new QToolButton(this);
    tile->setObjectName(QStringLiteral("canvasTile"));
    tile->setText(text);
    tile->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    tile->setIconSize(QSize(54, 30));
    tile->setIcon(tilePixmap(background));
    tile->setCheckable(true);
    tile->setCursor(Qt::PointingHandCursor);
    tile->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    tile->setFixedHeight(64);

    connect(tile, &QToolButton::clicked, this, [this, background]() {
        if (m_updating) {
            return;
        }
        setBackground(background);
        emit backgroundChanged(background);
    });

    return tile;
}

QPixmap CanvasPanel::tilePixmap(Background background) const
{
    QPixmap pixmap(108, 60);
    pixmap.setDevicePixelRatio(2.0);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF tile(0.5, 0.5, 53.0, 29.0);
    QPainterPath clip;
    clip.addRoundedRect(tile, 4, 4);
    painter.setClipPath(clip);

    if (background == Background::White) {
        painter.fillRect(tile, QColor(252, 252, 250));
    } else if (background == Background::Black) {
        painter.fillRect(tile, QColor(15, 16, 18));
    } else {
        painter.fillRect(tile, QColor(243, 243, 240));
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(220, 221, 225));
        for (int y = 0; y < 30; y += 6) {
            for (int x = 0; x < 54; x += 6) {
                if (((x / 6) + (y / 6)) % 2 == 0) {
                    painter.drawRect(QRect(x, y, 6, 6));
                }
            }
        }
    }

    painter.setClipping(false);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(ThemeManager::instance()->borderColor(), 1));
    painter.drawRoundedRect(tile, 4, 4);
    painter.end();

    return pixmap;
}

void CanvasPanel::refreshTiles()
{
    m_transparentTile->setIcon(tilePixmap(Background::Transparent));
    m_whiteTile->setIcon(tilePixmap(Background::White));
    m_blackTile->setIcon(tilePixmap(Background::Black));
}

void CanvasPanel::setCanvasSize(const QSize &size)
{
    m_sizeLabel->setText(QStringLiteral("%1 x %2").arg(size.width()).arg(size.height()));
}

void CanvasPanel::setBackground(Background background)
{
    m_background = background;
    m_updating = true;

    if (background == Background::Transparent) {
        m_transparentTile->setChecked(true);
    } else if (background == Background::White) {
        m_whiteTile->setChecked(true);
    } else {
        m_blackTile->setChecked(true);
    }

    m_updating = false;
}

void CanvasPanel::setGridVisible(bool visible)
{
    m_updating = true;
    m_gridButton->setChecked(visible);
    m_updating = false;
}

void CanvasPanel::setRulersVisible(bool visible)
{
    m_updating = true;
    m_rulersButton->setChecked(visible);
    m_updating = false;
}

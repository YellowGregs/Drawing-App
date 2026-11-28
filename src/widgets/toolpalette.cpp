#include "toolpalette.h"

#include <QAction>
#include <QFrame>
#include <QGridLayout>
#include <QToolButton>

ToolPalette::ToolPalette(QWidget *parent)
    : QWidget(parent)
    , m_grid(new QGridLayout(this))
{
    setObjectName(QStringLiteral("toolPalette"));
    m_separatorsVisible = true;
    setAttribute(Qt::WA_StyledBackground, true);
    m_grid->setContentsMargins(6, 6, 6, 6);
    m_grid->setSpacing(4);
    m_grid->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
}

void ToolPalette::addTool(QAction *action)
{
    m_entries.append(action);
    rebuild();
}

void ToolPalette::addSeparator()
{
    m_entries.append(nullptr);
    rebuild();
}

void ToolPalette::setSeparatorsVisible(bool visible)
{
    if (m_separatorsVisible == visible) {
        return;
    }
    m_separatorsVisible = visible;
    rebuild();
}

void ToolPalette::setColumns(int columns)
{
    const int clamped = qBound(1, columns, 12);
    if (m_columns == clamped) {
        return;
    }
    m_columns = clamped;
    rebuild();
}

void ToolPalette::setButtonSize(int size)
{
    const int clamped = qBound(28, size, 64);
    if (m_buttonSize == clamped) {
        return;
    }
    m_buttonSize = clamped;
    rebuild();
}

void ToolPalette::rebuild()
{
    while (QLayoutItem *item = m_grid->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    int row = 0;
    int column = 0;

    for (QAction *action : m_entries) {
        if (!action) {
            if (!m_separatorsVisible) {
                continue;
            }
            if (column != 0) {
                ++row;
                column = 0;
            }
            auto *line = new QFrame(this);
            line->setObjectName(QStringLiteral("railSeparator"));
            line->setFrameShape(QFrame::HLine);
            line->setFixedHeight(1);
            m_grid->addWidget(line, row, 0, 1, m_columns);
            ++row;
            continue;
        }

        auto *button = new QToolButton(this);
        button->setDefaultAction(action);
        button->setFixedSize(m_buttonSize, m_buttonSize);
        button->setIconSize(QSize(m_buttonSize - 18, m_buttonSize - 18));
        button->setAutoRaise(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setFocusPolicy(Qt::NoFocus);
        button->setToolButtonStyle(Qt::ToolButtonIconOnly);
        m_grid->addWidget(button, row, column);

        ++column;
        if (column >= m_columns) {
            column = 0;
            ++row;
        }
    }
}

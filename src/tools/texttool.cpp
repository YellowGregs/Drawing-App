#include "texttool.h"
#include "../canvas.h"
#include <QInputDialog>
#include <QLineEdit>

TextTool::TextTool(Canvas *canvas, QObject *parent)
    : Tool(canvas, parent)
    , m_font("Segoe UI", 24)
{
}

void TextTool::mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    if (event->button() != Qt::LeftButton) {
        return;
    }

    m_textPosition = pos;

    bool ok = false;
    QString initialText = m_canvas->selectedText();
    if (initialText.isEmpty()) {
        initialText = m_text.isEmpty() ? tr("New Text") : m_text;
    }
    const QString text = QInputDialog::getText(nullptr, tr("Enter Text"),
                                               tr("Text:"), QLineEdit::Normal,
                                               initialText, &ok);

    if (!ok || text.trimmed().isEmpty()) {
        return;
    }

    m_text = text;

    if (m_canvas->selectItemAt(pos)) {
        if (!m_canvas->editSelectedText(m_text, m_font)) {
            m_canvas->addTextItem(m_textPosition, m_text, m_font, m_canvas->getPrimaryColor(), m_opacity, m_alignment);
        }
    } else {
        m_canvas->addTextItem(m_textPosition, m_text, m_font, m_canvas->getPrimaryColor(), m_opacity, m_alignment);
    }
}

void TextTool::mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    // Not used for text tool
}

void TextTool::mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure)
{
    // Not used for text tool
}

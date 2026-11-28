#ifndef TEXTTOOL_H
#define TEXTTOOL_H

#include "tool.h"
#include <QFont>

class TextTool : public Tool
{
    Q_OBJECT

public:
    explicit TextTool(Canvas *canvas, QObject *parent = nullptr);
    
    void mousePressEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    void mouseMoveEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    void mouseReleaseEvent(QMouseEvent *event, const QPoint &pos, qreal pressure) override;
    
    QString getName() const override { return tr("Text"); }
    
    void setFont(const QFont &font) { m_font = font; emit propertyChanged(); }
    QFont getFont() const { return m_font; }
    
    void setText(const QString &text) { m_text = text; emit propertyChanged(); }
    QString getText() const { return m_text; }

    void setAlignment(Qt::Alignment alignment) { m_alignment = alignment; }
    Qt::Alignment getAlignment() const { return m_alignment; }

private:
    QFont m_font;
    QString m_text;
    QPoint m_textPosition;
    Qt::Alignment m_alignment = Qt::AlignLeft;
};

#endif // TEXTTOOL_H

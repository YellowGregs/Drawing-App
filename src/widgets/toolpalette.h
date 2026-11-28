#ifndef TOOLPALETTE_H
#define TOOLPALETTE_H

#include <QList>
#include <QWidget>

class QAction;
class QGridLayout;

class ToolPalette : public QWidget
{
    Q_OBJECT

public:
    explicit ToolPalette(QWidget *parent = nullptr);

    void addTool(QAction *action);
    void addSeparator();
    void setColumns(int columns);
    void setButtonSize(int size);
    void setSeparatorsVisible(bool visible);

private:
    void rebuild();

    QList<QAction *> m_entries;
    QGridLayout *m_grid;
    int m_columns = 1;
    int m_buttonSize = 40;
    bool m_separatorsVisible = true;
};

#endif

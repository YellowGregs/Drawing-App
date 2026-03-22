#include "shortcutsdialog.h"
#include "../thememanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QDialogButtonBox>

ShortcutsDialog::ShortcutsDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Keyboard Shortcuts"));
    resize(500, 600);
    setupUI();
}

void ShortcutsDialog::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(16);

    QLabel *titleLabel = new QLabel(tr("Keyboard Shortcuts"), this);
    QFont titleFont = titleLabel->font();
    titleFont.setBold(true);
    titleFont.setPointSize(14);
    titleLabel->setFont(titleFont);
    titleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel);

    QTableWidget *table = new QTableWidget(this);
    table->setColumnCount(2);
    table->setHorizontalHeaderLabels(QStringList() << tr("Shortcut") << tr("Description"));
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);

    struct ShortcutInfo {
        QString shortcut;
        QString description;
        QString category;
    };

    QList<ShortcutInfo> shortcuts = {
        // File
        {"Ctrl+N", tr("New document"), tr("File")},
        {"Ctrl+O", tr("Open file"), tr("File")},
        {"Ctrl+S", tr("Save"), tr("File")},
        {"Ctrl+Shift+S", tr("Save As"), tr("File")},
        {"Ctrl+P", tr("Print"), tr("File")},

        // Edit
        {"Ctrl+Z", tr("Undo"), tr("Edit")},
        {"Ctrl+Y", tr("Redo"), tr("Edit")},
        {"Ctrl+X", tr("Cut"), tr("Edit")},
        {"Ctrl+C", tr("Copy"), tr("Edit")},
        {"Ctrl+V", tr("Paste"), tr("Edit")},
        {"Ctrl+A", tr("Select All"), tr("Edit")},
        {"Ctrl+D", tr("Deselect"), tr("Edit")},

        // View
        {"Ctrl++", tr("Zoom In"), tr("View")},
        {"Ctrl+-", tr("Zoom Out"), tr("View")},
        {"Ctrl+0", tr("Zoom to Fit"), tr("View")},
        {"Ctrl+1", tr("Actual Size"), tr("View")},
        {"Space+Drag", tr("Pan Canvas"), tr("View")},
        {"Ctrl+Wheel", tr("Zoom"), tr("View")},

        // Tools
        {"B", tr("Brush Tool"), tr("Tools")},
        {"P", tr("Pen Tool"), tr("Tools")},
        {"N", tr("Pencil Tool"), tr("Tools")},
        {"E", tr("Eraser Tool"), tr("Tools")},
        {"L", tr("Line Tool"), tr("Tools")},
        {"R", tr("Rectangle Tool"), tr("Tools")},
        {"O", tr("Ellipse Tool"), tr("Tools")},
        {"Y", tr("Polygon Tool"), tr("Tools")},
        {"S", tr("Select Tool"), tr("Tools")},
        {"T", tr("Text Tool"), tr("Tools")},
        {"F", tr("Fill Tool"), tr("Tools")},
        {"A", tr("Spray Tool"), tr("Tools")},
        {"C", tr("Calligraphy Tool"), tr("Tools")},

        // Brush
        {"[", tr("Decrease Brush Size"), tr("Brush")},
        {"]", tr("Increase Brush Size"), tr("Brush")},
        {"Shift+[", tr("Decrease Brush Hardness"), tr("Brush")},
        {"Shift+]", tr("Increase Brush Hardness"), tr("Brush")},
        {"1-9", tr("Set Brush Opacity (10%-90%)"), tr("Brush")},
        {"0", tr("Set Brush Opacity (100%)"), tr("Brush")},

        // Layer
        {"Ctrl+Shift+N", tr("New Layer"), tr("Layer")},
        {"Ctrl+E", tr("Merge Down"), tr("Layer")},
        {"Ctrl+Shift+E", tr("Merge All Visible"), tr("Layer")},
        {"Ctrl+Shift+F", tr("Flatten Image"), tr("Layer")},
        {"Ctrl+G", tr("Group Layers"), tr("Layer")},
        {"Ctrl+Shift+G", tr("Ungroup Layers"), tr("Layer")},

        // Navigation
        {"Ctrl+Tab", tr("Next Layer"), tr("Navigation")},
        {"Ctrl+Shift+Tab", tr("Previous Layer"), tr("Navigation")},
        {"Home", tr("First Layer"), tr("Navigation")},
        {"End", tr("Last Layer"), tr("Navigation")},

        // Misc
        {"F1", tr("Help"), tr("Help")},
        {"Ctrl+K", tr("Keyboard Shortcuts"), tr("Help")},
        {"Ctrl+,", tr("Preferences"), tr("Settings")},
    };

    QSet<QString> categories;
    for (const auto &s : shortcuts) {
        categories.insert(s.category);
    }

    table->setRowCount(shortcuts.size() + categories.size());

    int row = 0;
    QString currentCategory;
    for (const auto &s : shortcuts) {
        if (s.category != currentCategory) {
            currentCategory = s.category;
            QTableWidgetItem *catItem = new QTableWidgetItem(s.category);
            QFont catFont = catItem->font();
            catFont.setBold(true);
            catFont.setPointSize(11);
            catItem->setFont(catFont);
            catItem->setBackground(ThemeManager::instance()->accentColor().lighter(150));
            catItem->setForeground(ThemeManager::instance()->textColor());
            table->setItem(row, 0, catItem);
            table->setSpan(row, 0, 1, 2);
            row++;
        }

        QTableWidgetItem *shortcutItem = new QTableWidgetItem(s.shortcut);
        QFont scFont = shortcutItem->font();
        scFont.setFamily("Consolas, Monaco, monospace");
        shortcutItem->setFont(scFont);
        shortcutItem->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *descItem = new QTableWidgetItem(s.description);

        table->setItem(row, 0, shortcutItem);
        table->setItem(row, 1, descItem);
        row++;
    }

    mainLayout->addWidget(table);

    // Buttons
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    mainLayout->addWidget(buttonBox);
}

#include "shortcutsdialog.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

ShortcutsDialog::ShortcutsDialog(const QList<QPair<QString, QList<QKeySequence>>> &shortcuts,
                                 const QList<QList<QKeySequence>> &defaults,
                                 QWidget *parent)
    : QDialog(parent)
    , m_shortcuts(shortcuts)
    , m_defaults(defaults)
{
    setWindowTitle(tr("Keyboard Shortcuts"));
    resize(640, 640);
    setupUI();
}

void ShortcutsDialog::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    QLabel *titleLabel = new QLabel(tr("Keyboard Shortcuts"), this);
    QFont titleFont = titleLabel->font();
    titleFont.setBold(true);
    titleFont.setPointSize(14);
    titleLabel->setFont(titleFont);
    mainLayout->addWidget(titleLabel);

    QLabel *hintLabel = new QLabel(tr("Click a field and press the keys you want. The alternate column is optional and is kept alongside the first shortcut. Leave both blank to remove the shortcut."), this);
    hintLabel->setWordWrap(true);
    mainLayout->addWidget(hintLabel);

    QTableWidget *table = new QTableWidget(this);
    table->setColumnCount(3);
    table->setHorizontalHeaderLabels(QStringList() << tr("Action") << tr("Shortcut") << tr("Alternate"));
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table->verticalHeader()->setVisible(false);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setRowCount(m_shortcuts.size());

    const auto addEditor = [this, table](int row, int column, const QKeySequence &sequence) {
        auto *editor = new QKeySequenceEdit(sequence, table);
        editor->setMaximumSequenceLength(1);
        editor->setClearButtonEnabled(true);
        editor->setMinimumWidth(150);

        QWidget *holder = new QWidget(table);
        QHBoxLayout *holderLayout = new QHBoxLayout(holder);
        holderLayout->setContentsMargins(4, 2, 4, 2);
        holderLayout->addWidget(editor);
        table->setCellWidget(row, column, holder);
        return editor;
    };

    for (int row = 0; row < m_shortcuts.size(); ++row) {
        const QList<QKeySequence> sequences = m_shortcuts.at(row).second;
        table->setItem(row, 0, new QTableWidgetItem(m_shortcuts.at(row).first));
        m_primaryEditors.append(addEditor(row, 1, sequences.value(0)));
        m_alternateEditors.append(addEditor(row, 2, sequences.value(1)));
        table->setRowHeight(row, 34);
    }

    mainLayout->addWidget(table, 1);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    QPushButton *resetButton = buttonBox->addButton(tr("Reset to Defaults"), QDialogButtonBox::ResetRole);
    connect(resetButton, &QPushButton::clicked, this, &ShortcutsDialog::resetToDefaults);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &ShortcutsDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttonBox);
}

void ShortcutsDialog::resetToDefaults()
{
    for (int i = 0; i < m_primaryEditors.size() && i < m_defaults.size(); ++i) {
        const QList<QKeySequence> sequences = m_defaults.at(i);
        m_primaryEditors.at(i)->setKeySequence(sequences.value(0));
        m_alternateEditors.at(i)->setKeySequence(sequences.value(1));
    }
}

QList<QList<QKeySequence>> ShortcutsDialog::keySequences() const
{
    QList<QList<QKeySequence>> result;
    result.reserve(m_primaryEditors.size());

    for (int i = 0; i < m_primaryEditors.size(); ++i) {
        QList<QKeySequence> sequences;
        const QKeySequence primary = m_primaryEditors.at(i)->keySequence();
        const QKeySequence alternate = m_alternateEditors.at(i)->keySequence();
        if (!primary.isEmpty()) {
            sequences.append(primary);
        }
        if (!alternate.isEmpty() && alternate != primary) {
            sequences.append(alternate);
        }
        result.append(sequences);
    }

    return result;
}

void ShortcutsDialog::accept()
{
    QHash<QString, QString> used;
    for (int i = 0; i < m_primaryEditors.size(); ++i) {
        const QList<QKeySequence> sequences = QList<QKeySequence>()
            << m_primaryEditors.at(i)->keySequence()
            << m_alternateEditors.at(i)->keySequence();
        for (const QKeySequence &sequence : sequences) {
            if (sequence.isEmpty()) {
                continue;
            }

            const QString portable = sequence.toString(QKeySequence::PortableText);
            if (used.contains(portable)) {
                QMessageBox::warning(this, tr("Shortcut Conflict"),
                                     tr("%1 is already assigned to %2.")
                                         .arg(sequence.toString(QKeySequence::NativeText), used.value(portable)));
                return;
            }
            used.insert(portable, m_shortcuts.at(i).first);
        }
    }

    QDialog::accept();
}

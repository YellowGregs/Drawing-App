#ifndef SHORTCUTSDIALOG_H
#define SHORTCUTSDIALOG_H

#include <QDialog>
#include <QKeySequence>
#include <QList>
#include <QPair>

class QKeySequenceEdit;

class ShortcutsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ShortcutsDialog(const QList<QPair<QString, QList<QKeySequence>>> &shortcuts,
                             const QList<QList<QKeySequence>> &defaults,
                             QWidget *parent = nullptr);

    QList<QList<QKeySequence>> keySequences() const;

public slots:
    void accept() override;

private:
    void setupUI();
    void resetToDefaults();

    QList<QPair<QString, QList<QKeySequence>>> m_shortcuts;
    QList<QList<QKeySequence>> m_defaults;
    QList<QKeySequenceEdit *> m_primaryEditors;
    QList<QKeySequenceEdit *> m_alternateEditors;
};

#endif // SHORTCUTSDIALOG_H

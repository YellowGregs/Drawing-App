#include "thememanager.h"

#include <QApplication>
#include <QFontDatabase>
#include <QPalette>
#include <QStyle>

ThemeManager *ThemeManager::s_instance = nullptr;

ThemeManager *ThemeManager::instance()
{
    if (!s_instance) {
        s_instance = new ThemeManager();
    }
    return s_instance;
}

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
    , m_currentTheme(DarkTheme)
    , m_accentColor(QColor(210, 73, 47))
{
    resolveFonts();
}

bool ThemeManager::resolveDark() const
{
    if (m_currentTheme == LightTheme) {
        return false;
    }
    if (m_currentTheme == DarkTheme) {
        return true;
    }

    const QColor window = QApplication::palette().color(QPalette::Window);
    return window.lightness() < 128;
}

bool ThemeManager::isDark() const
{
    return resolveDark();
}

void ThemeManager::resolveFonts()
{
    const QStringList families = QFontDatabase::families();

    m_displayFont = QStringLiteral("Segoe UI");
    for (const QString &candidate : {QStringLiteral("Bahnschrift"), QStringLiteral("DIN Alternate"), QStringLiteral("Archivo"), QStringLiteral("DejaVu Sans")}) {
        if (families.contains(candidate)) {
            m_displayFont = candidate;
            break;
        }
    }

    m_monoFont = QStringLiteral("Consolas");
    for (const QString &candidate : {QStringLiteral("Cascadia Mono"), QStringLiteral("JetBrains Mono"), QStringLiteral("Consolas"), QStringLiteral("DejaVu Sans Mono")}) {
        if (families.contains(candidate)) {
            m_monoFont = candidate;
            break;
        }
    }
}

QString ThemeManager::displayFontFamily() const
{
    return m_displayFont;
}

QString ThemeManager::monoFontFamily() const
{
    return m_monoFont;
}

void ThemeManager::setTheme(Theme theme)
{
    const bool changed = m_currentTheme != theme;
    m_currentTheme = theme;
    applyTheme();

    if (changed || theme == SystemTheme) {
        emit themeChanged(theme);
    }
}

void ThemeManager::setAccentColor(const QColor &color)
{
    if (!color.isValid() || m_accentColor == color) {
        return;
    }

    m_accentColor = color;
    applyTheme();
    emit accentColorChanged(color);
    emit themeChanged(m_currentTheme);
}

QColor ThemeManager::backgroundColor() const
{
    return isDark() ? QColor(16, 18, 20) : QColor(233, 235, 236);
}

QColor ThemeManager::surfaceColor() const
{
    return isDark() ? QColor(22, 25, 28) : QColor(255, 255, 255);
}

QColor ThemeManager::raisedColor() const
{
    return isDark() ? QColor(29, 33, 37) : QColor(244, 245, 246);
}

QColor ThemeManager::cardColor() const
{
    return raisedColor();
}

QColor ThemeManager::borderColor() const
{
    return isDark() ? QColor(38, 43, 48) : QColor(213, 216, 219);
}

QColor ThemeManager::hairlineColor() const
{
    return isDark() ? QColor(44, 50, 56) : QColor(224, 226, 229);
}

QColor ThemeManager::textColor() const
{
    return isDark() ? QColor(234, 231, 225) : QColor(22, 24, 26);
}

QColor ThemeManager::textSecondaryColor() const
{
    return isDark() ? QColor(139, 145, 152) : QColor(94, 100, 107);
}

QColor ThemeManager::highlightColor() const
{
    return m_accentColor;
}

QColor ThemeManager::canvasBackdrop() const
{
    return isDark() ? QColor(8, 9, 10) : QColor(205, 209, 213);
}

QColor ThemeManager::paperColor() const
{
    return QColor(246, 243, 236);
}

QColor ThemeManager::channelColor(int channel) const
{
    if (channel == 0) {
        return QColor(210, 73, 47);
    }
    if (channel == 1) {
        return QColor(79, 163, 107);
    }
    return QColor(76, 127, 209);
}

void ThemeManager::applyTheme()
{
    const QColor background = backgroundColor();
    const QColor surface = surfaceColor();
    const QColor raised = raisedColor();
    const QColor border = borderColor();
    const QColor hairline = hairlineColor();
    const QColor text = textColor();
    const QColor muted = textSecondaryColor();
    const QColor accent = m_accentColor;
    const QColor accentHover = accent.lighter(115);
    const QColor pressed = isDark() ? QColor(35, 40, 45) : QColor(228, 230, 233);
    const QColor track = isDark() ? QColor(58, 64, 71) : QColor(198, 203, 208);

    QPalette palette;
    palette.setColor(QPalette::Window, background);
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::Base, surface);
    palette.setColor(QPalette::AlternateBase, raised);
    palette.setColor(QPalette::ToolTipBase, surface);
    palette.setColor(QPalette::ToolTipText, text);
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::Button, raised);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::BrightText, Qt::red);
    palette.setColor(QPalette::Highlight, accent);
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::Link, accent);
    palette.setColor(QPalette::Disabled, QPalette::WindowText, muted);
    palette.setColor(QPalette::Disabled, QPalette::Text, muted);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, muted);

    if (m_currentTheme == SystemTheme) {
        const QPalette system = QApplication::style()->standardPalette();
        palette.setColor(QPalette::Window, system.color(QPalette::Window));
        palette.setColor(QPalette::WindowText, system.color(QPalette::WindowText));
        palette.setColor(QPalette::Base, system.color(QPalette::Base));
        palette.setColor(QPalette::AlternateBase, system.color(QPalette::AlternateBase));
        palette.setColor(QPalette::Text, system.color(QPalette::Text));
        palette.setColor(QPalette::Button, system.color(QPalette::Button));
        palette.setColor(QPalette::ButtonText, system.color(QPalette::ButtonText));
    }

    qApp->setPalette(palette);

    QString sheet = QStringLiteral(R"QSS(
QWidget { color: @text; }
QMainWindow, QDialog { background: @bg; }
QToolTip { background: @surface; color: @text; border: 1px solid @border; padding: 5px 7px; border-radius: 4px; }

QMenuBar { background: @surface; border-bottom: 1px solid @border; }
QMenuBar::item { background: transparent; padding: 6px 10px; }
QMenuBar::item:selected { background: @raised; }
QMenu { background: @surface; border: 1px solid @border; border-radius: 8px; padding: 6px; }
QMenu::item { padding: 7px 26px 7px 12px; border-radius: 4px; }
QMenu::item:selected { background: @raised; color: @text; }
QMenu::item:disabled { color: @muted; }
QMenu::separator { height: 1px; background: @border; margin: 5px 8px; }

QToolBar { background: @surface; border: none; spacing: 6px; padding: 6px 10px; }
QToolBar#mainToolBar { border-bottom: 1px solid @border; }
QToolBar::separator { width: 1px; background: @border; margin: 8px 2px; }
QToolBar QToolButton { background: transparent; border: 1px solid transparent; border-radius: 5px; padding: 4px; }
QToolBar QToolButton:hover { background: @raised; border-color: @border; }
QToolBar QToolButton:pressed { background: @pressed; }
QToolBar QToolButton:checked { background: @accent; border-color: @accent; }

QWidget#titleBar { background: @surface; border-bottom: 1px solid @border; }
QLabel#titleApp { font-family: "@display"; font-size: 13px; font-weight: 600; color: @text; }
QLabel#titleVersion { font-family: "@mono"; font-size: 9px; color: @muted; }
QLabel#titleText { font-family: "@display"; font-size: 12px; color: @muted; }
QFrame#titleDivider { background: @border; border: none; }
QWidget#titleBar QMenuBar { background: transparent; border: none; padding: 0; }
QWidget#titleBar QMenuBar::item { padding: 5px 8px; border-radius: 4px; font-family: "@display"; font-size: 12px; color: @text; }
QWidget#titleBar QMenuBar::item:selected { background: @raised; }
QToolButton#windowButton, QToolButton#windowCloseButton { background: transparent; border: none; border-radius: 0; padding: 0; }
QToolButton#windowButton:hover, QToolButton#windowCloseButton:hover { background: @raised; }
QToolButton#windowButton:pressed { background: @pressed; }
QToolButton#windowCloseButton:hover { background: #C43B2A; }
QToolButton#windowCloseButton:pressed { background: #A93224; }

QFrame#headerDivider, QFrame#segmentDivider { background: @border; border: none; }
QFrame#fileGroup { background: @raised; border: 1px solid @track; border-radius: 6px; }
QFrame#fileGroup QToolButton { border: none; border-radius: 4px; padding: 4px; }
QFrame#fileGroup QToolButton:hover { background: @surface; }
QFrame#fileGroup QToolButton:pressed { background: @pressed; }

QToolButton { background: transparent; border: 1px solid transparent; border-radius: 5px; padding: 3px; }
QToolButton:hover { background: @raised; border-color: @border; }
QToolButton#menuButton { border: 1px solid @border; border-radius: 6px; padding: 5px 8px; font-family: "@display"; font-size: 12px; }
QToolButton#menuButton:hover { background: @raised; }
QToolButton#menuButton::menu-indicator { image: none; width: 0; }
QToolButton#panelToggle:checked { background: @raised; border: 1px solid @accent; }

QLabel#brandName { font-family: "@display"; font-size: 14px; font-weight: 600; color: @text; }
QLabel#brandMeta { font-family: "@mono"; font-size: 10px; color: @muted; }
QLabel#toolValue { font-family: "@mono"; font-size: 11px; color: @muted; }
QLabel#sectionLabel { font-family: "@display"; font-size: 11px; color: @muted; }
QLabel#panelHint { color: @muted; }

QWidget#toolPalette { background: @surface; border-right: 1px solid @border; }
QFrame#railSeparator { background: @border; border: none; }
QWidget#toolPalette QToolButton { border-radius: 6px; padding: 6px; }
QWidget#toolPalette QToolButton:hover { background: @raised; }
QWidget#toolPalette QToolButton:checked { background: @accent; border-color: @accent; }

QDockWidget { color: @muted; }
QDockWidget::title { background: @surface; padding: 6px 10px; }
QDockWidget::close-button, QDockWidget::float-button { background: transparent; border: none; }
QTabBar::tab { background: transparent; color: @muted; padding: 10px 12px; border: none; border-bottom: 2px solid transparent; font-family: "@display"; font-size: 12px; }
QTabBar::tab:selected { color: @text; border-bottom-color: @accent; }
QTabBar::tab:hover:!selected { color: @text; }
QWidget#panelTabs { background: @surface; border-bottom: 1px solid @border; }
QToolButton#panelTab { background: transparent; border: none; border-bottom: 2px solid transparent; border-radius: 0; padding: 7px 4px; font-family: "@display"; font-size: 12px; color: @muted; }
QToolButton#panelTab:hover { color: @text; background: @raised; }
QToolButton#panelTab:checked { color: @text; border-bottom: 2px solid @accent; background: transparent; }
QToolButton#canvasTile { background: transparent; border: 1px solid @border; border-radius: 6px; padding: 4px; font-family: "@display"; font-size: 10px; color: @muted; }
QToolButton#canvasTile:hover { border-color: @track; color: @text; }
QToolButton#canvasTile:checked { border: 1px solid @accent; background: @raised; color: @text; }
QToolButton#guideToggle { background: transparent; border: 1px solid @border; border-radius: 5px; font-family: "@display"; font-size: 11px; color: @muted; }
QToolButton#guideToggle:hover { border-color: @track; color: @text; }
QToolButton#guideToggle:checked { border-color: @accent; color: @text; background: @raised; }

QStatusBar { background: @surface; border-top: 1px solid @border; color: @muted; }
QStatusBar::item { border: none; }
QStatusBar QLabel { font-family: "@mono"; font-size: 10px; color: @muted; padding: 0 10px; }

QSlider::groove:horizontal { height: 3px; background: @track; border-radius: 2px; }
QSlider::sub-page:horizontal { background: @accent; border-radius: 2px; }
QSlider::handle:horizontal { width: 11px; height: 11px; margin: -5px 0; border-radius: 3px; background: @text; }
QSlider::handle:horizontal:hover { background: @accentHover; }
QSlider#redSlider::sub-page:horizontal { background: #D2492F; }
QSlider#greenSlider::sub-page:horizontal { background: #4FA36B; }
QSlider#blueSlider::sub-page:horizontal { background: #4C7FD1; }
QSlider#redSlider::handle:horizontal { border: 1px solid #D2492F; background: @surface; }
QSlider#greenSlider::handle:horizontal { border: 1px solid #4FA36B; background: @surface; }
QSlider#blueSlider::handle:horizontal { border: 1px solid #4C7FD1; background: @surface; }

QSpinBox, QDoubleSpinBox, QComboBox, QLineEdit { background: @raised; border: 1px solid @border; border-radius: 5px; padding: 5px 7px; color: @text; }
QSpinBox { font-family: "@mono"; font-size: 11px; }
QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QLineEdit:focus { border-color: @accent; }
QComboBox::drop-down { border: none; width: 16px; }
QComboBox QAbstractItemView { background: @surface; border: 1px solid @border; selection-background-color: @accent; selection-color: #FFFFFF; outline: 0; padding: 4px; }

QPushButton { background: @raised; border: 1px solid @border; border-radius: 5px; padding: 6px 12px; color: @text; }
QPushButton:hover { border-color: @accent; }
QPushButton:pressed { background: @pressed; }
QPushButton:checked { background: @accent; border-color: @accent; color: #FFFFFF; }
QCheckBox { spacing: 8px; }
QGroupBox { border: none; margin-top: 24px; font-family: "@display"; font-size: 11px; color: @muted; }
QGroupBox::title { subcontrol-origin: margin; left: 0; padding: 0; }

QListWidget { background: @surface; border: 1px solid @border; border-radius: 5px; outline: 0; }
QListWidget::item { padding: 3px 5px; border-radius: 4px; border-left: 2px solid transparent; }
QListWidget::item:selected { background: @raised; color: @text; border-left: 2px solid @accent; }
QListWidget::item:hover:!selected { background: @raised; }

QScrollArea { border: none; background: transparent; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: @border; min-height: 28px; border-radius: 4px; }
QScrollBar::handle:vertical:hover { background: @muted; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: @border; min-width: 28px; border-radius: 4px; }
QScrollBar::handle:horizontal:hover { background: @muted; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QMainWindow::separator { background: @border; width: 1px; height: 1px; }
)QSS");

    sheet.replace(QStringLiteral("@bg"), background.name());
    sheet.replace(QStringLiteral("@surface"), surface.name());
    sheet.replace(QStringLiteral("@raised"), raised.name());
    sheet.replace(QStringLiteral("@border"), border.name());
    sheet.replace(QStringLiteral("@hairline"), hairline.name());
    sheet.replace(QStringLiteral("@text"), text.name());
    sheet.replace(QStringLiteral("@muted"), muted.name());
    sheet.replace(QStringLiteral("@accentHover"), accentHover.name());
    sheet.replace(QStringLiteral("@accent"), accent.name());
    sheet.replace(QStringLiteral("@pressed"), pressed.name());
    sheet.replace(QStringLiteral("@track"), track.name());
    sheet.replace(QStringLiteral("@display"), m_displayFont);
    sheet.replace(QStringLiteral("@mono"), m_monoFont);

    qApp->setStyleSheet(sheet);
}

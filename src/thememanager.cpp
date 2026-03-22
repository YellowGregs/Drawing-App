#include "thememanager.h"
#include <QApplication>
#include <QStyleFactory>
#include <QPalette>
#include <QStyle>

ThemeManager *ThemeManager::s_instance = nullptr;

ThemeManager* ThemeManager::instance()
{
    if (!s_instance) {
        s_instance = new ThemeManager();
    }
    return s_instance;
}

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
    , m_currentTheme(DarkTheme)
    , m_accentColor(QColor(0, 120, 215))
{
}

void ThemeManager::setTheme(Theme theme)
{
    if (m_currentTheme == theme) return;

    m_currentTheme = theme;

    switch (theme) {
    case DarkTheme:
        applyDarkTheme();
        break;
    case LightTheme:
        applyLightTheme();
        break;
    case SystemTheme:
        applySystemTheme();
        break;
    }

    emit themeChanged(theme);
}

void ThemeManager::setAccentColor(const QColor &color)
{
    if (m_accentColor == color) return;
    m_accentColor = color;
    emit accentColorChanged(color);
    setTheme(m_currentTheme);
}

QColor ThemeManager::backgroundColor() const
{
    if (m_currentTheme == DarkTheme) {
        return QColor(30, 30, 30);
    } else {
        return QColor(245, 245, 245);
    }
}

QColor ThemeManager::surfaceColor() const
{
    if (m_currentTheme == DarkTheme) {
        return QColor(45, 45, 45);
    } else {
        return QColor(255, 255, 255);
    }
}

QColor ThemeManager::cardColor() const
{
    if (m_currentTheme == DarkTheme) {
        return QColor(55, 55, 55);
    } else {
        return QColor(250, 250, 250);
    }
}

QColor ThemeManager::borderColor() const
{
    if (m_currentTheme == DarkTheme) {
        return QColor(70, 70, 70);
    } else {
        return QColor(200, 200, 200);
    }
}

QColor ThemeManager::textColor() const
{
    if (m_currentTheme == DarkTheme) {
        return QColor(240, 240, 240);
    } else {
        return QColor(30, 30, 30);
    }
}

QColor ThemeManager::textSecondaryColor() const
{
    if (m_currentTheme == DarkTheme) {
        return QColor(160, 160, 160);
    } else {
        return QColor(100, 100, 100);
    }
}

QColor ThemeManager::highlightColor() const
{
    return m_accentColor;
}

void ThemeManager::applyDarkTheme()
{
    QPalette darkPalette;
    darkPalette.setColor(QPalette::Window, QColor(45, 45, 45));
    darkPalette.setColor(QPalette::WindowText, Qt::white);
    darkPalette.setColor(QPalette::Base, QColor(35, 35, 35));
    darkPalette.setColor(QPalette::AlternateBase, QColor(55, 55, 55));
    darkPalette.setColor(QPalette::ToolTipBase, QColor(45, 45, 45));
    darkPalette.setColor(QPalette::ToolTipText, Qt::white);
    darkPalette.setColor(QPalette::Text, Qt::white);
    darkPalette.setColor(QPalette::Button, QColor(55, 55, 55));
    darkPalette.setColor(QPalette::ButtonText, Qt::white);
    darkPalette.setColor(QPalette::BrightText, Qt::red);
    darkPalette.setColor(QPalette::Highlight, m_accentColor);
    darkPalette.setColor(QPalette::HighlightedText, Qt::white);
    darkPalette.setColor(QPalette::Link, m_accentColor.lighter());
    darkPalette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(120, 120, 120));
    darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(120, 120, 120));
    darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(120, 120, 120));

    qApp->setPalette(darkPalette);
    qApp->setStyleSheet(
        "QToolBar { background: #2d2d2d; border: none; spacing: 2px; padding: 4px; }"
        "QToolBar QToolButton { background: transparent; border: 1px solid transparent; "
        "   border-radius: 4px; padding: 4px; min-width: 28px; min-height: 28px; }"
        "QToolBar QToolButton:hover { background: #404040; border-color: #505050; }"
        "QToolBar QToolButton:checked { background: " + m_accentColor.name() + "; border-color: " + m_accentColor.darker(120).name() + "; }"
        "QToolBar QToolButton:pressed { background: #505050; }"
        "QDockWidget { titlebar-close-icon: url(none); titlebar-normal-icon: url(none); }"
        "QDockWidget::title { background: #383838; padding: 8px; }"
        "QDockWidget::close-button, QDockWidget::float-button { background: transparent; }"
        "QMenuBar { background: #2d2d2d; padding: 2px; }"
        "QMenuBar::item { background: transparent; padding: 6px 12px; }"
        "QMenuBar::item:selected { background: #404040; border-radius: 4px; }"
        "QMenu { background: #2d2d2d; border: 1px solid #404040; padding: 6px; }"
        "QMenu::item { padding: 6px 24px; border-radius: 4px; }"
        "QMenu::item:selected { background: " + m_accentColor.name() + "; }"
        "QStatusBar { background: #2d2d2d; border-top: 1px solid #404040; }"
        "QSlider::groove:horizontal { height: 4px; background: #404040; border-radius: 2px; }"
        "QSlider::handle:horizontal { width: 16px; height: 16px; margin: -6px 0; "
        "   background: " + m_accentColor.name() + "; border-radius: 8px; }"
        "QSlider::sub-page:horizontal { background: " + m_accentColor.name() + "; border-radius: 2px; }"
    );
}

void ThemeManager::applyLightTheme()
{
    QPalette lightPalette;
    lightPalette.setColor(QPalette::Window, QColor(245, 245, 245));
    lightPalette.setColor(QPalette::WindowText, QColor(30, 30, 30));
    lightPalette.setColor(QPalette::Base, QColor(255, 255, 255));
    lightPalette.setColor(QPalette::AlternateBase, QColor(240, 240, 240));
    lightPalette.setColor(QPalette::ToolTipBase, QColor(255, 255, 255));
    lightPalette.setColor(QPalette::ToolTipText, QColor(30, 30, 30));
    lightPalette.setColor(QPalette::Text, QColor(30, 30, 30));
    lightPalette.setColor(QPalette::Button, QColor(240, 240, 240));
    lightPalette.setColor(QPalette::ButtonText, QColor(30, 30, 30));
    lightPalette.setColor(QPalette::BrightText, Qt::red);
    lightPalette.setColor(QPalette::Highlight, m_accentColor);
    lightPalette.setColor(QPalette::HighlightedText, Qt::white);
    lightPalette.setColor(QPalette::Link, m_accentColor);
    lightPalette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(150, 150, 150));
    lightPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(150, 150, 150));
    lightPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(150, 150, 150));

    qApp->setPalette(lightPalette);
    qApp->setStyleSheet(
        "QToolBar { background: #f0f0f0; border: none; spacing: 2px; padding: 4px; }"
        "QToolBar QToolButton { background: transparent; border: 1px solid transparent; "
        "   border-radius: 4px; padding: 4px; min-width: 28px; min-height: 28px; }"
        "QToolBar QToolButton:hover { background: #e0e0e0; border-color: #d0d0d0; }"
        "QToolBar QToolButton:checked { background: " + m_accentColor.name() + "; border-color: " + m_accentColor.darker(120).name() + "; color: white; }"
        "QToolBar QToolButton:pressed { background: #d0d0d0; }"
        "QDockWidget::title { background: #e8e8e8; padding: 8px; }"
        "QDockWidget::close-button, QDockWidget::float-button { background: transparent; }"
        "QMenuBar { background: #f0f0f0; padding: 2px; }"
        "QMenuBar::item { background: transparent; padding: 6px 12px; }"
        "QMenuBar::item:selected { background: #e0e0e0; border-radius: 4px; }"
        "QMenu { background: #ffffff; border: 1px solid #d0d0d0; padding: 6px; }"
        "QMenu::item { padding: 6px 24px; border-radius: 4px; }"
        "QMenu::item:selected { background: " + m_accentColor.name() + "; color: white; }"
        "QStatusBar { background: #f0f0f0; border-top: 1px solid #d0d0d0; }"
        "QSlider::groove:horizontal { height: 4px; background: #d0d0d0; border-radius: 2px; }"
        "QSlider::handle:horizontal { width: 16px; height: 16px; margin: -6px 0; "
        "   background: " + m_accentColor.name() + "; border-radius: 8px; }"
        "QSlider::sub-page:horizontal { background: " + m_accentColor.name() + "; border-radius: 2px; }"
    );
}

void ThemeManager::applySystemTheme()
{
    qApp->setStyleSheet("");
    qApp->setPalette(qApp->style()->standardPalette());
}

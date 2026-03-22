#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QObject>
#include <QColor>
#include <QPalette>

class ThemeManager : public QObject
{
    Q_OBJECT

public:
    enum Theme {
        DarkTheme,
        LightTheme,
        SystemTheme
    };

    static ThemeManager* instance();

    void setTheme(Theme theme);
    Theme currentTheme() const { return m_currentTheme; }

    // Theme colors
    QColor accentColor() const { return m_accentColor; }
    void setAccentColor(const QColor &color);

    // UI Colors
    QColor backgroundColor() const;
    QColor surfaceColor() const;
    QColor cardColor() const;
    QColor borderColor() const;
    QColor textColor() const;
    QColor textSecondaryColor() const;
    QColor highlightColor() const;

signals:
    void themeChanged(Theme theme);
    void accentColorChanged(const QColor &color);

private:
    explicit ThemeManager(QObject *parent = nullptr);
    void applyDarkTheme();
    void applyLightTheme();
    void applySystemTheme();

    static ThemeManager *s_instance;
    Theme m_currentTheme;
    QColor m_accentColor;
};

#endif // THEMEMANAGER_H
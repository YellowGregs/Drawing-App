#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QColor>
#include <QObject>
#include <QPalette>
#include <QString>

class ThemeManager : public QObject
{
    Q_OBJECT

public:
    enum Theme {
        DarkTheme,
        LightTheme,
        SystemTheme
    };

    static ThemeManager *instance();

    void setTheme(Theme theme);
    Theme currentTheme() const { return m_currentTheme; }

    QColor accentColor() const { return m_accentColor; }
    void setAccentColor(const QColor &color);

    QColor backgroundColor() const;
    QColor surfaceColor() const;
    QColor raisedColor() const;
    QColor cardColor() const;
    QColor borderColor() const;
    QColor hairlineColor() const;
    QColor textColor() const;
    QColor textSecondaryColor() const;
    QColor highlightColor() const;
    QColor canvasBackdrop() const;
    QColor paperColor() const;
    QColor channelColor(int channel) const;

    QString displayFontFamily() const;
    QString monoFontFamily() const;

    bool isDark() const;

signals:
    void themeChanged(Theme theme);
    void accentColorChanged(const QColor &color);

private:
    explicit ThemeManager(QObject *parent = nullptr);
    void applyTheme();
    bool resolveDark() const;
    void resolveFonts();

    static ThemeManager *s_instance;
    Theme m_currentTheme;
    QColor m_accentColor;
    QString m_displayFont;
    QString m_monoFont;
};

#endif

#ifndef WINGUIDER_THEMEMANAGER_H
#define WINGUIDER_THEMEMANAGER_H

#include <QObject>
#include <QJsonObject>
#include <QString>

class ThemeManager : public QObject {
    Q_OBJECT

public:
    static ThemeManager &instance();

    bool loadThemeFromJson(const QString &filePath);
    void setCurrentTheme(const QString &themeName);

    [[nodiscard]] QString currentTheme() const;
    [[nodiscard]] QString styleSheet() const;

signals:
    void themeChanged();

private:
    explicit ThemeManager(QObject *parent = nullptr);

    void applyTheme();
    void setThemeObject(const QJsonObject &themeObject);
    [[nodiscard]] QJsonObject defaultTheme(const QString &themeName) const;
    [[nodiscard]] QString buildStyleSheet(const QJsonObject &themeObject) const;

    QString m_currentTheme;
    QString m_styleSheet;
};

#endif // WINGUIDER_THEMEMANAGER_H

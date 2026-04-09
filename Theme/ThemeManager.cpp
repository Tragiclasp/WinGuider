#include "Header/ThemeManager.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent) {
    setCurrentTheme(QStringLiteral("light"));
}

ThemeManager &ThemeManager::instance() {
    static ThemeManager manager;
    return manager;
}

bool ThemeManager::loadThemeFromJson(const QString &filePath) {
    QFile file(filePath);
    if (!file.exists() || !file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        return false;
    }

    setThemeObject(document.object());
    return true;
}

void ThemeManager::setCurrentTheme(const QString &themeName) {
    m_currentTheme = themeName.trimmed().toLower();
    if (m_currentTheme.isEmpty()) {
        m_currentTheme = QStringLiteral("light");
    }

    const QString fileName = m_currentTheme == QStringLiteral("dark")
        ? QStringLiteral("theme-dark.json")
        : QStringLiteral("theme-light.json");

    const QStringList candidates = {
        QDir::currentPath() + QStringLiteral("/Theme/") + fileName,
        QCoreApplication::applicationDirPath() + QStringLiteral("/Theme/") + fileName,
        QCoreApplication::applicationDirPath() + QStringLiteral("/../Theme/") + fileName
    };

    for (const QString &candidate : candidates) {
        if (loadThemeFromJson(candidate)) {
            return;
        }
    }

    setThemeObject(defaultTheme(m_currentTheme));
}

QString ThemeManager::currentTheme() const {
    return m_currentTheme;
}

QString ThemeManager::styleSheet() const {
    return m_styleSheet;
}

void ThemeManager::applyTheme() {
    if (qApp) {
        qApp->setStyleSheet(m_styleSheet);
    }
}

void ThemeManager::setThemeObject(const QJsonObject &themeObject) {
    m_styleSheet = buildStyleSheet(themeObject);
    applyTheme();
    emit themeChanged();
}

QJsonObject ThemeManager::defaultTheme(const QString &themeName) const {
    const bool dark = themeName == QStringLiteral("dark");

    return QJsonObject{
        {QStringLiteral("windowBackground"), dark ? QStringLiteral("#151A22") : QStringLiteral("#F8F9FA")},
        {QStringLiteral("panelBackground"), dark ? QStringLiteral("#1D2530") : QStringLiteral("#FFFFFF")},
        {QStringLiteral("borderColor"), dark ? QStringLiteral("#2F3C4F") : QStringLiteral("#DDE3EA")},
        {QStringLiteral("textPrimary"), dark ? QStringLiteral("#F3F7FA") : QStringLiteral("#1F2937")},
        {QStringLiteral("textSecondary"), dark ? QStringLiteral("#AAB6C5") : QStringLiteral("#6B7280")},
        {QStringLiteral("accent"), dark ? QStringLiteral("#4F8CFF") : QStringLiteral("#2563EB")},
        {QStringLiteral("accentSoft"), dark ? QStringLiteral("#233A64") : QStringLiteral("#E8F0FF")}
    };
}

QString ThemeManager::buildStyleSheet(const QJsonObject &themeObject) const {
    const QString windowBackground = themeObject.value(QStringLiteral("windowBackground")).toString(QStringLiteral("#F8F9FA"));
    const QString panelBackground = themeObject.value(QStringLiteral("panelBackground")).toString(QStringLiteral("#FFFFFF"));
    const QString borderColor = themeObject.value(QStringLiteral("borderColor")).toString(QStringLiteral("#DDE3EA"));
    const QString textPrimary = themeObject.value(QStringLiteral("textPrimary")).toString(QStringLiteral("#1F2937"));
    const QString textSecondary = themeObject.value(QStringLiteral("textSecondary")).toString(QStringLiteral("#6B7280"));
    const QString accent = themeObject.value(QStringLiteral("accent")).toString(QStringLiteral("#2563EB"));
    const QString accentSoft = themeObject.value(QStringLiteral("accentSoft")).toString(QStringLiteral("#E8F0FF"));

    return QString(
        "QMainWindow, QWidget {"
        "  background-color: %1;"
        "  color: %2;"
        "  font-family: 'Segoe UI';"
        "  font-size: 10.5pt;"
        "}"
        "QFrame#panelFrame, QFrame#cardFrame {"
        "  background-color: %3;"
        "  border: 1px solid %4;"
        "  border-radius: 16px;"
        "}"
        "QPushButton {"
        "  background-color: %3;"
        "  border: 1px solid %4;"
        "  border-radius: 10px;"
        "  padding: 8px 14px;"
        "}"
        "QPushButton:hover { border-color: %5; }"
        "QPushButton#primaryButton {"
        "  background-color: %5;"
        "  color: white;"
        "  border: none;"
        "}"
        "QPushButton#modeActiveButton {"
        "  background-color: %3;"
        "  border: 1px solid %4;"
        "}"
        "QListWidget {"
        "  background-color: transparent;"
        "  border: none;"
        "}"
        "QListWidget::item {"
        "  padding: 10px;"
        "  margin: 2px 0;"
        "  border-radius: 10px;"
        "}"
        "QListWidget::item:selected {"
        "  background-color: %6;"
        "  color: %5;"
        "}"
        "QTextEdit, QPlainTextEdit, QLineEdit {"
        "  background-color: %3;"
        "  border: 1px solid %4;"
        "  border-radius: 12px;"
        "  padding: 8px;"
        "  selection-background-color: %5;"
        "}"
        "QLabel#secondaryLabel { color: %7; }"
    ).arg(windowBackground, textPrimary, panelBackground, borderColor, accent, accentSoft, textSecondary);
}

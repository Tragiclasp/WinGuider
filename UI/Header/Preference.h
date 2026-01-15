//
// Created by homat on 2026/1/15.
//

#ifndef WINGUIDER_PREFERENCE_H
#define WINGUIDER_PREFERENCE_H

#include <QWidget>

namespace WinGuider {
    QT_BEGIN_NAMESPACE

    namespace Ui {
        class Preference;
    }

    QT_END_NAMESPACE

    class Preference final : public QWidget {
        Q_OBJECT

    public:
        explicit Preference(QWidget *parent = nullptr);
        ~Preference() override;

    private slots:
        void onApplySettings();
        void onResetSettings() const;
        void onThemeChanged(const QString &theme);

    private:
        void applyTheme() const;
        Ui::Preference *ui;
    };
} // WinGuider

#endif // WINGUIDER_PREFERENCE_H

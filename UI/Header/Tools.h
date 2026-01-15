//
// Created by homat on 2026/1/15.
//

#ifndef WINGUIDER_TOOLS_H
#define WINGUIDER_TOOLS_H

#include <QWidget>

namespace WinGuider {
    QT_BEGIN_NAMESPACE

    namespace Ui {
        class Tools;
    }

    QT_END_NAMESPACE

    class Tools final : public QWidget {
        Q_OBJECT

    public:
        explicit Tools(QWidget *parent = nullptr);
        ~Tools() override;

    private slots:
        void onScreenshotClicked() const;
        void onRecordClicked() const;
        void onSearchClicked() const;
        void onAnalyzeClicked() const;
        void onExportClicked() const;
        void onSettingsClicked() const;

    private:
        void applyTheme() const;
        Ui::Tools *ui;
    };
} // WinGuider

#endif // WINGUIDER_TOOLS_H

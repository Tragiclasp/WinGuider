//
// Created by homat on 2026/1/15.
//

#ifndef WINGUIDER_CHATAREA_H
#define WINGUIDER_CHATAREA_H

#include <QWidget>

namespace WinGuider {
    QT_BEGIN_NAMESPACE

    namespace Ui {
        class ChatArea;
    }

    QT_END_NAMESPACE

    class ChatArea final : public QWidget {
        Q_OBJECT

    public:
        explicit ChatArea(QWidget *parent = nullptr);

        ~ChatArea() override;

    private slots:
        void onSendMessage() const;

    private:
        void applyTheme() const;
        Ui::ChatArea *ui;
    };
} // WinGuider

#endif // WINGUIDER_CHATAREA_H

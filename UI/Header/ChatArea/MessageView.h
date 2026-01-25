//
// Created by homat on 2026/1/25.
//

#ifndef WINGUIDER_MESSAGEVIEW_H
#define WINGUIDER_MESSAGEVIEW_H

#include <QWidget>

namespace WinGuider {
    QT_BEGIN_NAMESPACE

    namespace Ui {
        class MessageView;
    }

    QT_END_NAMESPACE

    class MessageView : public QWidget {
        Q_OBJECT

    public:
        explicit MessageView(QWidget *parent = nullptr);

        ~MessageView() override;

    private:
        Ui::MessageView *ui;

    public:
        void clearCurrentConversation();
        void changeCurrentConversation(const QString &name);
    };
} // WinGuider

#endif //WINGUIDER_MESSAGEVIEW_H
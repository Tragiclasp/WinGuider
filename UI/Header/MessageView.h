//
// Created by homat on 2026/1/25.
//

#ifndef WINGUIDER_MESSAGEVIEW_H
#define WINGUIDER_MESSAGEVIEW_H

#include <QWidget>
#include <QStringListModel>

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

    private:
        QStringListModel *model;
        bool isStreaming;

        QString m_currentStreamingBuffer;  // 用于拼接 message.delta

    public:
        void clearCurrentConversation();
        void changeCurrentConversation(const QString &name);
        void displaySelfMessage(const QString &text);
        void startDisplayStreamingText();
        void displayStreamingDelta(const QString &delta);
        void displayTime(qint64 time);
        void showFailedInfo(const QString &text);
        void showSuccessInfo(const QString &text);
        void endDisplayStreamingText();
        void applyTheme();
    };
} // WinGuider

#endif //WINGUIDER_MESSAGEVIEW_H
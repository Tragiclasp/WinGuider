#ifndef WINGUIDER_MESSAGEVIEW_H
#define WINGUIDER_MESSAGEVIEW_H

#include <QWidget>

class QLabel;

class MessageView : public QWidget {
    Q_OBJECT

public:
    enum class Role {
        Assistant,
        User,
        System
    };

    explicit MessageView(Role role, const QString &text, QWidget *parent = nullptr);

    void setText(const QString &text);
    [[nodiscard]] QString text() const;

private:
    Role m_role;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_contentLabel = nullptr;
};

#endif // WINGUIDER_MESSAGEVIEW_H

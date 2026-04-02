#ifndef WINGUIDER_CONVERSATIONMANAGER_H
#define WINGUIDER_CONVERSATIONMANAGER_H

#include <QString>
#include <QVector>
#include <QJsonObject>

namespace WinGuider::Core::ConversationManager {

    struct Conversation {
        QString id;
        QString name;

        QJsonObject toJson() const {
            QJsonObject obj;
            obj.insert("id", id);
            obj.insert("name", name);
            return obj;
        }

        static Conversation fromJson(const QJsonObject &obj) {
            Conversation conv;
            conv.id = obj.value("id").toString();
            conv.name = obj.value("name").toString();
            return conv;
        }
    };

    struct ConversationCreateResult {
        bool success = false;
        bool remoteSynced = false;
        bool localSaved = false;
        bool dialogRecommended = false;
        QString message;
        Conversation conversation;
    };

    struct ConversationDeleteResult {
        bool success = false;
        bool remoteDeleted = false;
        bool localDeleted = false;
        bool dialogRecommended = false;
        QString message;
    };

    class ConversationManager {
    public:
        static ConversationManager &instance();

        // 加载本地存储的会话列表
        void loadConversations();

        // 保存会话列表到本地
        bool saveConversations();

        // 创建新会话
        ConversationCreateResult createConversation(const QString &bot_id, const QString &name);

        // 删除会话
        ConversationDeleteResult deleteConversation(const QString &id);

        // 获取所有会话
        QVector<Conversation> getConversations() const;

        // 根据 ID 获取会话
        Conversation getConversationById(const QString &id) const;

        // 根据名称获取会话
        Conversation getConversationByName(const QString &name) const;

    private:
        ConversationManager();

        QVector<Conversation> m_conversations;
        static ConversationManager *s_instance;

        // 本地存储文件路径
        QString getStoragePath() const;

        // 生成唯一的会话 ID
        QString generateConversationId() const;
    };

} // WinGuider::Core::ConversationManager

#endif // WINGUIDER_CONVERSATIONMANAGER_H

#include "ConversationManager.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QDebug>
#include <QDateTime>
#include <QUuid>

#include "HttpService/AIService.h"

namespace WinGuider::Core::ConversationManager {

    ConversationManager *ConversationManager::s_instance = nullptr;

    ConversationManager::ConversationManager() {
        loadConversations();
    }

    ConversationManager &ConversationManager::instance() {
        if (!s_instance) {
            s_instance = new ConversationManager();
        }
        return *s_instance;
    }

    void ConversationManager::loadConversations() {
        const QString path = getStoragePath();
        QFile file(path);

        if (!file.exists()) {
            qDebug() << "Conversation file does not exist:" << path;
            return;
        }

        if (!file.open(QIODevice::ReadOnly)) {
            qWarning() << "Failed to open conversation file:" << path;
            return;
        }

        const QByteArray data = file.readAll();
        file.close();

        QJsonParseError parseErr;
        const QJsonDocument doc = QJsonDocument::fromJson(data, &parseErr);

        if (parseErr.error != QJsonParseError::NoError) {
            qWarning() << "Failed to parse conversation file:" << parseErr.errorString();
            return;
        }

        if (!doc.isArray()) {
            qWarning() << "Conversation file is not an array";
            return;
        }

        m_conversations.clear();
        const QJsonArray arr = doc.array();
        for (const auto &val : arr) {
            if (val.isObject()) {
                m_conversations.append(Conversation::fromJson(val.toObject()));
            }
        }

        qDebug() << "Loaded" << m_conversations.size() << "conversations";
    }

    void ConversationManager::saveConversations() {
        QJsonArray arr;
        for (const auto &conv : m_conversations) {
            arr.append(conv.toJson());
        }

        const QJsonDocument doc(arr);
        const QString path = getStoragePath();

        // 确保目录存在
        if (const QDir dir(QFileInfo(path).absolutePath()); !dir.exists()) {
            dir.mkpath("./");
        }

        QFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            qWarning() << "Failed to open conversation file for writing:" << path;
            return;
        }

        file.write(doc.toJson());
        file.close();

        qDebug() << "Saved" << m_conversations.size() << "conversations to" << path;
    }

    Conversation ConversationManager::createConversation(const QString &bot_id, const QString &name) {
        // Try to create conversation via AIService API and use server-provided id
        const auto resp = WinGuider::Core::HttpService::AIService::createConversationSync(bot_id, name);

        Conversation conv;
        // Default name if not provided
        conv.name = name.isEmpty() ? ("Conversation_" + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss")) : name;

        if (!resp.data.isEmpty()) {
            QJsonParseError perr;
            if (const QJsonDocument doc = QJsonDocument::fromJson(resp.data, &perr); perr.error == QJsonParseError::NoError && doc.isObject()) {
                const QJsonObject obj = doc.object();
                if (const int code = obj.value("code").toInt(-1); code == 0 && obj.contains("data") && obj.value("data").isObject()) {
                    const QJsonObject dataObj = obj.value("data").toObject();
                    if (dataObj.contains("id") && dataObj.value("id").isString()) {
                        conv.id = dataObj.value("id").toString();
                    }
                    if (dataObj.contains("name") && dataObj.value("name").isString()) {
                        conv.name = dataObj.value("name").toString();
                    }
                } else {
                    qWarning() << "createConversation: API returned error:" << obj.value("code").toInt() << obj.value("msg").toString();
                }
            } else {
                qWarning() << "createConversation: failed to parse server response:" << perr.errorString();
            }
        } else {
            qWarning() << "createConversation: empty response body or network error:" << resp.statusCode << resp.errorString;
        }

        // If we still don't have an id, fall back to local generation
        if (conv.id.isEmpty()) conv.id = generateConversationId();

        m_conversations.append(conv);
        saveConversations();

        qDebug() << "Created conversation:" << conv.name << "(" << conv.id << ")";
        return conv;
    }

    void ConversationManager::deleteConversation(const QString &id) {
        // Attempt to delete conversation on server side first
        if (!id.isEmpty()) {
            auto resp = WinGuider::Core::HttpService::AIService::deleteConversationSync(id);
            if (!resp.data.isEmpty()) {
                QJsonParseError perr;
                const QJsonDocument doc = QJsonDocument::fromJson(resp.data, &perr);
                if (perr.error == QJsonParseError::NoError && doc.isObject()) {
                    QJsonObject obj = doc.object();
                    const int code = obj.value("code").toInt(-1);
                    if (code != 0) {
                        qWarning() << "deleteConversation: API returned error:" << code << obj.value("msg").toString();
                    }
                } else {
                    qWarning() << "deleteConversation: failed to parse server response:" << perr.errorString();
                }
            } else {
                qWarning() << "deleteConversation: empty response body or network error:" << resp.statusCode << resp.errorString;
            }
        }

        for (int i = 0; i < m_conversations.size(); ++i) {
            if (m_conversations[i].id == id) {
                m_conversations.removeAt(i);
                saveConversations();
                qDebug() << "Deleted conversation with id:" << id;
                return;
            }
        }
        qWarning() << "Conversation not found with id:" << id;
    }

    QVector<Conversation> ConversationManager::getConversations() const {
        return m_conversations;
    }

    Conversation ConversationManager::getConversationById(const QString &id) const {
        for (const auto &conv : m_conversations) {
            if (conv.id == id) {
                return conv;
            }
        }
        return Conversation{};
    }

    Conversation ConversationManager::getConversationByName(const QString &name) const {
        for (const auto &conv : m_conversations) {
            if (conv.name == name) {
                return conv;
            }
        }
        return Conversation{};
    }

    QString ConversationManager::getStoragePath() const {
        const QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        return appDataPath + "/conversations.json";
    }

    QString ConversationManager::generateConversationId() const {
        return QUuid::createUuid().toString(QUuid::WithoutBraces);
    }

} // WinGuider::Core::HttpService::AIService

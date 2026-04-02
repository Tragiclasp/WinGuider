#include "ConversationManager.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QDebug>
#include <QDateTime>
#include <QSaveFile>
#include <QUuid>

#include "HttpService/AIService.h"

namespace {
    bool isRemoteConversationAlreadyMissing(const WinGuider::Core::HttpService::HttpResponse &resp) {
        const QString details = (resp.userMessage + ' ' + resp.errorString + ' ' + QString::fromUtf8(resp.data)).toLower();
        return resp.statusCode == 404 || details.contains("not found") || details.contains(QStringLiteral("不存在"));
    }
}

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

    bool ConversationManager::saveConversations() {
        QJsonArray arr;
        for (const auto &conv : m_conversations) {
            arr.append(conv.toJson());
        }

        const QJsonDocument doc(arr);
        const QString path = getStoragePath();
        const QString dirPath = QFileInfo(path).absolutePath();

        if (!QDir().mkpath(dirPath)) {
            qWarning() << "Failed to create conversation storage directory:" << dirPath;
            return false;
        }

        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            qWarning() << "Failed to open conversation file for writing:" << path << file.errorString();
            return false;
        }

        if (file.write(doc.toJson()) == -1) {
            qWarning() << "Failed to write conversation file:" << path << file.errorString();
            file.cancelWriting();
            return false;
        }

        if (!file.commit()) {
            qWarning() << "Failed to commit conversation file:" << path << file.errorString();
            return false;
        }

        qDebug() << "Saved" << m_conversations.size() << "conversations to" << path;
        return true;
    }

    ConversationCreateResult ConversationManager::createConversation(const QString &bot_id, const QString &name) {
        ConversationCreateResult result;
        const auto resp = WinGuider::Core::HttpService::AIService::createConversationSync(bot_id, name);

        if (resp.hasError()) {
            result.message = resp.userMessage.isEmpty()
                ? QStringLiteral("Failed to create the conversation on the agent service.")
                : resp.userMessage;
            result.dialogRecommended = resp.handlingAction == WinGuider::Core::HttpService::ErrorHandlingAction::DialogRequired;
            qWarning() << "createConversation: remote request failed:" << resp.statusCode << resp.errorString << result.message;
            return result;
        }

        if (resp.data.isEmpty()) {
            result.message = QStringLiteral("The agent service returned an empty response when creating the conversation.");
            qWarning() << "createConversation: empty response body";
            return result;
        }

        QJsonParseError perr;
        const QJsonDocument doc = QJsonDocument::fromJson(resp.data, &perr);
        if (perr.error != QJsonParseError::NoError || !doc.isObject()) {
            result.message = QStringLiteral("The agent service returned invalid data when creating the conversation.");
            qWarning() << "createConversation: failed to parse server response:" << perr.errorString();
            return result;
        }

        const QJsonObject obj = doc.object();
        const int code = obj.value("code").toInt(-1);
        if (code != 0 || !obj.contains("data") || !obj.value("data").isObject()) {
            result.message = obj.value("msg").toString().trimmed();
            if (result.message.isEmpty()) {
                result.message = QStringLiteral("The agent service could not create the conversation.");
            }
            result.dialogRecommended = true;
            qWarning() << "createConversation: API returned error:" << code << result.message;
            return result;
        }

        Conversation conv;
        conv.name = name.isEmpty() ? ("Conversation_" + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss")) : name;

        const QJsonObject dataObj = obj.value("data").toObject();
        conv.id = dataObj.value("id").toString().trimmed();
        if (conv.id.isEmpty()) {
            result.message = QStringLiteral("The agent service did not return a valid conversation ID.");
            qWarning() << "createConversation: missing conversation id in response";
            return result;
        }

        if (dataObj.contains("name") && dataObj.value("name").isString()) {
            const QString remoteName = dataObj.value("name").toString().trimmed();
            if (!remoteName.isEmpty()) {
                conv.name = remoteName;
            }
        }

        m_conversations.append(conv);
        if (!saveConversations()) {
            m_conversations.removeLast();
            result.message = QStringLiteral("The conversation was created remotely, but it could not be saved locally. Please check file permissions.");
            result.dialogRecommended = true;
            return result;
        }

        result.success = true;
        result.remoteSynced = true;
        result.localSaved = true;
        result.message = QStringLiteral("Conversation created successfully.");
        result.conversation = conv;

        qDebug() << "Created conversation:" << conv.name << "(" << conv.id << ")";
        return result;
    }

    ConversationDeleteResult ConversationManager::deleteConversation(const QString &id) {
        ConversationDeleteResult result;

        if (id.isEmpty()) {
            result.message = QStringLiteral("Invalid conversation ID.");
            return result;
        }

        int localIndex = -1;
        for (int i = 0; i < m_conversations.size(); ++i) {
            if (m_conversations[i].id == id) {
                localIndex = i;
                break;
            }
        }

        if (localIndex < 0) {
            result.success = true;
            result.remoteDeleted = true;
            result.localDeleted = true;
            result.message = QStringLiteral("Conversation was already removed locally.");
            qWarning() << "Conversation not found with id:" << id;
            return result;
        }

        const auto resp = WinGuider::Core::HttpService::AIService::deleteConversationSync(id);
        if (!resp.hasError()) {
            result.remoteDeleted = true;
        } else if (isRemoteConversationAlreadyMissing(resp)) {
            result.remoteDeleted = true;
            qWarning() << "deleteConversation: remote conversation already missing, continuing local cleanup for id:" << id;
        } else {
            result.message = resp.userMessage.isEmpty()
                ? QStringLiteral("Failed to delete the conversation on the agent service.")
                : resp.userMessage;
            result.dialogRecommended = resp.handlingAction == WinGuider::Core::HttpService::ErrorHandlingAction::DialogRequired;
            qWarning() << "deleteConversation: remote request failed:" << resp.statusCode << resp.errorString << result.message;
            return result;
        }

        const Conversation removedConversation = m_conversations.at(localIndex);
        m_conversations.removeAt(localIndex);
        if (!saveConversations()) {
            m_conversations.insert(localIndex, removedConversation);
            result.message = QStringLiteral("The conversation was deleted remotely, but the local change could not be saved. Please check file permissions.");
            result.dialogRecommended = true;
            result.remoteDeleted = true;
            return result;
        }

        result.success = true;
        result.remoteDeleted = true;
        result.localDeleted = true;
        result.message = QStringLiteral("Conversation deleted successfully.");

        qDebug() << "Deleted conversation with id:" << id;
        return result;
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

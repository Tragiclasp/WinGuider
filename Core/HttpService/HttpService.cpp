#include "../Header/HttpService.h"

#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkRequest>
#include <QEventLoop>
#include <QTimer>
#include <QCoreApplication>
#include <QDebug>
#include <QHash>

namespace {
    using namespace WinGuider::Core::HttpService;

    void classifyResponse(HttpResponse &resp) {
        if (resp.networkError != QNetworkReply::NoError) {
            switch (resp.networkError) {
                case QNetworkReply::TimeoutError:
                case QNetworkReply::OperationCanceledError:
                    resp.errorCategory = ErrorCategory::Timeout;
                    resp.handlingAction = ErrorHandlingAction::InlineNotice;
                    resp.retryable = true;
                    resp.userMessage = QStringLiteral("The request timed out. Please try again in a moment.");
                    break;
                case QNetworkReply::TemporaryNetworkFailureError:
                case QNetworkReply::RemoteHostClosedError:
                    resp.errorCategory = ErrorCategory::Network;
                    resp.handlingAction = ErrorHandlingAction::InlineNotice;
                    resp.retryable = true;
                    resp.userMessage = QStringLiteral("The connection was interrupted. You can try sending the request again.");
                    break;
                case QNetworkReply::HostNotFoundError:
                case QNetworkReply::ConnectionRefusedError:
                case QNetworkReply::ProxyConnectionRefusedError:
                case QNetworkReply::ProxyNotFoundError:
                case QNetworkReply::NetworkSessionFailedError:
                    resp.errorCategory = ErrorCategory::Network;
                    resp.handlingAction = ErrorHandlingAction::DialogRequired;
                    resp.userMessage = QStringLiteral("Unable to reach the agent service. Please check your network or proxy settings.");
                    break;
                case QNetworkReply::AuthenticationRequiredError:
                case QNetworkReply::ProxyAuthenticationRequiredError:
                    resp.errorCategory = ErrorCategory::Authentication;
                    resp.handlingAction = ErrorHandlingAction::DialogRequired;
                    resp.userMessage = QStringLiteral("Authentication failed. Please verify your API token or proxy credentials.");
                    break;
                case QNetworkReply::ContentAccessDenied:
                    resp.errorCategory = ErrorCategory::Permission;
                    resp.handlingAction = ErrorHandlingAction::DialogRequired;
                    resp.userMessage = QStringLiteral("Access to the requested resource was denied. Please check your permissions and API configuration.");
                    break;
                case QNetworkReply::SslHandshakeFailedError:
                    resp.errorCategory = ErrorCategory::Ssl;
                    resp.handlingAction = ErrorHandlingAction::DialogRequired;
                    resp.userMessage = QStringLiteral("A secure connection could not be established. Please check the TLS/OpenSSL configuration.");
                    break;
                default:
                    resp.errorCategory = ErrorCategory::Network;
                    resp.handlingAction = ErrorHandlingAction::InlineNotice;
                    resp.userMessage = QStringLiteral("A network error occurred while contacting the agent service.");
                    break;
            }
        } else if (resp.statusCode == 401) {
            resp.errorCategory = ErrorCategory::Authentication;
            resp.handlingAction = ErrorHandlingAction::DialogRequired;
            resp.userMessage = QStringLiteral("Authentication failed. Please verify the API token.");
        } else if (resp.statusCode == 403) {
            resp.errorCategory = ErrorCategory::Permission;
            resp.handlingAction = ErrorHandlingAction::DialogRequired;
            resp.userMessage = QStringLiteral("The agent service rejected this request. Please check the account permissions.");
        } else if (resp.statusCode == 408 || resp.statusCode == 504) {
            resp.errorCategory = ErrorCategory::Timeout;
            resp.handlingAction = ErrorHandlingAction::InlineNotice;
            resp.retryable = true;
            resp.userMessage = QStringLiteral("The agent service did not respond in time. Please retry shortly.");
        } else if (resp.statusCode == 429) {
            resp.errorCategory = ErrorCategory::RateLimit;
            resp.handlingAction = ErrorHandlingAction::InlineNotice;
            resp.retryable = true;
            resp.userMessage = QStringLiteral("The agent service is busy right now. Please wait a moment and try again.");
        } else if (resp.statusCode >= 500) {
            resp.errorCategory = ErrorCategory::Server;
            resp.handlingAction = ErrorHandlingAction::InlineNotice;
            resp.retryable = true;
            resp.userMessage = QStringLiteral("The agent service is temporarily unavailable. Please try again later.");
        } else if (resp.statusCode >= 400) {
            resp.errorCategory = ErrorCategory::Unknown;
            resp.handlingAction = ErrorHandlingAction::DialogRequired;
            resp.userMessage = QStringLiteral("The request was rejected by the agent service. Please review the current configuration and try again.");
        }

        if (resp.userMessage.isEmpty() && resp.hasError() && !resp.errorString.isEmpty()) {
            resp.userMessage = resp.errorString;
        }
    }

    HttpResponse buildResponse(QNetworkReply *reply, const QByteArray &bufferedData = QByteArray()) {
        HttpResponse resp;
        resp.networkError = reply->error();
        resp.errorString = reply->errorString();
        resp.statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        resp.data = bufferedData;
        resp.data.append(reply->readAll());
        classifyResponse(resp);
        return resp;
    }
}

namespace WinGuider::Core::HttpService {
    HttpService *HttpService::s_instance = nullptr;

    HttpService::HttpService(QObject *parent)
        : QObject(parent), m_manager(new QNetworkAccessManager(this)) {
        connect(m_manager, &QNetworkAccessManager::finished, this, &HttpService::onReplyFinished);
    }

    HttpService *HttpService::instance() {
        if (!s_instance) {
            QObject *parent = QCoreApplication::instance();
            s_instance = new HttpService(parent);
        }
        return s_instance;
    }

    HttpResponse HttpService::getSync(const QUrl &url, const int timeoutMs) {
        HttpResponse resp;
        const QNetworkRequest req(url);
        QNetworkReply *reply = m_manager->get(req);

        QEventLoop loop;
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

        QTimer timer;
        timer.setSingleShot(true);
        QObject::connect(&timer, &QTimer::timeout, [&]() {
            reply->abort();
            loop.quit();
        });
        timer.start(timeoutMs);

        loop.exec();

        resp = buildResponse(reply);

        reply->deleteLater();
        return resp;
    }

    HttpResponse HttpService::postSync(const QUrl &url, const QByteArray &body, const QByteArray &contentType,
                                       const int timeoutMs) {
        HttpResponse resp;
        QNetworkRequest req(url);
        req.setHeader(QNetworkRequest::ContentTypeHeader, contentType);
        QNetworkReply *reply = m_manager->post(req, body);

        QEventLoop loop;
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

        QTimer timer;
        timer.setSingleShot(true);
        QObject::connect(&timer, &QTimer::timeout, [&]() {
            reply->abort();
            loop.quit();
        });
        timer.start(timeoutMs);

        loop.exec();

        resp = buildResponse(reply);

        reply->deleteLater();
        return resp;
    }

    HttpResponse HttpService::postSyncWithHeaders(const QUrl &url, const QByteArray &body,
                                                  const QHash<QByteArray, QByteArray> &headers,
                                                  const QByteArray &contentType, const int timeoutMs) {
        HttpResponse resp;
        QNetworkRequest req(url);
        req.setHeader(QNetworkRequest::ContentTypeHeader, contentType);
        // Ask for JSON explicitly
        req.setRawHeader("Accept", "application/json");
        for (auto it = headers.constBegin(); it != headers.constEnd(); ++it) {
            req.setRawHeader(it.key(), it.value());
        }
        qDebug() << "Post Header:" << req.headers();
        qDebug() << "Post Body:" << body;
        QNetworkReply *reply = m_manager->post(req, body);

        // Accumulate body in case server sends data before finished signal
        QByteArray acc;
        QObject::connect(reply, &QNetworkReply::readyRead, reply, [&]() {
            acc.append(reply->readAll());
        });

        QEventLoop loop;
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

        QTimer timer;
        timer.setSingleShot(true);
        QObject::connect(&timer, &QTimer::timeout, [&]() {
            reply->abort();
            loop.quit();
        });
        timer.start(timeoutMs);

        loop.exec();

        // Log response metadata and headers for debugging empty-body cases
        resp = buildResponse(reply, acc);

        qDebug() << "Response finished. HTTP status:" << resp.statusCode << "networkError:" << resp.networkError << resp.errorString;
        qDebug() << "Response raw headers:";
        for (const auto &p : reply->rawHeaderPairs()) {
            qDebug() << "  " << QString::fromUtf8(p.first) << ":" << QString::fromUtf8(p.second);
        }
        qDebug() << "Content-Length header:" << QString::fromUtf8(reply->rawHeader("Content-Length"));
        qDebug() << "Transfer-Encoding header:" << QString::fromUtf8(reply->rawHeader("Transfer-Encoding"));

        // Use accumulated data
        qDebug() << "Bytes accumulated:" << acc.size() << "bytesAvailable after finished:" << reply->bytesAvailable();

        if (resp.data.isEmpty()) {
            qDebug() << "Response body is empty after accumulation.";
        } else {
            qDebug() << "Response body (preview):" << resp.data.left(1024);
        }

        reply->deleteLater();
        return resp;
    }

    HttpResponse HttpService::deleteSyncWithHeaders(const QUrl &url, const QHash<QByteArray, QByteArray> &headers, const int timeoutMs) {
        HttpResponse resp;
        QNetworkRequest req(url);
        for (auto it = headers.constBegin(); it != headers.constEnd(); ++it) {
            req.setRawHeader(it.key(), it.value());
        }
        QNetworkReply *reply = m_manager->deleteResource(req);

        QEventLoop loop;
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

        QTimer timer;
        timer.setSingleShot(true);
        QObject::connect(&timer, &QTimer::timeout, [&]() {
            reply->abort();
            loop.quit();
        });
        timer.start(timeoutMs);

        loop.exec();

        resp = buildResponse(reply);

        reply->deleteLater();
        return resp;
    }

    HttpResponse HttpService::putSync(const QUrl &url, const QByteArray &body, const QByteArray &contentType,
                                      const int timeoutMs) {
        HttpResponse resp;
        QNetworkRequest req(url);
        req.setHeader(QNetworkRequest::ContentTypeHeader, contentType);
        QNetworkReply *reply = m_manager->put(req, body);

        QEventLoop loop;
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

        QTimer timer;
        timer.setSingleShot(true);
        QObject::connect(&timer, &QTimer::timeout, [&]() {
            reply->abort();
            loop.quit();
        });
        timer.start(timeoutMs);

        loop.exec();

        resp = buildResponse(reply);

        reply->deleteLater();
        return resp;
    }

    HttpResponse HttpService::deleteSync(const QUrl &url, const int timeoutMs) {
        HttpResponse resp;
        const QNetworkRequest req(url);
        QNetworkReply *reply = m_manager->deleteResource(req);

        QEventLoop loop;
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

        QTimer timer;
        timer.setSingleShot(true);
        QObject::connect(&timer, &QTimer::timeout, [&]() {
            reply->abort();
            loop.quit();
        });
        timer.start(timeoutMs);

        loop.exec();

        resp = buildResponse(reply);

        reply->deleteLater();
        return resp;
    }

    // 异步接口实现
    HttpService::RequestId HttpService::getAsync(const QUrl &url, const int timeoutMs) {
        const QNetworkRequest req(url);
        QNetworkReply *reply = m_manager->get(req);
        const RequestId id = m_nextRequestId++;
        m_pendingRequests.insert(reply, id);

        auto *t = new QTimer(reply);
        t->setSingleShot(true);
        QObject::connect(t, &QTimer::timeout, reply, [reply]() { reply->abort(); });
        QObject::connect(reply, &QNetworkReply::finished, t, &QTimer::stop);
        t->start(timeoutMs);
        return id;
    }

    HttpService::RequestId HttpService::postAsync(const QUrl &url, const QByteArray &body,
                                                  const QByteArray &contentType, const int timeoutMs) {
        QNetworkRequest req(url);
        req.setHeader(QNetworkRequest::ContentTypeHeader, contentType);
        QNetworkReply *reply = m_manager->post(req, body);
        const RequestId id = m_nextRequestId++;
        m_pendingRequests.insert(reply, id);

        auto *t = new QTimer(reply);
        t->setSingleShot(true);
        QObject::connect(t, &QTimer::timeout, reply, [reply]() { reply->abort(); });
        QObject::connect(reply, &QNetworkReply::finished, t, &QTimer::stop);
        t->start(timeoutMs);
        return id;
    }

    HttpService::RequestId HttpService::postAsyncWithHeaders(const QUrl &url, const QByteArray &body,
                                                              const QHash<QByteArray, QByteArray> &headers,
                                                              const QByteArray &contentType, const int timeoutMs) {
        QNetworkRequest req(url);
        req.setHeader(QNetworkRequest::ContentTypeHeader, contentType);
        for (auto it = headers.constBegin(); it != headers.constEnd(); ++it) {
            req.setRawHeader(it.key(), it.value());
        }
        QNetworkReply *reply = m_manager->post(req, body);
        const RequestId id = m_nextRequestId++;
        m_pendingRequests.insert(reply, id);

        auto *t = new QTimer(reply);
        t->setSingleShot(true);
        QObject::connect(t, &QTimer::timeout, reply, [reply]() { reply->abort(); });
        QObject::connect(reply, &QNetworkReply::finished, t, &QTimer::stop);
        // 支持流式读取：将 reply 的 readyRead 事件按 request id 分发，并保留原始响应供 finished 回调使用
        QObject::connect(reply, &QNetworkReply::readyRead, this, [this, reply, id] {
            const QByteArray chunk = reply->readAll();
            if (chunk.isEmpty()) {
                return;
            }

            m_replyBuffers[reply].append(chunk);
            emit rawReplyReady(id, chunk);
        });
        t->start(timeoutMs);
        return id;
    }

    HttpService::RequestId HttpService::putAsync(const QUrl &url, const QByteArray &body, const QByteArray &contentType,
                                                 const int timeoutMs) {
        QNetworkRequest req(url);
        req.setHeader(QNetworkRequest::ContentTypeHeader, contentType);
        QNetworkReply *reply = m_manager->put(req, body);
        const RequestId id = m_nextRequestId++;
        m_pendingRequests.insert(reply, id);

        auto *t = new QTimer(reply);
        t->setSingleShot(true);
        QObject::connect(t, &QTimer::timeout, reply, [reply]() {reply->abort();});
        QObject::connect(reply, &QNetworkReply::finished, t, &QTimer::stop);
        t->start(timeoutMs);
        return id;
    }

    HttpService::RequestId HttpService::deleteAsync(const QUrl &url, const int timeoutMs) {
        const QNetworkRequest req(url);
        QNetworkReply *reply = m_manager->deleteResource(req);
        const RequestId id = m_nextRequestId++;
        m_pendingRequests.insert(reply, id);

        auto *t = new QTimer(reply);
        t->setSingleShot(true);
        QObject::connect(t, &QTimer::timeout, reply, [reply] { reply->abort(); });
        QObject::connect(reply, &QNetworkReply::finished, t, &QTimer::stop);
        t->start(timeoutMs);
        return id;
    }

    void HttpService::onReplyFinished(QNetworkReply *reply) {
        if (!reply) return;

        const QByteArray bufferedData = m_replyBuffers.take(reply);
        HttpResponse resp = buildResponse(reply, bufferedData);

        // 仅对异步请求发出带 id 的信号
        if (const auto it = m_pendingRequests.find(reply); it != m_pendingRequests.end()) {
            const RequestId id = it.value();
            m_pendingRequests.erase(it);
            emit requestFinished(id, resp);
        }

        reply->deleteLater();
    }
} // namespace WinGuider::Core::HttpService

namespace WinGuider::Core::Test {
    void runSyncExample(HttpService::HttpService *svc) {
        const QUrl url("https://httpbin.org/get");
        const auto resp = svc->getSync(url, 15000);

        qInfo().noquote() << "[Sync] Status:" << resp.statusCode;
        if (!resp.errorString.isEmpty())
            qInfo().noquote() << "[Sync] Error:" << resp.errorString;
        qInfo().noquote() << "[Sync] Body:" << QString::fromUtf8(resp.data);
    }

    void runAsyncExample(HttpService::HttpService *svc) {
        QObject::connect(svc, &HttpService::HttpService::requestFinished,
                         [](HttpService::HttpService::RequestId id, const HttpService::HttpResponse &resp) {
                             Q_UNUSED(id)
                             qInfo().noquote() << "[Async] Status:" << resp.statusCode;
                             if (!resp.errorString.isEmpty())
                                 qInfo().noquote() << "[Async] Error:" << resp.errorString;
                             qInfo().noquote() << "[Async] Body:" << QString::fromUtf8(resp.data);
                             QCoreApplication::quit();
                         });

        const QUrl url("https://httpbin.org/get");
        svc->getAsync(url, 15000);
    }

    int HttpServiceTest(int &argc, char *argv[]) {
        QCoreApplication app(argc, argv);

        const auto svc = HttpService::HttpService::instance();

        // 先执行同步示例
        runSyncExample(svc);

        // 再执行异步示例（会在收到响应后退出应用）
        runAsyncExample(svc);

        return QCoreApplication::exec();
    }
}

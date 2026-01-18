#include "../Header/HttpService.h"

#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkRequest>
#include <QEventLoop>
#include <QTimer>
#include <QCoreApplication>
#include <QDebug>
#include <QHash>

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

        resp.networkError = reply->error();
        resp.errorString = reply->errorString();
        resp.statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        resp.data = reply->readAll();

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

        resp.networkError = reply->error();
        resp.errorString = reply->errorString();
        resp.statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        resp.data = reply->readAll();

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

        auto &re = *reply;

        // Log response metadata and headers for debugging empty-body cases
        resp.networkError = reply->error();
        resp.errorString = reply->errorString();
        resp.statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

        qDebug() << "Response finished. HTTP status:" << resp.statusCode << "networkError:" << resp.networkError << resp.errorString;
        qDebug() << "Response raw headers:";
        for (const auto &p : reply->rawHeaderPairs()) {
            qDebug() << "  " << QString::fromUtf8(p.first) << ":" << QString::fromUtf8(p.second);
        }
        qDebug() << "Content-Length header:" << QString::fromUtf8(reply->rawHeader("Content-Length"));
        qDebug() << "Transfer-Encoding header:" << QString::fromUtf8(reply->rawHeader("Transfer-Encoding"));

        // Use accumulated data
        resp.data = acc + reply->readAll();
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

        resp.networkError = reply->error();
        resp.errorString = reply->errorString();
        resp.statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        resp.data = reply->readAll();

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

        resp.networkError = reply->error();
        resp.errorString = reply->errorString();
        resp.statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        resp.data = reply->readAll();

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

        resp.networkError = reply->error();
        resp.errorString = reply->errorString();
        resp.statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        resp.data = reply->readAll();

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
        QObject::connect(reply, &QNetworkReply::finished, t, [&t]() {
            t->deleteLater();
        });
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
        QObject::connect(reply, &QNetworkReply::finished, t, [&t]() {
            t->deleteLater();
        });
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
        QObject::connect(reply, &QNetworkReply::finished, t, [&t]() {
            t->deleteLater();
        });
        // 支持流式读取：将 reply 的 readyRead 事件按 request id 分发
        QObject::connect(reply, &QNetworkReply::readyRead, [this, reply, id] {
            if (const QByteArray chunk = reply->readAll(); !chunk.isEmpty())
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
        QObject::connect(reply, &QNetworkReply::finished, t, [&t]() {
            t->deleteLater();
        });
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
        QObject::connect(reply, &QNetworkReply::finished, t, [&t]() {
            t->deleteLater();
        });
        t->start(timeoutMs);
        return id;
    }

    void HttpService::onReplyFinished(QNetworkReply *reply) {
        if (!reply) return;
        HttpResponse resp;
        resp.networkError = reply->error();
        resp.errorString = reply->errorString();
        resp.statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        resp.data = reply->readAll();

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

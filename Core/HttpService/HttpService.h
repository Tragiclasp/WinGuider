
#ifndef WINGUIDER_HTTPSERVICE_H
#define WINGUIDER_HTTPSERVICE_H

#include <QTimer>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkAccessManager>
#include <QByteArray>
#include <QHash>

namespace WinGuider::Core::HttpService {
	struct HttpResponse {
		int statusCode = -1;
		QByteArray data;
		QNetworkReply::NetworkError networkError = QNetworkReply::NoError;
		QString errorString;
	};

	class HttpService final : public QObject {
		Q_OBJECT

	public:
		explicit HttpService(QObject *parent = nullptr);

		static HttpService *instance();

		// 同步接口（阻塞，内部使用事件循环）
		HttpResponse getSync(const QUrl &url, int timeoutMs = 30000);

		HttpResponse postSync(const QUrl &url, const QByteArray &body,
		                      const QByteArray &contentType = "application/json", int timeoutMs = 30000);

		HttpResponse putSync(const QUrl &url, const QByteArray &body,
		                     const QByteArray &contentType = "application/json", int timeoutMs = 30000);

		HttpResponse deleteSync(const QUrl &url, int timeoutMs = 30000);

		// 异步接口：返回请求 id，通过 signal `requestFinished` 通知结果
		using RequestId = quint64;

		RequestId getAsync(const QUrl &url, int timeoutMs = 30000);

		RequestId postAsync(const QUrl &url, const QByteArray &body, const QByteArray &contentType = "application/json",
		                    int timeoutMs = 30000);

		RequestId putAsync(const QUrl &url, const QByteArray &body, const QByteArray &contentType = "application/json",
		                   int timeoutMs = 30000);

		RequestId deleteAsync(const QUrl &url, int timeoutMs = 30000);

	signals:
		void requestFinished(RequestId id, const WinGuider::Core::HttpService::HttpResponse &resp);

	private slots:
		void onReplyFinished(QNetworkReply *reply);

	private:
		QNetworkAccessManager *m_manager;
		static HttpService *s_instance;
		RequestId m_nextRequestId = 1;
		QHash<QNetworkReply *, RequestId> m_pendingRequests;
	};
} // namespace WinGuider::Core::HttpService

#endif //WINGUIDER_HTTPSERVICE_H

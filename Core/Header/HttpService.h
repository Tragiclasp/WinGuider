
#ifndef WINGUIDER_HTTPSERVICE_H
#define WINGUIDER_HTTPSERVICE_H

#include <QTimer>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkAccessManager>
#include <QByteArray>
#include <QHash>

namespace WinGuider::Core::HttpService {
	enum class ErrorCategory {
		None,
		Network,
		Timeout,
		Authentication,
		Permission,
		RateLimit,
		Server,
		Ssl,
		InvalidResponse,
		ApiBusiness,
		LocalStorage,
		Unknown
	};

	enum class ErrorHandlingAction {
		None,
		SilentHandled,
		InlineNotice,
		DialogRequired
	};

	struct HttpResponse {
		int statusCode = -1;
		QByteArray data;
		QNetworkReply::NetworkError networkError = QNetworkReply::NoError;
		QString errorString;
		ErrorCategory errorCategory = ErrorCategory::None;
		ErrorHandlingAction handlingAction = ErrorHandlingAction::None;
		bool retryable = false;
		QString userMessage;

		[[nodiscard]] bool hasTransportError() const {
			return networkError != QNetworkReply::NoError;
		}

		[[nodiscard]] bool hasHttpError() const {
			return statusCode == 0 || statusCode >= 400;
		}

		[[nodiscard]] bool hasError() const {
			return hasTransportError() || hasHttpError();
		}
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

		// 支持自定义原始头的同步 POST（用于设置 Authorization 等）
		HttpResponse postSyncWithHeaders(const QUrl &url, const QByteArray &body,
		                                const QHash<QByteArray, QByteArray> &headers,
		                                const QByteArray &contentType = "application/json", int timeoutMs = 30000);

		HttpResponse putSync(const QUrl &url, const QByteArray &body,
		                     const QByteArray &contentType = "application/json", int timeoutMs = 30000);

		HttpResponse deleteSync(const QUrl &url, int timeoutMs = 30000);

		// DELETE with custom headers (e.g. Authorization)
		HttpResponse deleteSyncWithHeaders(const QUrl &url, const QHash<QByteArray, QByteArray> &headers, int timeoutMs = 30000);

		// 异步接口：返回请求 id，通过 signal `requestFinished` 通知结果
		using RequestId = quint64;

		RequestId getAsync(const QUrl &url, int timeoutMs = 30000);

		RequestId postAsync(const QUrl &url, const QByteArray &body, const QByteArray &contentType = "application/json",
						int timeoutMs = 30000);

		// 异步 POST，支持自定义原始头
		RequestId postAsyncWithHeaders(const QUrl &url, const QByteArray &body,
						      const QHash<QByteArray, QByteArray> &headers,
						      const QByteArray &contentType = "application/json", int timeoutMs = 30000);

		RequestId putAsync(const QUrl &url, const QByteArray &body, const QByteArray &contentType = "application/json",
		                   int timeoutMs = 30000);

		RequestId deleteAsync(const QUrl &url, int timeoutMs = 30000);

	signals:
		void requestFinished(RequestId id, const WinGuider::Core::HttpService::HttpResponse &resp);

		// 当异步请求有可读数据（stream）时，按 request id 分发数据块
		void rawReplyReady(RequestId id, const QByteArray &chunk);

	private slots:
		void onReplyFinished(QNetworkReply *reply);

	private:
		QNetworkAccessManager *m_manager;
		static HttpService *s_instance;
		RequestId m_nextRequestId = 1;
		QHash<QNetworkReply *, RequestId> m_pendingRequests;
		QHash<QNetworkReply *, QByteArray> m_replyBuffers;
	};
} // namespace WinGuider::Core::HttpService

#endif //WINGUIDER_HTTPSERVICE_H

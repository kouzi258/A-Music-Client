#ifndef WSCLIENT_H
#define WSCLIENT_H

#include <QObject>
#include <QJsonObject>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>

class WebSocketClient : public QObject
{
    Q_OBJECT

public:
    explicit WebSocketClient(QObject* parent = nullptr);

    void start(const QUrl& serverUrl);
    void stop();
    bool isConnected() const;

signals:
    void connected();
    void disconnected();
    void healthReady();
    void messageReceived(const QJsonObject& message);
    void errorOccurred(const QString& error);

private slots:
    void onConnected();
    void onDisconnected();
    void onTextMessageReceived(const QString& payload);
    void onReconnectTimeout();
    void onHeartbeatTimeout();
    void onHealthCheckTimeout();

private:
    void sendHello();
    void sendHealth();
    void sendJson(const QJsonObject& object);
    QString nextRequestId();
    void scheduleReconnect();

private:
    QWebSocket _socket;
    QUrl _serverUrl;

    QTimer _reconnectTimer;
    QTimer _heartbeatTimer;
    QTimer _healthCheckTimer;

    bool _manualStop;
    bool _healthAcked;
    quint64 _requestSeq;
};

#endif // WSCLIENT_H

#include "wsclient.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QUuid>

WebSocketClient::WebSocketClient(QObject* parent)
    : QObject(parent)
    , _manualStop(false)
    , _healthAcked(false)
    , _requestSeq(0)
{
    _reconnectTimer.setSingleShot(true);
    _reconnectTimer.setInterval(3000);

    _heartbeatTimer.setInterval(10000);
    _healthCheckTimer.setInterval(15000);

    connect(&_socket, &QWebSocket::connected, this, &WebSocketClient::onConnected);
    connect(&_socket, &QWebSocket::disconnected, this, &WebSocketClient::onDisconnected);
    connect(&_socket, &QWebSocket::textMessageReceived, this, &WebSocketClient::onTextMessageReceived);

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    connect(&_socket, &QWebSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        emit errorOccurred(_socket.errorString());
    });
#else
    connect(&_socket, static_cast<void(QWebSocket::*)(QAbstractSocket::SocketError)>(&QWebSocket::error),
            this, [this](QAbstractSocket::SocketError) {
                emit errorOccurred(_socket.errorString());
            });
#endif

    connect(&_reconnectTimer, &QTimer::timeout, this, &WebSocketClient::onReconnectTimeout);
    connect(&_heartbeatTimer, &QTimer::timeout, this, &WebSocketClient::onHeartbeatTimeout);
    connect(&_healthCheckTimer, &QTimer::timeout, this, &WebSocketClient::onHealthCheckTimeout);
}

void WebSocketClient::start(const QUrl& serverUrl)
{
    _serverUrl = serverUrl;
    _manualStop = false;

    if (_socket.state() == QAbstractSocket::ConnectedState
        || _socket.state() == QAbstractSocket::ConnectingState)
    {
        return;
    }

    _socket.open(QNetworkRequest(_serverUrl));
}

void WebSocketClient::stop()
{
    _manualStop = true;
    _reconnectTimer.stop();
    _heartbeatTimer.stop();
    _healthCheckTimer.stop();

    if (_socket.state() == QAbstractSocket::ConnectedState
        || _socket.state() == QAbstractSocket::ConnectingState)
    {
        _socket.close();
    }
}

bool WebSocketClient::isConnected() const
{
    return _socket.state() == QAbstractSocket::ConnectedState;
}

void WebSocketClient::onConnected()
{
    _healthAcked = false;
    _heartbeatTimer.start();
    _healthCheckTimer.start();

    sendHello();
    sendHealth();

    emit connected();
}

void WebSocketClient::onDisconnected()
{
    _heartbeatTimer.stop();
    _healthCheckTimer.stop();

    emit disconnected();

    if (!_manualStop)
    {
        scheduleReconnect();
    }
}

void WebSocketClient::onTextMessageReceived(const QString& payload)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(payload.toUtf8(), &parseError);

    if (parseError.error != QJsonParseError::NoError || !doc.isObject())
    {
        emit errorOccurred(QString("invalid websocket json message: %1").arg(parseError.errorString()));
        return;
    }

    const QJsonObject object = doc.object();
    const QString type = object.value("type").toString();

    if (type == "health_ack")
    {
        const bool firstAck = !_healthAcked;
        _healthAcked = true;
        if (firstAck)
        {
            emit healthReady();
        }
    }

    emit messageReceived(object);
}

void WebSocketClient::onReconnectTimeout()
{
    if (_manualStop)
    {
        return;
    }

    if (_socket.state() == QAbstractSocket::UnconnectedState)
    {
        _socket.open(QNetworkRequest(_serverUrl));
    }
}

void WebSocketClient::onHeartbeatTimeout()
{
    if (!isConnected())
    {
        return;
    }

    _socket.ping("qqmusic-heartbeat");
    sendHealth();
}

void WebSocketClient::onHealthCheckTimeout()
{
    if (!isConnected())
    {
        return;
    }

    if (!_healthAcked)
    {
        sendHealth();
    }
}

void WebSocketClient::sendHello()
{
    QJsonObject payload;
    payload.insert("type", "hello");
    payload.insert("request_id", nextRequestId());
    payload.insert("timestamp", static_cast<qint64>(QDateTime::currentSecsSinceEpoch()));

    QJsonObject body;
    body.insert("client", "qqmusic");
    body.insert("version", "0.1");
    payload.insert("payload", body);

    sendJson(payload);
}

void WebSocketClient::sendHealth()
{
    QJsonObject payload;
    payload.insert("type", "health");
    payload.insert("request_id", nextRequestId());
    payload.insert("timestamp", static_cast<qint64>(QDateTime::currentSecsSinceEpoch()));

    QJsonObject body;
    body.insert("status", "alive");
    payload.insert("payload", body);

    sendJson(payload);
}

void WebSocketClient::sendJson(const QJsonObject& object)
{
    if (!isConnected())
    {
        return;
    }

    const QByteArray bytes = QJsonDocument(object).toJson(QJsonDocument::Compact);
    _socket.sendTextMessage(QString::fromUtf8(bytes));
}

QString WebSocketClient::nextRequestId()
{
    ++_requestSeq;
    return QString("%1-%2")
        .arg(QUuid::createUuid().toString(QUuid::WithoutBraces))
        .arg(_requestSeq);
}

void WebSocketClient::scheduleReconnect()
{
    if (_reconnectTimer.isActive())
    {
        return;
    }

    _reconnectTimer.start();
}

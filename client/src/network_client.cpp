#include "network_client.h"

#include <QJsonDocument>

namespace strategium::client {

NetworkClient::NetworkClient(QObject *parent)
    : QObject(parent)
{
}

NetworkClient::~NetworkClient()
{
    disconnectFromHost();
}

void NetworkClient::ensureSocket()
{
    if (m_socket) {
        return;
    }

    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::connected, this, &NetworkClient::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &NetworkClient::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &NetworkClient::onReadyRead);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &NetworkClient::onSocketError);
}

void NetworkClient::connectToHost(const QString &host, quint16 port, const QString &playerName, int roomId)
{
    ensureSocket();
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->abort();
    }

    m_registeredConnection = false;
    m_pendingName = playerName;
    m_pendingRoomId = roomId;
    emit infoMessage(QStringLiteral("Connecting to %1:%2...").arg(host).arg(port));
    m_socket->connectToHost(host, port);
}

void NetworkClient::disconnectFromHost()
{
    if (!m_socket) {
        return;
    }

    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->disconnectFromHost();
        if (m_socket->state() != QAbstractSocket::UnconnectedState) {
            m_socket->waitForDisconnected(500);
        }
    }
}

void NetworkClient::sendCommand(const QJsonObject &commandObject)
{
    QJsonObject wrapped = commandObject;
    wrapped.insert(QStringLiteral("type"), QStringLiteral("command"));
    sendJson(wrapped);
}

void NetworkClient::sendStartGame()
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("start_game"));
    sendJson(object);
}

void NetworkClient::sendJson(const QJsonObject &object)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState) {
        emit errorOccurred(QStringLiteral("Not connected to the server."));
        return;
    }

    const QByteArray payload = QJsonDocument(object).toJson(QJsonDocument::Compact) + '\n';
    m_socket->write(payload);
    m_socket->flush();
}

void NetworkClient::onConnected()
{
    emit infoMessage(QStringLiteral("Connected to server."));

    QJsonObject registration;
    registration.insert(QStringLiteral("type"), QStringLiteral("register"));
    registration.insert(QStringLiteral("name"), m_pendingName);
    registration.insert(QStringLiteral("room_id"), m_pendingRoomId);
    sendJson(registration);
}

void NetworkClient::onDisconnected()
{
    m_registeredConnection = false;
    emit connectedStateChanged(false);
    emit infoMessage(QStringLiteral("Disconnected from server."));
}

void NetworkClient::markRegisteredConnection()
{
    if (m_registeredConnection) {
        return;
    }

    m_registeredConnection = true;
    emit connectedStateChanged(true);
}

void NetworkClient::onReadyRead()
{
    if (!m_socket) {
        return;
    }

    while (m_socket->canReadLine()) {
        QByteArray line = m_socket->readLine().trimmed();
        if (!line.isEmpty()) {
            processIncomingLine(line);
        }
    }
}

void NetworkClient::processIncomingLine(const QByteArray &line)
{
    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        emit errorOccurred(QStringLiteral("Received invalid JSON from server."));
        return;
    }

    const QJsonObject object = document.object();
    const QString type = object.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("registered")) {
        markRegisteredConnection();
        emit registered(object.value(QStringLiteral("player_id")).toInt(-1),
                        object.value(QStringLiteral("room_id")).toInt(-1));
        emit infoMessage(QStringLiteral("Registered in room %1 as player %2.")
                             .arg(object.value(QStringLiteral("room_id")).toInt(-1))
                             .arg(object.value(QStringLiteral("player_id")).toInt(-1)));
        return;
    }

    if (type == QStringLiteral("command_ack")) {
        emit commandAcknowledged();
        return;
    }

    if (type == QStringLiteral("start_countdown")) {
        emit infoMessage(QStringLiteral("Match starting in 5 seconds."));
        emit startCountdown(5);
        return;
    }

    if (type == QStringLiteral("game_started")) {
        markRegisteredConnection();
        emit infoMessage(QStringLiteral("Game started."));
        emit gameStarted();
        return;
    }

    if (type == QStringLiteral("game_finished")) {
        markRegisteredConnection();
        const QString message = object.value(QStringLiteral("message")).toString(QStringLiteral("match_finished"));
        emit infoMessage(QStringLiteral("Game finished: %1").arg(message));
        emit gameFinished(message);
        return;
    }

    if (type == QStringLiteral("waiting_for_players")) {
        markRegisteredConnection();
        emit infoMessage(QStringLiteral("Waiting for more players."));
        emit waitingForPlayers();
        return;
    }

    if (type == QStringLiteral("start_countdown_cancelled")) {
        emit infoMessage(QStringLiteral("Countdown cancelled: not enough players."));
        emit startCountdownCancelled();
        return;
    }

    if (type == QStringLiteral("room_joined")) {
        markRegisteredConnection();
        emit infoMessage(QStringLiteral("Joined room %1.").arg(object.value(QStringLiteral("room_id")).toInt(-1)));
        return;
    }

    if (type == QStringLiteral("error")) {
        emit errorOccurred(object.value(QStringLiteral("message")).toString(QStringLiteral("Server error.")));
        return;
    }

    if (type == QStringLiteral("game_state") || type == QStringLiteral("delta")) {
        markRegisteredConnection();
        emit rawGameMessageReceived(line);
        return;
    }

    emit infoMessage(QStringLiteral("Unhandled server message: %1").arg(type));
}

void NetworkClient::onSocketError(QAbstractSocket::SocketError socketError)
{
    Q_UNUSED(socketError);
    if (!m_socket) {
        return;
    }
    emit errorOccurred(m_socket->errorString());
}

}  // namespace strategium::client

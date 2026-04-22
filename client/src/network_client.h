#pragma once

#include <QJsonObject>
#include <QObject>
#include <QTcpSocket>

namespace strategium::client {

class NetworkClient : public QObject {
    Q_OBJECT

public:
    explicit NetworkClient(QObject *parent = nullptr);
    ~NetworkClient() override;

public slots:
    void connectToHost(const QString &host, quint16 port, const QString &playerName, int roomId);
    void disconnectFromHost();
    void sendCommand(const QJsonObject &commandObject);
    void sendStartGame();

signals:
    void rawGameMessageReceived(const QByteArray &message);
    void connectedStateChanged(bool connected);
    void registered(int playerId, int roomId);
    void commandAcknowledged();
    void startCountdown(int seconds);
    void startCountdownCancelled();
    void gameStarted();
    void gameFinished(const QString &message);
    void waitingForPlayers();
    void errorOccurred(const QString &message);
    void infoMessage(const QString &message);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onSocketError(QAbstractSocket::SocketError socketError);

private:
    void ensureSocket();
    void sendJson(const QJsonObject &object);
    void processIncomingLine(const QByteArray &line);
    void markRegisteredConnection();

    QTcpSocket *m_socket = nullptr;
    QString m_pendingName;
    int m_pendingRoomId = 1;
    bool m_registeredConnection = false;
};

}  // namespace strategium::client

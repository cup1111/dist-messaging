#pragma once

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <vector>
#include "../common/Message.h"

class ClientConnection : public QObject {
    Q_OBJECT

public:
    explicit ClientConnection(QObject* parent = nullptr);
    ~ClientConnection();

    void connectToServer(const QString& host, quint16 port);
    void disconnect();
    void subscribe(const QStringList& topics);
    
    bool isConnected() const { return socket_->state() == QAbstractSocket::ConnectedState; }

signals:
    void connected();
    void disconnected();
    void detectionReceived(const messaging::DetectionMessage& msg);
    void error(const QString& errorString);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError socketError);
    void sendPing();

private:
    void processMessages();
    void handleMessage(const std::vector<uint8_t>& message);

    QTcpSocket* socket_;
    QTimer* pingTimer_;
    QByteArray readBuffer_;
};


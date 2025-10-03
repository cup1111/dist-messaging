#include "ClientConnection.h"
#include "../common/Protocol.h"
#include <QDebug>

ClientConnection::ClientConnection(QObject* parent)
    : QObject(parent), socket_(new QTcpSocket(this)), pingTimer_(new QTimer(this)) {
    
    connect(socket_, &QTcpSocket::connected, this, &ClientConnection::onConnected);
    connect(socket_, &QTcpSocket::disconnected, this, &ClientConnection::onDisconnected);
    connect(socket_, &QTcpSocket::readyRead, this, &ClientConnection::onReadyRead);
    connect(socket_, &QTcpSocket::errorOccurred, this, &ClientConnection::onError);
    
    connect(pingTimer_, &QTimer::timeout, this, &ClientConnection::sendPing);
    pingTimer_->setInterval(30000); // 30 seconds heartbeat
}

ClientConnection::~ClientConnection() {
    disconnect();
}

void ClientConnection::connectToServer(const QString& host, quint16 port) {
    qDebug() << "[Client] Connecting to" << host << ":" << port;
    socket_->connectToHost(host, port);
}

void ClientConnection::disconnect() {
    pingTimer_->stop();
    if (socket_->state() != QAbstractSocket::UnconnectedState) {
        socket_->disconnectFromHost();
    }
}

void ClientConnection::subscribe(const QStringList& topics) {
    if (!isConnected()) {
        qWarning() << "[Client] Not connected, cannot subscribe";
        return;
    }
    
    std::vector<std::string> topicList;
    for (const auto& topic : topics) {
        topicList.push_back(topic.toStdString());
    }
    
    auto message = messaging::MessageCodec::encodeSubscribe(topicList);
    socket_->write(reinterpret_cast<const char*>(message.data()), message.size());
    socket_->flush();
    
    qDebug() << "[Client] Subscribed to topics:" << topics;
}

void ClientConnection::onConnected() {
    qDebug() << "[Client] Connected";
    pingTimer_->start();
    emit connected();
}

void ClientConnection::onDisconnected() {
    qDebug() << "[Client] Disconnected";
    pingTimer_->stop();
    emit disconnected();
}

void ClientConnection::onReadyRead() {
    readBuffer_.append(socket_->readAll());
    processMessages();
}

void ClientConnection::onError(QAbstractSocket::SocketError socketError) {
    Q_UNUSED(socketError);
    qWarning() << "[Client] Socket error:" << socket_->errorString();
    emit error(socket_->errorString());
}

void ClientConnection::sendPing() {
    if (isConnected()) {
        auto message = messaging::MessageCodec::encodePing();
        socket_->write(reinterpret_cast<const char*>(message.data()), message.size());
        socket_->flush();
    }
}

void ClientConnection::processMessages() {
    while (readBuffer_.size() >= static_cast<int>(messaging::LENGTH_PREFIX_SIZE)) {
        std::vector<uint8_t> buffer(readBuffer_.begin(), readBuffer_.end());
        size_t bytesConsumed = 0;
        
        try {
            auto message = messaging::MessageCodec::extractMessage(buffer, bytesConsumed);
            
            if (message.empty()) {
                break; // Incomplete data
            }
            
            readBuffer_.remove(0, bytesConsumed);
            handleMessage(message);
            
        } catch (const std::exception& e) {
            qWarning() << "[Client] Error extracting message:" << e.what();
            readBuffer_.clear();
            break;
        }
    }
}

void ClientConnection::handleMessage(const std::vector<uint8_t>& message) {
    try {
        std::string json_str(message.begin(), message.end());
        auto j = messaging::MessageCodec::decode(json_str);
        
        std::string type = j.at("type").get<std::string>();
        
        if (type == messaging::MSG_TYPE_DETECTION) {
            auto detectionMsg = messaging::DetectionMessage::fromJson(j);
            emit detectionReceived(detectionMsg);
            
        } else if (type == messaging::MSG_TYPE_PONG) {
            // Heartbeat response
            
        } else if (type == messaging::MSG_TYPE_ACK) {
            qDebug() << "[Client] Received ACK";
            
        } else {
            qDebug() << "[Client] Unknown message type:" << QString::fromStdString(type);
        }
        
    } catch (const std::exception& e) {
        qWarning() << "[Client] Error handling message:" << e.what();
    }
}


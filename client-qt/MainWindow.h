#pragma once

#include <QMainWindow>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QTimer>
#include "ClientConnection.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(const QString& host, quint16 port, QWidget* parent = nullptr);
    ~MainWindow();

private slots:
    void onConnected();
    void onDisconnected();
    void onDetectionReceived(const messaging::DetectionMessage& msg);
    void onConnectionError(const QString& error);
    void onConnectButtonClicked();
    void updateStatistics();

private:
    void setupUi();
    void addDetectionToTable(const messaging::DetectionMessage& msg);
    
    ClientConnection* client_;
    QString host_;
    quint16 port_;
    
    // UI 组件
    QTableWidget* tableWidget_;
    QLabel* statusLabel_;
    QLabel* statsLabel_;
    QPushButton* connectButton_;
    QLineEdit* hostEdit_;
    QLineEdit* portEdit_;
    
    // 统计
    QTimer* statsTimer_;
    int messageCount_;
    int messagesPerSecond_;
    int totalObjects_;
};


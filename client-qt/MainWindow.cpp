#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QGroupBox>
#include <QDateTime>
#include <QDebug>

MainWindow::MainWindow(const QString& host, quint16 port, QWidget* parent)
    : QMainWindow(parent), host_(host), port_(port),
      messageCount_(0), messagesPerSecond_(0), totalObjects_(0) {
    
    client_ = new ClientConnection(this);
    
    connect(client_, &ClientConnection::connected, this, &MainWindow::onConnected);
    connect(client_, &ClientConnection::disconnected, this, &MainWindow::onDisconnected);
    connect(client_, &ClientConnection::detectionReceived, this, &MainWindow::onDetectionReceived);
    connect(client_, &ClientConnection::error, this, &MainWindow::onConnectionError);
    
    setupUi();
    
    // Statistics timer
    statsTimer_ = new QTimer(this);
    connect(statsTimer_, &QTimer::timeout, this, &MainWindow::updateStatistics);
    statsTimer_->start(1000); // Update every second
    
    // Auto-connect
    client_->connectToServer(host_, port_);
}

MainWindow::~MainWindow() {
}

void MainWindow::setupUi() {
    setWindowTitle("Distributed Messaging Client - Detection Viewer");
    resize(1200, 700);
    
    QWidget* centralWidget = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    
    // Connection control area
    QGroupBox* connectionBox = new QGroupBox("Connection Settings", this);
    QHBoxLayout* connectionLayout = new QHBoxLayout(connectionBox);
    
    connectionLayout->addWidget(new QLabel("Host:", this));
    hostEdit_ = new QLineEdit(host_, this);
    connectionLayout->addWidget(hostEdit_);
    
    connectionLayout->addWidget(new QLabel("Port:", this));
    portEdit_ = new QLineEdit(QString::number(port_), this);
    portEdit_->setMaximumWidth(80);
    connectionLayout->addWidget(portEdit_);
    
    connectButton_ = new QPushButton("Connect", this);
    connect(connectButton_, &QPushButton::clicked, this, &MainWindow::onConnectButtonClicked);
    connectionLayout->addWidget(connectButton_);
    
    statusLabel_ = new QLabel("Status: Not Connected", this);
    connectionLayout->addWidget(statusLabel_);
    connectionLayout->addStretch();
    
    mainLayout->addWidget(connectionBox);
    
    // Statistics area
    QGroupBox* statsBox = new QGroupBox("Real-time Statistics", this);
    QHBoxLayout* statsLayout = new QHBoxLayout(statsBox);
    
    statsLabel_ = new QLabel("Total Messages: 0 | Messages/sec: 0 | Total Objects: 0", this);
    statsLabel_->setStyleSheet("font-size: 14px; font-weight: bold;");
    statsLayout->addWidget(statsLabel_);
    
    mainLayout->addWidget(statsBox);
    
    // Detection results table
    QGroupBox* tableBox = new QGroupBox("Detection Results", this);
    QVBoxLayout* tableLayout = new QVBoxLayout(tableBox);
    
    tableWidget_ = new QTableWidget(this);
    tableWidget_->setColumnCount(6);
    tableWidget_->setHorizontalHeaderLabels({"Time", "Source", "Label", "Confidence", "Bounding Box", "Object Count"});
    tableWidget_->horizontalHeader()->setStretchLastSection(false);
    tableWidget_->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    tableWidget_->setAlternatingRowColors(true);
    tableWidget_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableWidget_->setSelectionBehavior(QAbstractItemView::SelectRows);
    
    // Set column widths
    tableWidget_->setColumnWidth(0, 160);
    tableWidget_->setColumnWidth(1, 120);
    tableWidget_->setColumnWidth(2, 100);
    tableWidget_->setColumnWidth(3, 80);
    tableWidget_->setColumnWidth(4, 300);
    tableWidget_->setColumnWidth(5, 80);
    
    tableLayout->addWidget(tableWidget_);
    mainLayout->addWidget(tableBox);
    
    setCentralWidget(centralWidget);
}

void MainWindow::onConnected() {
    statusLabel_->setText("Status: <span style='color: green;'>Connected</span>");
    statusLabel_->setTextFormat(Qt::RichText);
    connectButton_->setText("Disconnect");
    
    // Subscribe to detection messages
    client_->subscribe({"detection"});
}

void MainWindow::onDisconnected() {
    statusLabel_->setText("Status: <span style='color: red;'>Not Connected</span>");
    statusLabel_->setTextFormat(Qt::RichText);
    connectButton_->setText("Connect");
}

void MainWindow::onDetectionReceived(const messaging::DetectionMessage& msg) {
    addDetectionToTable(msg);
    messageCount_++;
    messagesPerSecond_++;
    totalObjects_ += msg.objects.size();
}

void MainWindow::onConnectionError(const QString& error) {
    statusLabel_->setText("Status: <span style='color: red;'>Error - " + error + "</span>");
    statusLabel_->setTextFormat(Qt::RichText);
}

void MainWindow::onConnectButtonClicked() {
    if (client_->isConnected()) {
        client_->disconnect();
    } else {
        host_ = hostEdit_->text();
        port_ = portEdit_->text().toUShort();
        client_->connectToServer(host_, port_);
    }
}

void MainWindow::updateStatistics() {
    statsLabel_->setText(QString("Total Messages: %1 | Messages/sec: %2 | Total Objects: %3")
                         .arg(messageCount_)
                         .arg(messagesPerSecond_)
                         .arg(totalObjects_));
    messagesPerSecond_ = 0;
}

void MainWindow::addDetectionToTable(const messaging::DetectionMessage& msg) {
    // Add a row for each object
    for (const auto& obj : msg.objects) {
        int row = tableWidget_->rowCount();
        tableWidget_->insertRow(row);
        
        // Time
        QDateTime dateTime = QDateTime::fromSecsSinceEpoch(msg.timestamp);
        tableWidget_->setItem(row, 0, new QTableWidgetItem(dateTime.toString("yyyy-MM-dd hh:mm:ss")));
        
        // Source
        tableWidget_->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(msg.source)));
        
        // Label
        tableWidget_->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(obj.label)));
        
        // Confidence
        tableWidget_->setItem(row, 3, new QTableWidgetItem(QString::number(obj.confidence, 'f', 2)));
        
        // Bounding box
        QString bbox = QString("[%1, %2, %3, %4]")
            .arg(obj.bbox[0], 0, 'f', 1)
            .arg(obj.bbox[1], 0, 'f', 1)
            .arg(obj.bbox[2], 0, 'f', 1)
            .arg(obj.bbox[3], 0, 'f', 1);
        tableWidget_->setItem(row, 4, new QTableWidgetItem(bbox));
        
        // Object count
        tableWidget_->setItem(row, 5, new QTableWidgetItem(QString::number(msg.objects.size())));
    }
    
    // Limit table row count
    while (tableWidget_->rowCount() > 1000) {
        tableWidget_->removeRow(0);
    }
    
    // Scroll to bottom
    tableWidget_->scrollToBottom();
}


#include "MainWindow.h"
#include <QApplication>
#include <QCommandLineParser>
#include <iostream>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Distributed Messaging Client");
    app.setApplicationVersion("1.0");
    
    QCommandLineParser parser;
    parser.setApplicationDescription("Qt Client - Subscribe and display detection messages");
    parser.addHelpOption();
    parser.addVersionOption();
    
    QCommandLineOption hostOption(QStringList() << "H" << "host",
                                  "Server host address (default: 127.0.0.1)",
                                  "host", "127.0.0.1");
    parser.addOption(hostOption);
    
    QCommandLineOption portOption(QStringList() << "p" << "port",
                                  "Server port (default: 5555)",
                                  "port", "5555");
    parser.addOption(portOption);
    
    parser.process(app);
    
    QString host = parser.value(hostOption);
    quint16 port = parser.value(portOption).toUShort();
    
    std::cout << "=== Distributed Messaging Qt Client ===" << std::endl;
    std::cout << "Connecting to " << host.toStdString() << ":" << port << std::endl;
    
    MainWindow window(host, port);
    window.show();
    
    return app.exec();
}


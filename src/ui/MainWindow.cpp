#include "MainWindow.h"
#include "../core/DerivedNodes.h"
#include "../core/NetworkEdge.h"
#include "../core/LayoutEngine.h"
#include "../network/NetworkScanner.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QRandomGenerator>
#include <QNetworkInterface>
#include <QDebug>
#include <QCoreApplication>
#include <QRegularExpression>
#include <QCheckBox>
#include <QFileDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    qRegisterMetaType<NodeData>("NodeData"); // Обязательно для передачи между потоками
    
    setupUI();
    // addSampleNodes(); // Уберем моки, теперь будем сканировать реальную сеть
    
    m_layoutEngine = new LayoutEngine(&m_nodes, &m_edges, this);
    m_layoutEngine->start();

    // Настройка сканера и потока
    m_scanner = new NetworkScanner();
    m_scannerThread = new QThread(this);
    m_scanner->moveToThread(m_scannerThread);

    connect(m_scannerThread, &QThread::finished, m_scanner, &QObject::deleteLater);
    connect(this, &MainWindow::destroyed, m_scannerThread, &QThread::quit);
    
    connect(m_scanner, &NetworkScanner::nodeDiscovered, this, &MainWindow::onNodeDiscovered);
    connect(m_scanner, &NetworkScanner::scanProgress, m_progressBar, &QProgressBar::setValue);
    connect(m_scanner, &NetworkScanner::scanFinished, this, &MainWindow::onScanFinished);
    connect(m_scanner, &NetworkScanner::logMessage, m_logArea, &QTextEdit::append);

    m_scannerThread->start();

    setWindowTitle("Network Topology Visualizer");
    resize(800, 600);
}

void MainWindow::setupUI() {
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QHBoxLayout* mainLayout = new QHBoxLayout(centralWidget);

    // Левая панель управления
    QVBoxLayout* sidePanel = new QVBoxLayout();
    sidePanel->setContentsMargins(10, 10, 10, 10);
    
    m_ipInput = new QLineEdit();
    m_ipInput->setPlaceholderText("Напр: 192.168.1 или 192.168.1.10-50");
    m_ipInput->setStyleSheet("background-color: #333; color: white; padding: 5px; border-radius: 3px;");
    m_progressBar = new QProgressBar();
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);

    m_scanButton = new QPushButton("Начать сканирование");
    m_stopButton = new QPushButton("Остановить");
    m_stopButton->setEnabled(false);
    
    m_saveButton = new QPushButton("Сохранить топологию");
    
    QPushButton* detectBtn = new QPushButton("Определить сеть");

    m_nmapCheck = new QCheckBox("Использовать Nmap (глубокий скан)");
    m_nmapCheck->setStyleSheet("color: #00ff00;");

    m_logArea = new QTextEdit();
    m_logArea->setReadOnly(true);
    m_logArea->setStyleSheet("background-color: #1e1e1e; color: #00ff00; font-family: 'Courier New'; font-size: 10pt;");
    m_logArea->setPlaceholderText("Логи сканирования будут здесь...");

    sidePanel->addWidget(new QLabel("Диапазон сети:"));
    sidePanel->addWidget(m_ipInput);
    sidePanel->addWidget(detectBtn);
    sidePanel->addWidget(m_nmapCheck);
    
    QHBoxLayout* controlBtns = new QHBoxLayout();
    controlBtns->addWidget(m_scanButton);
    controlBtns->addWidget(m_stopButton);
    sidePanel->addLayout(controlBtns);
    
    sidePanel->addWidget(m_saveButton);
    sidePanel->addWidget(m_progressBar);
    sidePanel->addWidget(new QLabel("Лог событий:"));
    sidePanel->addWidget(m_logArea);
    sidePanel->addStretch();

    // Правая часть с графом
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(-1000, -1000, 2000, 2000);
    m_scene->setBackgroundBrush(QBrush(QColor(30, 30, 30)));

    m_view = new TopologyView(m_scene);
    
    mainLayout->addLayout(sidePanel, 1);
    mainLayout->addWidget(m_view, 4);

    connect(m_scanButton, &QPushButton::clicked, this, &MainWindow::onStartScan);
    connect(m_stopButton, &QPushButton::clicked, this, &MainWindow::onStopScan);
    connect(m_saveButton, &QPushButton::clicked, this, &MainWindow::onSaveTopology);
    connect(detectBtn, &QPushButton::clicked, this, &MainWindow::onDetectNetwork);
}

void MainWindow::addSampleNodes() {
    // Демонстрация полиморфизма
    Router* router = new Router("192.168.1.1");
    Workstation* ws1 = new Workstation("192.168.1.10");
    Server* server = new Server("192.168.1.50");

    m_scene->addItem(router);
    m_scene->addItem(ws1);
    m_scene->addItem(server);
    
    m_nodes << router << ws1 << server;

    // Расставим их (теперь это не обязательно, но для начала полезно)
    router->setPos(0, 0);
    ws1->setPos(-50, 50);
    server->setPos(50, 50);

    // Добавим связи и зарегистрируем их в узлах
    NetworkEdge* edge1 = new NetworkEdge(router, ws1);
    NetworkEdge* edge2 = new NetworkEdge(router, server);

    m_scene->addItem(edge1);
    m_scene->addItem(edge2);
    
    m_edges << edge1 << edge2;

    router->addEdge(edge1);
    ws1->addEdge(edge1);
    
    router->addEdge(edge2);
    server->addEdge(edge2);
}

void MainWindow::onStartScan() {
    m_scanButton->setEnabled(false);
    m_stopButton->setEnabled(true);
    m_progressBar->setValue(0);
    m_logArea->clear();
    
    m_scanner->setUseNmap(m_nmapCheck->isChecked());

    QMetaObject::invokeMethod(m_scanner, "startScan", Qt::QueuedConnection, 
                              Q_ARG(QString, m_ipInput->text()));
}

void MainWindow::onDetectNetwork() {
    m_logArea->append("Определение активных сетевых интерфейсов...");
    
    QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces();
    for (const QNetworkInterface &interface : interfaces) {
        // Ищем активный, работающий интерфейс, который не является loopback (127.0.0.1)
        if (interface.flags().testFlag(QNetworkInterface::IsUp) && 
            !interface.flags().testFlag(QNetworkInterface::IsLoopBack)) {
            
            QList<QNetworkAddressEntry> entries = interface.addressEntries();
            for (const QNetworkAddressEntry &entry : entries) {
                if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol) {
                    QString ip = entry.ip().toString();
                    QString mask = entry.netmask().toString();
                    
                    m_logArea->append(QString("Обнаружен интерфейс: %1 (%2)").arg(interface.humanReadableName()).arg(ip));
                    
                    // Упрощенная логика для маски 255.255.255.0
                    QStringList parts = ip.split('.');
                    if (parts.size() == 4) {
                        QString baseIp = QString("%1.%2.%3").arg(parts[0]).arg(parts[1]).arg(parts[2]);
                        m_ipInput->setText(baseIp);
                        m_logArea->append(QString("Установлен диапазон: %1.x").arg(baseIp));
                        return;
                    }
                }
            }
        }
    }
    m_logArea->append("Не удалось автоматически определить подсеть.");
}

void MainWindow::onNodeDiscovered(const NodeData& data) {
    qDebug() << "UI received new node:" << data.ip << data.hostname;
    addNewNode(data);
}

void MainWindow::onScanFinished() {
    m_scanButton->setEnabled(true);
    m_stopButton->setEnabled(false);
}

void MainWindow::onStopScan() {
    m_logArea->append("<font color='red'>--- Прерывание сканирования по запросу пользователя ---</font>");
    QMetaObject::invokeMethod(m_scanner, "stopScan", Qt::QueuedConnection);
}

void MainWindow::onSaveTopology() {
    QString fileName = QFileDialog::getSaveFileName(this, "Сохранить топологию", "", "JSON Files (*.json)");
    if (fileName.isEmpty()) return;

    QJsonObject root;
    QJsonArray nodesArray;
    
    for (NetworkNode* node : m_nodes) {
        QJsonObject nodeObj;
        nodeObj["ip"] = node->ip();
        nodeObj["hostname"] = node->hostname();
        nodeObj["x"] = node->x();
        nodeObj["y"] = node->y();
        
        // Определяем тип для сохранения
        if (dynamic_cast<Router*>(node)) nodeObj["type"] = "Router";
        else if (dynamic_cast<Server*>(node)) nodeObj["type"] = "Server";
        else if (dynamic_cast<ServiceNode*>(node)) nodeObj["type"] = "Service";
        else nodeObj["type"] = "Workstation";
        
        nodesArray.append(nodeObj);
    }
    
    root["nodes"] = nodesArray;

    QJsonDocument doc(root);
    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson());
        file.close();
        m_logArea->append("<font color='cyan'>[!] Топология успешно сохранена в: " + fileName + "</font>");
    }
}

void MainWindow::addNewNode(const NodeData& data) {
    // Проверим, нет ли уже такого узла
    for (NetworkNode* n : m_nodes) {
        if (n->ip() == data.ip) return;
    }

    NetworkNode* newNode = nullptr;
    if (data.hostname.contains("Router")) {
        newNode = new Router(data.ip);
    } else if (data.hostname.contains("Server")) {
        newNode = new Server(data.ip);
    } else {
        newNode = new Workstation(data.ip);
    }

    if (!newNode) return; // Защита от SIGSEGV
    
    newNode->setHostname(data.hostname);
    newNode->setStatus(NetworkNode::Status::Online);
    
    if (!data.serviceDetails.isEmpty()) {
        newNode->setToolTip(QString("IP: %1\nServices:\n%2").arg(data.ip).arg(data.serviceDetails));
    } else {
        newNode->setToolTip(QString("IP: %1\nHostname: %2").arg(data.ip).arg(data.hostname));
    }

    m_scene->addItem(newNode);
    // m_nodes << newNode; // ПЕРЕНЕСЛИ ВНИЗ
    
    // 1. Создаем узлы для портов (как и раньше)
    for (int port : data.openPorts) {
        ServiceNode* svcNode = new ServiceNode(data.ip, port);
        svcNode->setPos(newNode->pos()); // Сразу даем координаты
        m_scene->addItem(svcNode);
        m_nodes << svcNode;

        NetworkEdge* svcEdge = new NetworkEdge(newNode, svcNode);
        m_scene->addItem(svcEdge);
        m_edges << svcEdge;
        newNode->addEdge(svcEdge);
        svcNode->addEdge(svcEdge);

        svcNode->setPos(newNode->x() + QRandomGenerator::global()->bounded(20) - 10,
                        newNode->y() + QRandomGenerator::global()->bounded(20) - 10);
    }

    // 2. РЕАКТИВНАЯ ТОПОЛОГИЯ:
    Router* mainRouter = nullptr;
    for (NetworkNode* n : m_nodes) {
        if (Router* r = dynamic_cast<Router*>(n)) {
            mainRouter = r;
            break; 
        }
    }

    if (mainRouter) {
        if (dynamic_cast<Router*>(newNode)) {
            // Если мы добавили роутер - подключаем к нему всех, у кого еще нет связей с роутерами
            for (NetworkNode* n : m_nodes) {
                if (n != newNode && !dynamic_cast<ServiceNode*>(n) && !dynamic_cast<Router*>(n)) {
                    // Проверяем, есть ли уже связь
                    bool connected = false;
                    for (NetworkEdge* e : n->edges()) {
                        if (dynamic_cast<Router*>(e->sourceNode()) || dynamic_cast<Router*>(e->destNode())) {
                            connected = true;
                            break;
                        }
                    }
                    if (!connected) {
                        NetworkEdge* edge = new NetworkEdge(newNode, n);
                        m_scene->addItem(edge);
                        m_edges << edge;
                        newNode->addEdge(edge);
                        n->addEdge(edge);
                    }
                }
            }
        } else if (!dynamic_cast<ServiceNode*>(newNode)) {
            // Если добавили обычный узел - сразу цепляем к роутеру
            NetworkEdge* edge = new NetworkEdge(mainRouter, newNode);
            m_scene->addItem(edge);
            m_edges << edge;
            mainRouter->addEdge(edge);
            newNode->addEdge(edge);
        }
    }

    // Рандомная позиция в центре для начала
    int rx = QRandomGenerator::global()->bounded(100) - 50;
    int ry = QRandomGenerator::global()->bounded(100) - 50;
    newNode->setPos(rx, ry);

    m_nodes << newNode; // Добавляем в список ТОЛЬКО КОГДА ВСЁ ГОТОВО
}

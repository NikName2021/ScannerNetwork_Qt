#include "MainWindow.h"
#include "../core/DerivedNodes.h"
#include "../core/NetworkEdge.h"
#include "../core/LayoutEngine.h"
#include "../network/NetworkScanner.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QRandomGenerator>
#include <QNetworkInterface>
#include <QDebug>
#include <QFileDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QSvgGenerator>
#include <QPainter>
#include <QMessageBox>
#include <QStatusBar>
#include <QCoreApplication>
#include <QRegularExpression>
#include <QClipboard>
#include <QApplication>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    qRegisterMetaType<NodeData>("NodeData");

    setupUI();

    m_layoutEngine = new LayoutEngine(&m_nodes, &m_edges, this);
    m_layoutEngine->start();

    m_scanner       = new NetworkScanner();
    m_scannerThread = new QThread(this);
    m_scanner->moveToThread(m_scannerThread);

    connect(m_scannerThread, &QThread::finished, m_scanner, &QObject::deleteLater);

    connect(m_scanner, &NetworkScanner::nodeDiscovered, this, &MainWindow::onNodeDiscovered);
    connect(m_scanner, &NetworkScanner::scanProgress,   m_progressBar, &QProgressBar::setValue);
    connect(m_scanner, &NetworkScanner::scanFinished,   this, &MainWindow::onScanFinished);
    connect(m_scanner, &NetworkScanner::logMessage,     m_logArea,     &QTextEdit::append);

    m_scannerThread->start();

    setWindowTitle("Network Topology Visualizer");
    resize(1100, 700);
}

MainWindow::~MainWindow() {
    m_autoScanTimer->stop();
    m_scannerThread->quit();
    m_scannerThread->wait(3000);
}

void MainWindow::setupUI() {
    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(4);

    auto *sidePanel = new QVBoxLayout();
    sidePanel->setSpacing(6);

    auto *grpScan = new QGroupBox("Сканирование");
    grpScan->setStyleSheet("QGroupBox{color:#aaa;border:1px solid #444;border-radius:4px;margin-top:6px;}"
                           "QGroupBox::title{subcontrol-origin:margin;left:8px;}");
    auto *grpScanL = new QVBoxLayout(grpScan);

    m_ipInput = new QLineEdit();
    m_ipInput->setPlaceholderText("192.168.1  или  192.168.1.10-50");
    m_ipInput->setStyleSheet("background:#2a2a2a;color:white;padding:5px;border-radius:3px;");

    auto *detectBtn = new QPushButton("Определить сеть");

    m_nmapCheck = new QCheckBox("Использовать Nmap (глубокий скан)");
    m_nmapCheck->setStyleSheet("color:#00ff00;");

    auto *btnRow = new QHBoxLayout();
    m_scanButton = new QPushButton("▶ Сканировать");
    m_stopButton = new QPushButton("■ Стоп");
    m_stopButton->setEnabled(false);
    btnRow->addWidget(m_scanButton);
    btnRow->addWidget(m_stopButton);

    m_progressBar = new QProgressBar();
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setStyleSheet("QProgressBar{background:#222;border-radius:3px;}"
                                 "QProgressBar::chunk{background:#00aa00;border-radius:3px;}");

    grpScanL->addWidget(new QLabel("Диапазон IP:"));
    grpScanL->addWidget(m_ipInput);
    grpScanL->addWidget(detectBtn);
    grpScanL->addWidget(m_nmapCheck);
    grpScanL->addLayout(btnRow);
    grpScanL->addWidget(m_progressBar);

    auto *grpAuto = new QGroupBox("Авто-обновление");
    grpAuto->setStyleSheet(grpScan->styleSheet());
    auto *grpAutoL = new QVBoxLayout(grpAuto);

    m_autoScanCheck = new QCheckBox("Включить периодическое сканирование");
    m_autoScanCheck->setStyleSheet("color:#aaffaa;");

    auto *intervalRow = new QHBoxLayout();
    intervalRow->addWidget(new QLabel("Интервал (сек):"));
    m_scanIntervalSpin = new QSpinBox();
    m_scanIntervalSpin->setRange(10, 3600);
    m_scanIntervalSpin->setValue(60);
    m_scanIntervalSpin->setStyleSheet("background:#2a2a2a;color:white;");
    intervalRow->addWidget(m_scanIntervalSpin);

    grpAutoL->addWidget(m_autoScanCheck);
    grpAutoL->addLayout(intervalRow);

    m_autoScanTimer = new QTimer(this);
    connect(m_autoScanCheck, &QCheckBox::toggled, this, &MainWindow::onAutoScanToggled);
    connect(m_autoScanTimer, &QTimer::timeout, this, &MainWindow::onStartScan);

    auto *grpFilter = new QGroupBox("Фильтр узлов");
    grpFilter->setStyleSheet(grpScan->styleSheet());
    auto *grpFilterL = new QVBoxLayout(grpFilter);

    m_filterInput = new QLineEdit();
    m_filterInput->setPlaceholderText("Поиск по IP...");
    m_filterInput->setStyleSheet("background:#2a2a2a;color:white;padding:4px;border-radius:3px;");

    m_typeFilter = new QComboBox();
    m_typeFilter->setStyleSheet("background:#2a2a2a;color:white;");
    m_typeFilter->addItems({"Все типы", "Роутеры", "Серверы", "Рабочие станции", "Сервисы"});

    grpFilterL->addWidget(m_filterInput);
    grpFilterL->addWidget(m_typeFilter);

    connect(m_filterInput, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(m_typeFilter,  qOverload<int>(&QComboBox::currentIndexChanged), this, &MainWindow::onFilterChanged);

    auto *grpFile = new QGroupBox("Топология");
    grpFile->setStyleSheet(grpScan->styleSheet());
    auto *grpFileL = new QGridLayout(grpFile);

    m_saveButton      = new QPushButton("💾 Сохранить");
    m_loadButton      = new QPushButton("📂 Загрузить");
    m_exportPngButton = new QPushButton("🖼 Экспорт PNG");
    m_exportSvgButton = new QPushButton("📄 Экспорт SVG");

    grpFileL->addWidget(m_saveButton,      0, 0);
    grpFileL->addWidget(m_loadButton,      0, 1);
    grpFileL->addWidget(m_exportPngButton, 1, 0);
    grpFileL->addWidget(m_exportSvgButton, 1, 1);

    m_logArea = new QTextEdit();
    m_logArea->setReadOnly(true);
    m_logArea->setMaximumHeight(200);
    m_logArea->setStyleSheet(
        "background:#1a1a1a;color:#00ff00;font-family:'Courier New';font-size:9pt;");
    m_logArea->setPlaceholderText("Логи сканирования...");

    m_nodeInfoPanel = new QGroupBox("Выберите узел на карте");
    m_nodeInfoPanel->setStyleSheet(
        "QGroupBox{color:#7af;border:1px solid #446;border-radius:4px;margin-top:6px;}"
        "QGroupBox::title{subcontrol-origin:margin;left:8px;}");
    auto *nodeInfoL = new QVBoxLayout(m_nodeInfoPanel);
    nodeInfoL->setSpacing(3);

    auto makeInfoRow = [&](const QString &label, QLabel *&valueLabel) {
        auto *row = new QHBoxLayout();
        auto *lbl = new QLabel(label);
        lbl->setStyleSheet("color:#888;font-size:9pt;");
        lbl->setFixedWidth(70);
        valueLabel = new QLabel("—");
        valueLabel->setStyleSheet("color:#ddd;font-size:9pt;");
        row->addWidget(lbl);
        row->addWidget(valueLabel, 1);
        nodeInfoL->addLayout(row);
    };

    makeInfoRow("IP:",       m_nodeInfoIp);
    makeInfoRow("Hostname:", m_nodeInfoHostname);
    makeInfoRow("Статус:",   m_nodeInfoStatus);
    makeInfoRow("Тип:",      m_nodeInfoType);

    nodeInfoL->addWidget(new QLabel("Порты / сервисы:"));
    m_nodeInfoPorts = new QTextEdit();
    m_nodeInfoPorts->setReadOnly(true);
    m_nodeInfoPorts->setFixedHeight(80);
    m_nodeInfoPorts->setStyleSheet(
        "background:#1a1a2a;color:#aaf;font-family:'Courier New';font-size:8pt;");
    nodeInfoL->addWidget(m_nodeInfoPorts);

    auto *nodeBtnRow = new QHBoxLayout();
    m_nodePingBtn   = new QPushButton("📡 Ping");
    m_nodeCopyIpBtn = new QPushButton("📋 Копировать IP");
    m_nodePingBtn->setEnabled(false);
    m_nodeCopyIpBtn->setEnabled(false);
    nodeBtnRow->addWidget(m_nodePingBtn);
    nodeBtnRow->addWidget(m_nodeCopyIpBtn);
    nodeInfoL->addLayout(nodeBtnRow);

    connect(m_nodePingBtn,   &QPushButton::clicked, this, &MainWindow::onPingSelectedNode);
    connect(m_nodeCopyIpBtn, &QPushButton::clicked, this, &MainWindow::onCopySelectedIp);

    sidePanel->addWidget(grpScan);
    sidePanel->addWidget(grpAuto);
    sidePanel->addWidget(grpFilter);
    sidePanel->addWidget(grpFile);
    sidePanel->addWidget(m_nodeInfoPanel);
    sidePanel->addWidget(new QLabel("Лог событий:"));
    sidePanel->addWidget(m_logArea);
    sidePanel->addStretch();

    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(-1500, -1500, 3000, 3000);
    m_scene->setBackgroundBrush(QBrush(QColor(20, 20, 30)));

    m_view = new TopologyView(m_scene);

    mainLayout->addLayout(sidePanel, 1);
    mainLayout->addWidget(m_view, 4);

    m_statusLabel = new QLabel("Узлов: 0  Рёбер: 0");
    statusBar()->addWidget(m_statusLabel);
    statusBar()->setStyleSheet("background:#1e1e1e;color:#aaa;");

    connect(m_scanButton,      &QPushButton::clicked, this, &MainWindow::onStartScan);
    connect(m_stopButton,      &QPushButton::clicked, this, &MainWindow::onStopScan);
    connect(m_saveButton,      &QPushButton::clicked, this, &MainWindow::onSaveTopology);
    connect(m_loadButton,      &QPushButton::clicked, this, &MainWindow::onLoadTopology);
    connect(m_exportPngButton, &QPushButton::clicked, this, &MainWindow::onExportPng);
    connect(m_exportSvgButton, &QPushButton::clicked, this, &MainWindow::onExportSvg);
    connect(detectBtn,         &QPushButton::clicked, this, &MainWindow::onDetectNetwork);

    central->setStyleSheet("background:#252535;color:#ccc;");

    connect(m_scene, &QGraphicsScene::selectionChanged, this, &MainWindow::onNodeSelected);
}

void MainWindow::updateStatusBar() {
    m_statusLabel->setText(
        QString("Узлов: %1  Рёбер: %2").arg(m_nodes.size()).arg(m_edges.size()));
}

void MainWindow::clearTopology() {
    m_layoutEngine->stop();

    for (NetworkEdge *e : m_edges) {
        m_scene->removeItem(e);
        delete e;
    }
    m_edges.clear();

    for (NetworkNode *n : m_nodes) {
        m_scene->removeItem(n);
        delete n;
    }
    m_nodes.clear();

    m_layoutEngine->start();
    updateStatusBar();
}

void MainWindow::connectEdge(NetworkNode *src, NetworkNode *dst) {
    auto *edge = new NetworkEdge(src, dst);
    m_scene->addItem(edge);
    m_edges << edge;
    src->addEdge(edge);
    dst->addEdge(edge);
}

void MainWindow::onStartScan() {
    if (!m_scanButton->isEnabled()) return;

    m_scanButton->setEnabled(false);
    m_stopButton->setEnabled(true);
    m_progressBar->setValue(0);
    m_logArea->clear();

    m_scanner->setUseNmap(m_nmapCheck->isChecked());
    QMetaObject::invokeMethod(m_scanner, "startScan", Qt::QueuedConnection,
                              Q_ARG(QString, m_ipInput->text()));
}

void MainWindow::onStopScan() {
    m_logArea->append("<font color='red'>--- Прерывание сканирования ---</font>");
    QMetaObject::invokeMethod(m_scanner, "stopScan", Qt::QueuedConnection);
}

void MainWindow::onScanFinished() {
    m_scanButton->setEnabled(true);
    m_stopButton->setEnabled(false);
    updateStatusBar();
}

void MainWindow::onDetectNetwork() {
    m_logArea->append("Определение активных сетевых интерфейсов...");
    const auto interfaces = QNetworkInterface::allInterfaces();
    for (const QNetworkInterface &iface : interfaces) {
        if (!iface.flags().testFlag(QNetworkInterface::IsUp) ||
             iface.flags().testFlag(QNetworkInterface::IsLoopBack)) continue;

        for (const QNetworkAddressEntry &entry : iface.addressEntries()) {
            if (entry.ip().protocol() != QAbstractSocket::IPv4Protocol) continue;
            const QString ip = entry.ip().toString();
            m_logArea->append(
                QString("Обнаружен интерфейс: %1 (%2)").arg(iface.humanReadableName()).arg(ip));
            const QStringList parts = ip.split('.');
            if (parts.size() == 4) {
                QString base = QString("%1.%2.%3").arg(parts[0]).arg(parts[1]).arg(parts[2]);
                m_ipInput->setText(base);
                m_logArea->append(QString("Установлен диапазон: %1.x").arg(base));
                return;
            }
        }
    }
    m_logArea->append("Не удалось автоматически определить подсеть.");
}

void MainWindow::onNodeDiscovered(const NodeData &data) {
    addNewNode(data);
}

void MainWindow::onAutoScanToggled(bool on) {
    if (on) {
        m_autoScanTimer->start(m_scanIntervalSpin->value() * 1000);
        m_logArea->append(
            QString("<font color='cyan'>[Авто] Периодическое сканирование каждые %1 сек.</font>")
            .arg(m_scanIntervalSpin->value()));
    } else {
        m_autoScanTimer->stop();
        m_logArea->append("<font color='cyan'>[Авто] Периодическое сканирование отключено.</font>");
    }
}

void MainWindow::onFilterChanged() {
    applyFilter();
}

void MainWindow::applyFilter() {
    const QString filterText = m_filterInput->text().toLower();
    const int     typeIdx    = m_typeFilter->currentIndex();

    for (NetworkNode *node : std::as_const(m_nodes)) {
        bool ipMatch = filterText.isEmpty() || node->ip().toLower().contains(filterText);

        bool typeMatch = true;
        if (typeIdx == 1) typeMatch = (dynamic_cast<Router*>(node) != nullptr);
        else if (typeIdx == 2) typeMatch = (dynamic_cast<Server*>(node) != nullptr);
        else if (typeIdx == 3) typeMatch = (dynamic_cast<Workstation*>(node) != nullptr);
        else if (typeIdx == 4) typeMatch = (dynamic_cast<ServiceNode*>(node) != nullptr);

        node->setVisible(ipMatch && typeMatch);
    }

    for (NetworkEdge *edge : std::as_const(m_edges)) {
        NetworkNode *src = edge->sourceNode();
        NetworkNode *dst = edge->destNode();
        const bool visible = src && dst && src->isVisible() && dst->isVisible();
        edge->setVisible(visible);
    }
}

void MainWindow::addNewNode(const NodeData &data) {

    for (NetworkNode *n : m_nodes) {
        if (!dynamic_cast<ServiceNode*>(n) && n->ip() == data.ip) return;
    }

    NetworkNode *newNode = nullptr;
    if (data.hostname.contains("Router") || data.hostname.contains("Gateway")) {
        newNode = new Router(data.ip);
    } else if (data.hostname.contains("Server")) {
        newNode = new Server(data.ip);
    } else {
        newNode = new Workstation(data.ip);
    }

    newNode->setHostname(data.hostname);
    newNode->setStatus(NetworkNode::Status::Online);

    if (!data.serviceDetails.isEmpty()) {
        newNode->setToolTip(
            QString("IP: %1\nHostname: %2\nСервисы:\n%3")
            .arg(data.ip).arg(data.hostname).arg(data.serviceDetails));
    } else {
        newNode->setToolTip(
            QString("IP: %1\nHostname: %2").arg(data.ip).arg(data.hostname));
    }

    newNode->setOpenPorts(data.openPorts);
    newNode->setServiceDetails(data.serviceDetails);

    const int rx = QRandomGenerator::global()->bounded(100) - 50;
    const int ry = QRandomGenerator::global()->bounded(100) - 50;
    newNode->setPos(rx, ry);
    m_scene->addItem(newNode);
    m_nodes << newNode;

    for (int port : data.openPorts) {
        auto *svcNode = new ServiceNode(data.ip, port);
        svcNode->setPos(rx + QRandomGenerator::global()->bounded(30) - 15,
                        ry + QRandomGenerator::global()->bounded(30) - 15);
        m_scene->addItem(svcNode);
        m_nodes << svcNode;
        connectEdge(newNode, svcNode);
    }

    Router *subnetRouter = nullptr;
    QString nodeIp = newNode->ip();
    int lastDotNode = nodeIp.lastIndexOf('.');
    QString nodeSubnet = (lastDotNode > 0) ? nodeIp.left(lastDotNode) : "";

    for (NetworkNode *n : m_nodes) {
        if (auto *r = dynamic_cast<Router*>(n)) {
            QString rIp = r->ip();
            int lastDotR = rIp.lastIndexOf('.');
            QString rSubnet = (lastDotR > 0) ? rIp.left(lastDotR) : "";
            if (rSubnet == nodeSubnet) {
                subnetRouter = r;
                break;
            }
        }
    }

    if (!subnetRouter) {
        for (NetworkNode *n : m_nodes) {
            if (auto *r = dynamic_cast<Router*>(n)) { subnetRouter = r; break; }
        }
    }

    if (subnetRouter && !dynamic_cast<ServiceNode*>(newNode)) {
        if (dynamic_cast<Router*>(newNode)) {
            for (NetworkNode *n : m_nodes) {
                if (n == newNode || dynamic_cast<ServiceNode*>(n) || dynamic_cast<Router*>(n)) continue;
                bool hasRouter = false;
                for (NetworkEdge *e : n->edges()) {
                    if (dynamic_cast<Router*>(e->sourceNode()) || dynamic_cast<Router*>(e->destNode())) {
                        hasRouter = true; break;
                    }
                }
                if (!hasRouter) connectEdge(newNode, n);
            }
        } else {
            connectEdge(subnetRouter, newNode);
        }
    }

    updateStatusBar();
    applyFilter();
}

void MainWindow::onSaveTopology() {
    QString fileName = QFileDialog::getSaveFileName(
        this, "Сохранить топологию", "", "JSON Files (*.json)");
    if (fileName.isEmpty()) return;

    QMap<NetworkNode*, int> nodeIndex;
    for (int i = 0; i < m_nodes.size(); ++i) nodeIndex[m_nodes[i]] = i;

    QJsonArray nodesArray;
    for (NetworkNode *node : m_nodes) {
        QJsonObject obj;
        obj["ip"]       = node->ip();
        obj["hostname"] = node->hostname();
        obj["x"]        = node->x();
        obj["y"]        = node->y();

        if (dynamic_cast<Router*>(node))       obj["type"] = "Router";
        else if (dynamic_cast<Server*>(node))  obj["type"] = "Server";
        else if (auto *sn = dynamic_cast<ServiceNode*>(node)) {
            obj["type"] = "Service";
            obj["port"] = sn->port();
        } else {
            obj["type"] = "Workstation";
        }
        nodesArray.append(obj);
    }

    QJsonArray edgesArray;
    for (NetworkEdge *edge : m_edges) {
        NetworkNode *src = edge->sourceNode();
        NetworkNode *dst = edge->destNode();
        if (!src || !dst) continue;
        QJsonObject obj;
        obj["source"] = nodeIndex.value(src, -1);
        obj["dest"]   = nodeIndex.value(dst, -1);
        edgesArray.append(obj);
    }

    QJsonObject root;
    root["nodes"] = nodesArray;
    root["edges"] = edgesArray;

    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(root).toJson());
        file.close();
        m_logArea->append(
            "<font color='cyan'>[✓] Топология сохранена: " + fileName + "</font>");
    } else {
        m_logArea->append("<font color='red'>[!] Ошибка записи файла!</font>");
    }
}

void MainWindow::onLoadTopology() {
    const QString fileName = QFileDialog::getOpenFileName(
        this, "Загрузить топологию", "", "JSON Files (*.json)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл: " + fileName);
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (doc.isNull() || !doc.isObject()) {
        QMessageBox::warning(this, "Ошибка", "Неверный формат JSON.");
        return;
    }

    clearTopology();
    const QJsonObject root = doc.object();

    const QJsonArray nodesArr = root["nodes"].toArray();
    QMap<int, NetworkNode*> idxToNode;

    for (int i = 0; i < nodesArr.size(); ++i) {
        const QJsonObject obj  = nodesArr[i].toObject();
        const QString type     = obj["type"].toString();
        const QString ip       = obj["ip"].toString();
        const QString hostname = obj["hostname"].toString();
        const double  x        = obj["x"].toDouble();
        const double  y        = obj["y"].toDouble();

        NetworkNode *node = nullptr;
        if (type == "Router") {
            node = new Router(ip);
        } else if (type == "Server") {
            node = new Server(ip);
        } else if (type == "Service") {
            node = new ServiceNode(ip, obj["port"].toInt(0));
        } else {
            node = new Workstation(ip);
        }

        node->setHostname(hostname);
        node->setPos(x, y);
        node->setToolTip(QString("IP: %1\nHostname: %2").arg(ip).arg(hostname));
        m_scene->addItem(node);
        m_nodes << node;
        idxToNode[i] = node;
    }

    const QJsonArray edgesArr = root["edges"].toArray();
    if (!edgesArr.isEmpty()) {
        for (const QJsonValue &val : edgesArr) {
            const QJsonObject obj = val.toObject();
            const int srcIdx = obj["source"].toInt(-1);
            const int dstIdx = obj["dest"].toInt(-1);
            if (srcIdx >= 0 && dstIdx >= 0 &&
                idxToNode.contains(srcIdx) && idxToNode.contains(dstIdx)) {
                connectEdge(idxToNode[srcIdx], idxToNode[dstIdx]);
            }
        }
    } else {

        for (NetworkNode *n : m_nodes) {
            if (dynamic_cast<Router*>(n) || dynamic_cast<ServiceNode*>(n)) continue;

            QString nodeIp = n->ip();
            int lastDotNode = nodeIp.lastIndexOf('.');
            QString nodeSubnet = (lastDotNode > 0) ? nodeIp.left(lastDotNode) : "";

            Router *subnetRouter = nullptr;
            for (NetworkNode *other : m_nodes) {
                if (auto *r = dynamic_cast<Router*>(other)) {
                    QString rIp = r->ip();
                    int lastDotR = rIp.lastIndexOf('.');
                    QString rSubnet = (lastDotR > 0) ? rIp.left(lastDotR) : "";
                    if (rSubnet == nodeSubnet) {
                        subnetRouter = r;
                        break;
                    }
                }
            }

            if (!subnetRouter) {
                for (NetworkNode *other : m_nodes) {
                    if (auto *r = dynamic_cast<Router*>(other)) {
                        subnetRouter = r;
                        break;
                    }
                }
            }

            if (subnetRouter) {
                connectEdge(subnetRouter, n);
            }
        }
    }

    m_logArea->append(
        QString("<font color='cyan'>[✓] Загружено: %1 узлов, %2 рёбер из %3</font>")
        .arg(m_nodes.size()).arg(m_edges.size()).arg(fileName));
    updateStatusBar();
}

void MainWindow::onExportPng() {
    const QString fileName = QFileDialog::getSaveFileName(
        this, "Экспорт PNG", "topology.png", "PNG Images (*.png)");
    if (fileName.isEmpty()) return;

    const QRectF rect = m_scene->itemsBoundingRect().adjusted(-40, -40, 40, 40);
    if (rect.isEmpty()) {
        QMessageBox::warning(this, "Пусто", "Нет узлов для экспорта.");
        return;
    }

    QImage image(rect.size().toSize(), QImage::Format_ARGB32);
    image.fill(QColor(20, 20, 30));

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    m_scene->render(&painter, QRectF(), rect);
    painter.end();

    if (image.save(fileName)) {
        m_logArea->append("<font color='cyan'>[✓] Экспорт PNG: " + fileName + "</font>");
    } else {
        m_logArea->append("<font color='red'>[!] Ошибка сохранения PNG!</font>");
    }
}

void MainWindow::onExportSvg() {
    const QString fileName = QFileDialog::getSaveFileName(
        this, "Экспорт SVG", "topology.svg", "SVG Files (*.svg)");
    if (fileName.isEmpty()) return;

    const QRectF rect = m_scene->itemsBoundingRect().adjusted(-40, -40, 40, 40);
    if (rect.isEmpty()) {
        QMessageBox::warning(this, "Пусто", "Нет узлов для экспорта.");
        return;
    }

    QSvgGenerator generator;
    generator.setFileName(fileName);
    generator.setSize(rect.size().toSize());
    generator.setViewBox(rect);
    generator.setTitle("Network Topology");
    generator.setDescription("Exported by Network Topology Visualizer");

    QPainter painter(&generator);
    painter.setRenderHint(QPainter::Antialiasing);
    m_scene->render(&painter, QRectF(), rect);
    painter.end();

    m_logArea->append("<font color='cyan'>[✓] Экспорт SVG: " + fileName + "</font>");
}

void MainWindow::onNodeSelected() {

    NetworkNode *node = nullptr;
    for (QGraphicsItem *item : m_scene->selectedItems()) {
        if (auto *n = dynamic_cast<NetworkNode*>(item)) {
            node = n;
            break;
        }
    }

    m_selectedNode = node;

    if (!node) {
        m_nodeInfoPanel->setTitle("Выберите узел на карте");
        m_nodeInfoIp->setText("—");
        m_nodeInfoHostname->setText("—");
        m_nodeInfoStatus->setText("—");
        m_nodeInfoType->setText("—");
        m_nodeInfoPorts->clear();
        m_nodePingBtn->setEnabled(false);
        m_nodeCopyIpBtn->setEnabled(false);
        return;
    }

    m_nodeInfoPanel->setTitle("Узел: " + node->ip());
    m_nodeInfoIp->setText(node->ip());
    m_nodeInfoHostname->setText(node->hostname());

    switch (node->status()) {
        case NetworkNode::Status::Online:   m_nodeInfoStatus->setText("🟢 Online");   break;
        case NetworkNode::Status::Offline:  m_nodeInfoStatus->setText("⚫ Offline");  break;
        case NetworkNode::Status::Warning:  m_nodeInfoStatus->setText("🔴 Warning");  break;
        case NetworkNode::Status::Scanning: m_nodeInfoStatus->setText("🟡 Scanning"); break;
    }

    if (dynamic_cast<Router*>(node))          m_nodeInfoType->setText("🔀 Роутер");
    else if (dynamic_cast<Server*>(node))     m_nodeInfoType->setText("🖥 Сервер");
    else if (dynamic_cast<ServiceNode*>(node))m_nodeInfoType->setText("⚙ Сервис");
    else                                      m_nodeInfoType->setText("💻 Рабочая станция");

    QString portsText;
    if (!node->openPorts().isEmpty()) {
        for (int p : node->openPorts())
            portsText += QString("• :%1\n").arg(p);
    }
    if (!node->serviceDetails().isEmpty())
        portsText += "\n" + node->serviceDetails();

    m_nodeInfoPorts->setText(
        portsText.trimmed().isEmpty() ? "Нет открытых портов" : portsText.trimmed());

    m_nodePingBtn->setEnabled(true);
    m_nodeCopyIpBtn->setEnabled(true);
}

void MainWindow::onPingSelectedNode() {
    if (!m_selectedNode) return;
    QMetaObject::invokeMethod(m_scanner, "pingHost", Qt::QueuedConnection,
                              Q_ARG(QString, m_selectedNode->ip()));
}

void MainWindow::onCopySelectedIp() {
    if (!m_selectedNode) return;
    QApplication::clipboard()->setText(m_selectedNode->ip());
    m_logArea->append(
        QString("<font color='cyan'>[✓] Скопировано: %1</font>").arg(m_selectedNode->ip()));
}

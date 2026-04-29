#include "MainWindow.h"
#include "../core/DerivedNodes.h"
#include "../core/NetworkEdge.h"
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setupUI();
    addSampleNodes();
    
    setWindowTitle("Network Topology Visualizer");
    resize(800, 600);
}

void MainWindow::setupUI() {
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(-1000, -1000, 2000, 2000);
    m_scene->setBackgroundBrush(QBrush(QColor(30, 30, 30))); // Темно-серый фон

    m_view = new QGraphicsView(m_scene);
    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    m_view->setDragMode(QGraphicsView::ScrollHandDrag); // Позволяет перемещать камеру

    setCentralWidget(m_view);
}

void MainWindow::addSampleNodes() {
    // Демонстрация полиморфизма
    Router* router = new Router("192.168.1.1");
    Workstation* ws1 = new Workstation("192.168.1.10");
    Server* server = new Server("192.168.1.50");

    m_scene->addItem(router);
    m_scene->addItem(ws1);
    m_scene->addItem(server);

    // Расставим их
    router->setPos(0, 0);
    ws1->setPos(-100, 100);
    server->setPos(100, 100);

    // Добавим связи и зарегистрируем их в узлах
    NetworkEdge* edge1 = new NetworkEdge(router, ws1);
    NetworkEdge* edge2 = new NetworkEdge(router, server);

    m_scene->addItem(edge1);
    m_scene->addItem(edge2);

    router->addEdge(edge1);
    ws1->addEdge(edge1);
    
    router->addEdge(edge2);
    server->addEdge(edge2);
}

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "TopologyView.h"
#include <QGraphicsScene>
#include <QVector>

class NetworkNode;
class NetworkEdge;
class LayoutEngine;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() = default;

private:
    void setupUI();
    void addSampleNodes();

    TopologyView* m_view;
    QGraphicsScene* m_scene;
    
    QVector<NetworkNode*> m_nodes;
    QVector<NetworkEdge*> m_edges;
    LayoutEngine* m_layoutEngine;
};

#endif // MAINWINDOW_H

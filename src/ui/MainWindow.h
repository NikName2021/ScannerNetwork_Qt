#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "TopologyView.h"
#include <QGraphicsScene>
#include <QDebug>
#include <QCoreApplication>
#include <QRegularExpression>
#include <QVector>
#include <QThread>
#include <QPushButton>
#include <QProgressBar>
#include <QLineEdit>
#include <QTextEdit>
#include <QCheckBox>

class NetworkNode;
class NetworkEdge;
class LayoutEngine;
class NetworkScanner;
struct NodeData;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() = default;

private slots:
    void onStartScan();
    void onDetectNetwork();
    void onNodeDiscovered(const NodeData& data);
    void onScanFinished();
    void onStopScan();
    void onSaveTopology();

private:
    void setupUI();
    void addSampleNodes();
    void addNewNode(const NodeData& data);

    TopologyView* m_view;
    QGraphicsScene* m_scene;
    
    QVector<NetworkNode*> m_nodes;
    QVector<NetworkEdge*> m_edges;
    LayoutEngine* m_layoutEngine;

    // Сетевые компоненты
    NetworkScanner* m_scanner;
    QThread* m_scannerThread;

    // UI элементы
    QPushButton* m_scanButton;
    QPushButton* m_stopButton;
    QPushButton* m_saveButton;
    QProgressBar* m_progressBar;
    QLineEdit* m_ipInput;
    QTextEdit* m_logArea;
    QCheckBox* m_nmapCheck;
};

#endif // MAINWINDOW_H

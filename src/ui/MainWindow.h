#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>
#include <QThread>
#include <QPushButton>
#include <QProgressBar>
#include <QLineEdit>
#include <QTextEdit>
#include <QCheckBox>
#include <QComboBox>
#include <QSpinBox>
#include <QTimer>
#include <QLabel>
#include <QGroupBox>
#include "TopologyView.h"
#include <QGraphicsScene>

class NetworkNode;
class NetworkEdge;
class LayoutEngine;
class NetworkScanner;
struct NodeData;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onStartScan();
    void onDetectNetwork();
    void onNodeDiscovered(const NodeData &data);
    void onScanFinished();
    void onStopScan();
    void onSaveTopology();
    void onLoadTopology();
    void onExportPng();
    void onExportSvg();
    void onAutoScanToggled(bool on);
    void onFilterChanged();
    void onNodeSelected();
    void onPingSelectedNode();
    void onCopySelectedIp();

private:
    void setupUI();
    void addNewNode(const NodeData &data);
    void clearTopology();
    void applyFilter();
    void connectEdge(NetworkNode *src, NetworkNode *dst);
    void updateStatusBar();

    TopologyView     *m_view;
    QGraphicsScene   *m_scene;

    QVector<NetworkNode*> m_nodes;
    QVector<NetworkEdge*> m_edges;
    LayoutEngine     *m_layoutEngine;

    NetworkScanner   *m_scanner;
    QThread          *m_scannerThread;

    QPushButton  *m_scanButton;
    QPushButton  *m_stopButton;
    QLineEdit    *m_ipInput;
    QCheckBox    *m_nmapCheck;
    QProgressBar *m_progressBar;
    QTextEdit    *m_logArea;

    QPushButton *m_saveButton;
    QPushButton *m_loadButton;
    QPushButton *m_exportPngButton;
    QPushButton *m_exportSvgButton;

    QCheckBox  *m_autoScanCheck;
    QSpinBox   *m_scanIntervalSpin;
    QTimer     *m_autoScanTimer;

    QLineEdit  *m_filterInput;
    QComboBox  *m_typeFilter;

    QLabel *m_statusLabel;

    QGroupBox   *m_nodeInfoPanel;
    QLabel      *m_nodeInfoIp;
    QLabel      *m_nodeInfoHostname;
    QLabel      *m_nodeInfoStatus;
    QLabel      *m_nodeInfoType;
    QTextEdit   *m_nodeInfoPorts;
    QPushButton *m_nodePingBtn;
    QPushButton *m_nodeCopyIpBtn;
    NetworkNode *m_selectedNode = nullptr;
};

#endif

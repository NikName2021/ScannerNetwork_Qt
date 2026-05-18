#ifndef NETWORKSCANNER_H
#define NETWORKSCANNER_H

#include <QObject>
#include <QString>
#include <QVector>
#include <atomic>

struct NodeData {
    QString ip;
    QString mac;
    QString hostname;
    QString osInfo;
    QString serviceDetails;
    bool isAlive = false;
    QVector<int> openPorts;
};

class NetworkScanner : public QObject {
    Q_OBJECT

public:
    explicit NetworkScanner(QObject *parent = nullptr);

public slots:
    void startScan(const QString &baseIp);
    void stopScan();
    void pingHost(const QString &ip);
    void setUseNmap(bool use) { m_useNmap = use; }

signals:
    void nodeDiscovered(const NodeData &data);
    void scanProgress(int percent);
    void scanFinished();
    void logMessage(const QString &msg);

private:
    bool ping(const QString &ip);
    QVector<int> scanPorts(const QString &ip);
    NodeData scanWithNmap(const QString &ip);

    std::atomic<bool> m_abort{false};
    bool m_useNmap = false;
};

#endif

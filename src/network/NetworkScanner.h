#ifndef NETWORKSCANNER_H
#define NETWORKSCANNER_H

#include <QObject>
#include <QString>
#include <QVector>

/**
 * @brief Структура для передачи данных о найденном узле.
 */
struct NodeData {
    QString ip;
    QString mac;
    QString hostname;
    QString osInfo;         // Новое: информация об ОС
    QString serviceDetails; // Новое: подробности о сервисах
    bool isAlive;
    QVector<int> openPorts;
};

/**
 * @brief Класс-воркер для сканирования сети.
 * Предназначен для работы в отдельном потоке.
 */
class NetworkScanner : public QObject {
    Q_OBJECT

public:
    explicit NetworkScanner(QObject *parent = nullptr);

public slots:
    /**
     * @brief Начать сканирование диапазона IP.
     * @param baseIp Базовая часть IP (напр. "192.168.1")
     */
    void startScan(const QString &baseIp);
    void stopScan();
    void setUseNmap(bool use) { m_useNmap = use; }

signals:
    void nodeDiscovered(const NodeData &data);
    void scanProgress(int percent);
    void scanFinished();
    void logMessage(const QString &msg);

private:
    bool ping(const QString &ip);
    QVector<int> scanPorts(const QString &ip);
    NodeData scanWithNmap(const QString &ip); // Новый метод

    bool m_abort;
    bool m_useNmap = false;
};

#endif // NETWORKSCANNER_H

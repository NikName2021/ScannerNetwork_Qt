#ifndef LAYOUTENGINE_H
#define LAYOUTENGINE_H

#include <QObject>
#include <QTimer>
#include <QVector>
#include <QMap>
#include <QPointF>

class NetworkNode;
class NetworkEdge;

/**
 * @brief Движок автоматической расстановки узлов.
 * Использует силовой алгоритм (Force-directed layout).
 */
class LayoutEngine : public QObject {
    Q_OBJECT

public:
    explicit LayoutEngine(QVector<NetworkNode*>* nodes, QVector<NetworkEdge*>* edges, QObject* parent = nullptr);

    void start();
    void stop();

private slots:
    void calculateForces();

private:
    QVector<NetworkNode*>* m_nodesPtr;
    QVector<NetworkEdge*>* m_edgesPtr;
    QTimer* m_timer;
    QMap<NetworkNode*, QPointF> m_velocities;
};

#endif // LAYOUTENGINE_H

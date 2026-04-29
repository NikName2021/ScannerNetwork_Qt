#include "LayoutEngine.h"
#include "NetworkNode.h"
#include "NetworkEdge.h"
#include <QPointF>
#include <QGraphicsScene>
#include <qmath.h>

LayoutEngine::LayoutEngine(QVector<NetworkNode*>* nodes, QVector<NetworkEdge*>* edges, QObject* parent)
    : QObject(parent), m_nodesPtr(nodes), m_edgesPtr(edges) {
    
    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &LayoutEngine::calculateForces);
}

void LayoutEngine::start() {
    m_timer->start(33); // ~30 FPS
}

void LayoutEngine::stop() {
    m_timer->stop();
}

void LayoutEngine::calculateForces() {
    if (!m_nodesPtr || m_nodesPtr->isEmpty()) return;

    // Делаем локальную копию для безопасной итерации
    QVector<NetworkNode*> currentNodes = *m_nodesPtr;
    
    const double repulsionK = 10000.0; // Сила отталкивания
    const double attractionK = 0.05;   // Жесткость пружин
    const double damping = 0.85;       // Коэффициент затухания
    const double threshold = 0.05;     // Порог остановки

    for (NetworkNode* nodeA : currentNodes) {
        if (!nodeA || !nodeA->scene()) continue;

        // Если узел захвачен мышкой - не применяем к нему физику
        if (nodeA->scene()->mouseGrabberItem() == nodeA) {
            m_velocities[nodeA] = QPointF(0, 0);
            continue;
        }

        QPointF totalForce(0, 0);

        // 1. Силы отталкивания (Кулон)
        for (NetworkNode* nodeB : currentNodes) {
            if (nodeA == nodeB) continue;

            QPointF diff = nodeA->pos() - nodeB->pos();
            double distSq = diff.x() * diff.x() + diff.y() * diff.y() + 0.1;
            
            if (distSq < 100000) { // Радиус действия отталкивания
                totalForce += (diff / std::sqrt(distSq)) * (repulsionK / distSq);
            }
        }

        // 2. Силы притяжения (Гук) по ребрам
        for (NetworkEdge* edge : nodeA->edges()) {
            if (!edge) continue;
            NetworkNode* other = (edge->sourceNode() == nodeA) ? edge->destNode() : edge->sourceNode();
            if (!other) continue;

            QPointF diff = other->pos() - nodeA->pos();
            double dist = std::sqrt(diff.x() * diff.x() + diff.y() * diff.y() + 0.1);
            
            // Идеальное расстояние между узлами — 120px
            double stretch = dist - 120.0;
            totalForce += (diff / dist) * stretch * attractionK;
        }

        // 3. Сила к центру
        totalForce -= nodeA->pos() * 0.005;

        // Применяем скорость с затуханием
        QPointF velocity = (m_velocities[nodeA] + totalForce) * damping;

        // Ограничение максимальной скорости (защита от разлета и NaN)
        double speed = std::sqrt(velocity.x() * velocity.x() + velocity.y() * velocity.y());
        if (speed > 50.0) velocity *= (50.0 / speed);

        // Если движение слишком слабое - останавливаемся
        if (speed < threshold) {
            velocity = QPointF(0, 0);
        }

        m_velocities[nodeA] = velocity;
        nodeA->setPos(nodeA->pos() + velocity);
    }
}

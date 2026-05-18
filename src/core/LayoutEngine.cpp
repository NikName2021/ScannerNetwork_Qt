#include "LayoutEngine.h"
#include "NetworkNode.h"
#include "NetworkEdge.h"
#include <QPointF>
#include <QGraphicsScene>
#include <qmath.h>
#include <QHash>

LayoutEngine::LayoutEngine(QVector<NetworkNode*>* nodes, QVector<NetworkEdge*>* edges, QObject* parent)
    : QObject(parent), m_nodesPtr(nodes), m_edgesPtr(edges) {

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &LayoutEngine::calculateForces);
}

void LayoutEngine::start() { m_timer->start(33); }
void LayoutEngine::stop()  { m_timer->stop(); }

void LayoutEngine::calculateForces() {
    if (!m_nodesPtr || m_nodesPtr->isEmpty()) return;

    QVector<NetworkNode*> currentNodes = *m_nodesPtr;

    QList<NetworkNode*> staleKeys;
    for (auto it = m_velocities.begin(); it != m_velocities.end(); ++it) {
        if (!currentNodes.contains(it.key())) {
            staleKeys.append(it.key());
        }
    }
    for (NetworkNode* key : staleKeys) {
        m_velocities.remove(key);
    }

    const double repulsionK = 10000.0;
    const double attractionK = 0.05;
    const double damping     = 0.85;
    const double threshold   = 0.05;

    for (NetworkNode* nodeA : currentNodes) {
        if (!nodeA || !nodeA->scene()) continue;

        if (nodeA->scene()->mouseGrabberItem() == nodeA) {
            m_velocities[nodeA] = QPointF(0, 0);
            continue;
        }

        QPointF totalForce(0, 0);

        for (NetworkNode* nodeB : currentNodes) {
            if (nodeA == nodeB) continue;
            QPointF diff   = nodeA->pos() - nodeB->pos();
            double  distSq = diff.x() * diff.x() + diff.y() * diff.y() + 0.1;
            if (distSq < 100000) {
                totalForce += (diff / std::sqrt(distSq)) * (repulsionK / distSq);
            }
        }

        for (NetworkEdge* edge : nodeA->edges()) {
            if (!edge) continue;
            NetworkNode* other = (edge->sourceNode() == nodeA) ? edge->destNode() : edge->sourceNode();
            if (!other) continue;
            QPointF diff  = other->pos() - nodeA->pos();
            double  dist  = std::sqrt(diff.x() * diff.x() + diff.y() * diff.y() + 0.1);
            double  stretch = dist - 120.0;
            totalForce += (diff / dist) * stretch * attractionK;
        }

        // Центр гравитации зависит от подсети для физической кластеризации разных сетей
        QPointF center(0, 0);
        QString ip = nodeA->ip();
        int lastDot = ip.lastIndexOf('.');
        if (lastDot > 0) {
            QString subnet = ip.left(lastDot);
            uint hash = qHash(subnet);
            // Если подсеть одна — притягиваем к (0,0), если несколько — разносим центры по окружности
            double angle = (hash % 8) * (2.0 * M_PI / 8.0);
            double radius = 350.0;
            
            // Динамически проверяем наличие других подсетей в текущем графе
            bool multipleSubnets = false;
            for (NetworkNode* otherNode : currentNodes) {
                if (otherNode) {
                    QString otherIp = otherNode->ip();
                    int otherLastDot = otherIp.lastIndexOf('.');
                    if (otherLastDot > 0 && otherIp.left(otherLastDot) != subnet) {
                        multipleSubnets = true;
                        break;
                    }
                }
            }
            if (multipleSubnets) {
                center = QPointF(std::cos(angle) * radius, std::sin(angle) * radius);
            }
        }
        totalForce -= (nodeA->pos() - center) * 0.005;

        QPointF velocity = (m_velocities[nodeA] + totalForce) * damping;

        double speed = std::sqrt(velocity.x() * velocity.x() + velocity.y() * velocity.y());
        if (speed > 50.0)    velocity *= (50.0 / speed);
        if (speed < threshold) velocity = QPointF(0, 0);

        m_velocities[nodeA] = velocity;
        nodeA->setPos(nodeA->pos() + velocity);
    }
}

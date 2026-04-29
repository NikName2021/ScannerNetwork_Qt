#include "LayoutEngine.h"
#include "NetworkNode.h"
#include "NetworkEdge.h"
#include <QPointF>
#include <QGraphicsScene>
#include <qmath.h>

LayoutEngine::LayoutEngine(QVector<NetworkNode*>& nodes, QVector<NetworkEdge*>& edges, QObject* parent)
    : QObject(parent), m_nodes(nodes), m_edges(edges) {
    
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
    if (m_nodes.isEmpty()) return;

    // 1. Силы отталкивания между всеми узлами (Закон Кулона)
    for (NetworkNode* nodeA : m_nodes) {
        QPointF vel(0, 0);
        for (NetworkNode* nodeB : m_nodes) {
            if (nodeA == nodeB) continue;

            QLineF line(nodeB->pos(), nodeA->pos());
            qreal dx = line.dx();
            qreal dy = line.dy();
            double distance = qMax(1.0, dx * dx + dy * dy);
            
            // Чем ближе, тем сильнее отталкиваются
            if (distance < 50000) {
                vel += QPointF((dx * 500.0) / distance, (dy * 500.0) / distance);
            }
        }

        // 2. Силы притяжения (Закон Гука)
        for (NetworkEdge* edge : m_edges) {
            NetworkNode* other = nullptr;
            if (edge->sourceNode() == nodeA) other = edge->destNode();
            else if (edge->destNode() == nodeA) other = edge->sourceNode();

            if (other) {
                QLineF line(nodeA->pos(), other->pos());
                vel += QPointF(line.dx() * 0.05, line.dy() * 0.05);
            }
        }

        // 3. Сила к центру, чтобы граф не улетал
        QLineF centerLine(nodeA->pos(), QPointF(0, 0));
        vel += QPointF(centerLine.dx() * 0.01, centerLine.dy() * 0.01);

        // Применяем новую позицию, если узел не захвачен мышкой
        if (!nodeA->scene()->mouseGrabberItem() || nodeA->scene()->mouseGrabberItem() != nodeA) {
            nodeA->setPos(nodeA->pos() + vel);
        }
    }
}

#ifndef NETWORKEDGE_H
#define NETWORKEDGE_H

#include <QGraphicsItem>
#include <QPointer>

class NetworkNode;

class NetworkEdge : public QGraphicsItem {
public:
    NetworkEdge(NetworkNode* source, NetworkNode* dest);

    NetworkNode* sourceNode() const { return m_source.data(); }
    NetworkNode* destNode()   const { return m_dest.data(); }

    void adjust();

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    QPointer<NetworkNode> m_source;
    QPointer<NetworkNode> m_dest;

    QPointF m_sourcePoint;
    QPointF m_destPoint;
};

#endif

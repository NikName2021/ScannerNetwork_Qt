#ifndef NETWORKEDGE_H
#define NETWORKEDGE_H

#include <QGraphicsItem>

class NetworkNode;

/**
 * @brief Класс для отрисовки связи между двумя узлами.
 */
class NetworkEdge : public QGraphicsItem {
public:
    NetworkEdge(NetworkNode* source, NetworkNode* dest);

    NetworkNode* sourceNode() const { return m_source; }
    NetworkNode* destNode() const { return m_dest; }

    void adjust(); // Метод для обновления позиции линии при движении узлов

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    NetworkNode *m_source, *m_dest;
    QPointF m_sourcePoint;
    QPointF m_destPoint;
};

#endif // NETWORKEDGE_H

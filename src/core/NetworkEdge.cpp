#include "NetworkEdge.h"
#include "NetworkNode.h"
#include <QPainter>
#include <qmath.h>

NetworkEdge::NetworkEdge(NetworkNode* source, NetworkNode* dest)
    : m_source(source), m_dest(dest) {
    setAcceptedMouseButtons(Qt::NoButton);
    setZValue(-1); // Линии всегда под узлами
    adjust();
}

void NetworkEdge::adjust() {
    if (!m_source || !m_dest) return;

    prepareGeometryChange();
    m_sourcePoint = m_source->pos();
    m_destPoint = m_dest->pos();
}

QRectF NetworkEdge::boundingRect() const {
    if (!m_source || !m_dest) return QRectF();

    return QRectF(m_sourcePoint, m_destPoint).normalized();
}

void NetworkEdge::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) {
    if (!m_source || !m_dest) return;

    QLineF line(m_sourcePoint, m_destPoint);
    if (qFuzzyCompare(line.length(), qreal(0.0))) return;

    // Рисуем линию - Светлая для темной темы
    painter->setPen(QPen(QColor(200, 200, 200, 150), 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->drawLine(line);
}

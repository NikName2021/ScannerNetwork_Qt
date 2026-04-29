#include "NetworkNode.h"
#include "NetworkEdge.h"
#include <QPainter>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>

NetworkNode::NetworkNode(QString ip, QString mac, QObject* parent)
    : QObject(parent), m_ip(ip), m_mac(mac), m_status(Status::Online) {
    
    setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
    m_baseColor = Qt::blue;
    m_hostname = "Unknown Host";
}

void NetworkNode::setStatus(Status status) {
    if (m_status != status) {
        m_status = status;
        update(); // Перерисовать элемент
        emit statusChanged(m_status);
    }
}

void NetworkNode::setHostname(const QString& hostname) {
    m_hostname = hostname;
    update();
}

void NetworkNode::addEdge(NetworkEdge* edge) {
    m_edges.append(edge);
    edge->adjust();
}

QRectF NetworkNode::boundingRect() const {
    return QRectF(-50, -25, 100, 75); // Расширили до 100 в ширину
}

void NetworkNode::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) {
    Q_UNUSED(option);
    Q_UNUSED(widget);

    // Цвет в зависимости от статуса
    QColor color = m_baseColor;
    switch (m_status) {
        case Status::Online:   color = Qt::green; break;
        case Status::Offline:  color = Qt::gray; break;
        case Status::Warning:  color = Qt::red; break;
        case Status::Scanning: color = Qt::yellow; break;
    }

    // Рисуем тело узла (круг/компьютер)
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setBrush(color);
    painter->setPen(QPen(Qt::black, 2));
    painter->drawEllipse(-20, -20, 40, 40);

    // Рисуем подпись (IP) - Белый текст для темной темы
    painter->setPen(Qt::white);
    QFont font = painter->font();
    font.setBold(true);
    font.setPointSize(9);
    painter->setFont(font);
    painter->drawText(QRectF(-50, 25, 100, 20), Qt::AlignCenter, m_ip);
}

QVariant NetworkNode::itemChange(GraphicsItemChange change, const QVariant& value) {
    if (change == ItemPositionHasChanged) {
        for (NetworkEdge* edge : std::as_const(m_edges)) {
            edge->adjust();
        }
    }
    return QGraphicsItem::itemChange(change, value);
}

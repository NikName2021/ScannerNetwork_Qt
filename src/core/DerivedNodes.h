#ifndef DERIVEDNODES_H
#define DERIVEDNODES_H

#include "NetworkNode.h"
#include <QPainter>

/**
 * @brief Класс для рабочей станции.
 */
class Workstation : public NetworkNode {
public:
    using NetworkNode::NetworkNode; // Наследуем конструкторы

    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override {
        // Можно переопределить отрисовку, чтобы нарисовать монитор
        NetworkNode::paint(painter, option, widget);
        painter->setPen(Qt::white);
        painter->drawText(QRectF(-15, -10, 30, 20), Qt::AlignCenter, "WS");
    }
};

/**
 * @brief Класс для роутера.
 */
class Router : public NetworkNode {
public:
    using NetworkNode::NetworkNode;

    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override {
        // Отрисовка роутера (например, прямоугольник)
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setBrush(m_status == Status::Online ? Qt::cyan : Qt::gray);
        painter->setPen(QPen(Qt::black, 2));
        painter->drawRect(-20, -15, 40, 30);
        
        painter->setPen(Qt::white);
        painter->drawText(QRectF(-50, 25, 100, 20), Qt::AlignCenter, m_ip);
    }
};

/**
 * @brief Класс для сервера.
 */
class Server : public NetworkNode {
public:
    using NetworkNode::NetworkNode;

    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override {
        // Высокий прямоугольник для сервера
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setBrush(m_status == Status::Online ? QColor(100, 100, 255) : Qt::gray);
        painter->drawRect(-15, -25, 30, 50);
        
        painter->setPen(Qt::white);
        painter->drawText(QRectF(-50, 30, 100, 20), Qt::AlignCenter, m_ip);
    }
};

/**
 * @brief Класс для конкретного сервиса (порта) на узле.
 */
class ServiceNode : public NetworkNode {
public:
    ServiceNode(QString ip, int port) : NetworkNode(ip), m_port(port) {
        m_baseColor = Qt::yellow;
    }

    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override {
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setBrush(QColor(255, 165, 0)); // Оранжевый для сервисов
        painter->drawEllipse(-8, -8, 16, 16); // Маленький кружок
        
        painter->setPen(Qt::white);
        painter->setFont(QFont("Arial", 7));
        painter->drawText(QRectF(-30, 10, 60, 15), Qt::AlignCenter, QString(":%1").arg(m_port));
    }

    QRectF boundingRect() const override {
        return QRectF(-30, -10, 60, 40);
    }

private:
    int m_port;
};

#endif // DERIVEDNODES_H

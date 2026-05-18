#ifndef DERIVEDNODES_H
#define DERIVEDNODES_H

#include "NetworkNode.h"
#include <QPainter>

class Workstation : public NetworkNode {
public:
    using NetworkNode::NetworkNode;

    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override {
        NetworkNode::paint(painter, option, widget);
        painter->setPen(Qt::white);
        painter->drawText(QRectF(-15, -10, 30, 20), Qt::AlignCenter, "WS");
    }
};

class Router : public NetworkNode {
public:
    using NetworkNode::NetworkNode;

    QRectF boundingRect() const override {
        return QRectF(-52, -18, 104, 66);
    }

    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override {
        Q_UNUSED(option); Q_UNUSED(widget);
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setBrush(m_status == Status::Online ? Qt::cyan : Qt::gray);
        painter->setPen(QPen(Qt::black, 2));
        painter->drawRect(-20, -15, 40, 30);

        painter->setPen(Qt::white);
        QFont font = painter->font();
        font.setBold(true);
        font.setPointSize(9);
        painter->setFont(font);
        painter->drawText(QRectF(-50, 25, 100, 20), Qt::AlignCenter, m_ip);
    }
};

class Server : public NetworkNode {
public:
    using NetworkNode::NetworkNode;

    QRectF boundingRect() const override {
        return QRectF(-52, -28, 104, 82);
    }

    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override {
        Q_UNUSED(option); Q_UNUSED(widget);
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setBrush(m_status == Status::Online ? QColor(100, 100, 255) : Qt::gray);
        painter->setPen(QPen(Qt::black, 2));
        painter->drawRect(-15, -25, 30, 50);

        painter->setPen(Qt::white);
        QFont font = painter->font();
        font.setBold(true);
        font.setPointSize(9);
        painter->setFont(font);
        painter->drawText(QRectF(-50, 30, 100, 20), Qt::AlignCenter, m_ip);
    }
};

class ServiceNode : public NetworkNode {
public:
    ServiceNode(QString ip, int port) : NetworkNode(ip), m_port(port) {
        m_baseColor = Qt::yellow;
    }

    int port() const { return m_port; }

    QRectF boundingRect() const override {
        return QRectF(-30, -10, 60, 40);
    }

    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override {
        Q_UNUSED(option); Q_UNUSED(widget);
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(Qt::black, 1));
        painter->setBrush(QColor(255, 165, 0));
        painter->drawEllipse(-8, -8, 16, 16);

        painter->setPen(Qt::white);
        painter->setFont(QFont("Arial", 7));
        painter->drawText(QRectF(-30, 10, 60, 15), Qt::AlignCenter, QString(":%1").arg(m_port));
    }

private:
    int m_port;
};

#endif

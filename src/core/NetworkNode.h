#ifndef NETWORKNODE_H
#define NETWORKNODE_H

#include <QObject>
#include <QGraphicsItem>
#include <QString>
#include <QColor>

class NetworkEdge;

class NetworkNode : public QObject, public QGraphicsItem {
    Q_OBJECT
    Q_INTERFACES(QGraphicsItem)

public:
    enum class Status {
        Online,
        Offline,
        Warning,
        Scanning
    };

    explicit NetworkNode(QString ip, QString mac = "", QObject* parent = nullptr);
    virtual ~NetworkNode() = default;

    QString ip() const { return m_ip; }
    QString mac() const { return m_mac; }
    QString hostname() const { return m_hostname; }
    Status status() const { return m_status; }

    void setStatus(Status status);
    void setHostname(const QString& hostname);
    void setOpenPorts(const QVector<int>& ports) { m_openPorts = ports; }
    void setServiceDetails(const QString& details) { m_serviceDetails = details; }
    void addEdge(NetworkEdge* edge);

    QVector<NetworkEdge*> edges() const { return m_edges; }
    QVector<int> openPorts() const { return m_openPorts; }
    QString serviceDetails() const { return m_serviceDetails; }

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

signals:
    void statusChanged(Status newStatus);

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;

    QString m_ip;
    QString m_mac;
    QString m_hostname;
    Status m_status;
    QColor m_baseColor;
    QVector<NetworkEdge*> m_edges;
    QVector<int> m_openPorts;
    QString m_serviceDetails;
};

#endif

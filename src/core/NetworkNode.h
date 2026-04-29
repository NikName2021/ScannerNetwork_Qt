#ifndef NETWORKNODE_H
#define NETWORKNODE_H

#include <QObject>
#include <QGraphicsItem>
#include <QString>
#include <QColor>

class NetworkEdge;

/**
 * @brief Базовый абстрактный класс для узла сети.
 */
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

    // Геттеры
    QString ip() const { return m_ip; }
    QString mac() const { return m_mac; }
    QString hostname() const { return m_hostname; }
    Status status() const { return m_status; }

    // Сеттеры
    void setStatus(Status status);
    void setHostname(const QString& hostname);
    void addEdge(NetworkEdge* edge);
    QVector<NetworkEdge*> edges() const { return m_edges; }

    // Методы QGraphicsItem (обязательны для реализации в производных классах или здесь)
    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

signals:
    void statusChanged(Status newStatus);

protected:
    // Перехват событий мыши для перетаскивания
    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;

    QString m_ip;
    QString m_mac;
    QString m_hostname;
    Status m_status;
    QColor m_baseColor;
    QVector<NetworkEdge*> m_edges;
};

#endif // NETWORKNODE_H

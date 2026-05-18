#ifndef TOPOLOGYVIEW_H
#define TOPOLOGYVIEW_H

#include <QGraphicsView>
#include <QWheelEvent>

class TopologyView : public QGraphicsView {
    Q_OBJECT

public:
    explicit TopologyView(QGraphicsScene *scene, QWidget *parent = nullptr);

protected:
    void wheelEvent(QWheelEvent *event) override;

    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    void zoom(double factor);
};

#endif

#include "TopologyView.h"
#include <QTimeLine>

TopologyView::TopologyView(QGraphicsScene *scene, QWidget *parent)
    : QGraphicsView(scene, parent) {
    
    setRenderHint(QPainter::Antialiasing);
    setRenderHint(QPainter::SmoothPixmapTransform);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setDragMode(QGraphicsView::ScrollHandDrag); // Включает "руку" для перемещения
    
    // Плавная прокрутка
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
}

void TopologyView::wheelEvent(QWheelEvent *event) {
    // Коэффициент зума
    double angle = event->angleDelta().y();
    double factor = qPow(1.0015, angle);
    
    zoom(factor);
}

void TopologyView::zoom(double factor) {
    // Ограничение зума
    qreal currentScale = transform().m11();
    if ((factor > 1 && currentScale < 5.0) || (factor < 1 && currentScale > 0.1)) {
        scale(factor, factor);
    }
}

void TopologyView::mouseDoubleClickEvent(QMouseEvent *event) {
    // Сброс масштаба к 100%
    resetTransform();
    QGraphicsView::mouseDoubleClickEvent(event);
}

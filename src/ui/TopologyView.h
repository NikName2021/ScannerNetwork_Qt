#ifndef TOPOLOGYVIEW_H
#define TOPOLOGYVIEW_H

#include <QGraphicsView>
#include <QWheelEvent>

/**
 * @brief Кастомный виджет для отображения топологии.
 * Поддерживает зум колесиком мыши и панорамирование.
 */
class TopologyView : public QGraphicsView {
    Q_OBJECT

public:
    explicit TopologyView(QGraphicsScene *scene, QWidget *parent = nullptr);

protected:
    // Обработка колесика мыши для зума
    void wheelEvent(QWheelEvent *event) override;
    
    // Сброс зума по двойному клику
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    void zoom(double factor);
};

#endif // TOPOLOGYVIEW_H

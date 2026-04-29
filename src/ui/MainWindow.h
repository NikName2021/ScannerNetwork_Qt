#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsView>
#include <QGraphicsScene>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() = default;

private:
    void setupUI();
    void addSampleNodes();

    QGraphicsView* m_view;
    QGraphicsScene* m_scene;
};

#endif // MAINWINDOW_H

#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QMainWindow>
#include <QMap>
#include <QList>
#include <QPointF>

class Database;
class ShapeItem;
class QGraphicsScene;
class QGraphicsLineItem;
class QTableView;
class QSqlTableModel;
class QComboBox;
class QSpinBox;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(Database *database, QWidget *parent = nullptr);
private slots:
    void addShape();
    void connectShapes();
    void deleteLink();
    void deleteShape();
    void applyFilter();
    void resetFilter();
    void sceneSelectionChanged();
    void tableSelectionChanged();
    void shapeMoved(int id, const QPointF &position);
private:
    struct Link { int first; int second; QGraphicsLineItem *line; };
    Database *database;
    QGraphicsScene *scene;
    QSqlTableModel *model;
    QTableView *table;
    QComboBox *shapeType;
    QSpinBox *shapeWidth;
    QSpinBox *shapeHeight;
    QSpinBox *idFilter;
    QComboBox *typeFilter;
    QSpinBox *countFilter;
    QMap<int, ShapeItem *> figures;
    QList<Link> links;
    bool syncing = false;
    void loadScene();
    void addSceneLink(int first, int second);
    QList<ShapeItem *> selectedShapes() const;
    void updateLines();
    void refreshTable();
    void showDatabaseError();
};
#endif

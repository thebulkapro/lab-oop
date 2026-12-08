#include <QtTest>
#include <QSqlQuery>
#include <QSqlTableModel>
#include <QTemporaryDir>
#include <QTableView>
#include <QSpinBox>
#include <QComboBox>
#include <QGraphicsView>
#include <QPushButton>
#include "database.h"
#include "mainwindow.h"
#include "shapeitem.h"
#include "countdelegate.h"

class LabTest : public QObject {
    Q_OBJECT
private slots:
    void databaseOperations();
    void persistence();
    void delegateBoundaries();
    void shapeDimensions();
    void restoredScene();
    void interfaceWorkflow();
    void removeSelectedLink();
};

static int scalar(QSqlDatabase db, const QString &sql)
{
    QSqlQuery q(db);
    if (!q.exec(sql) || !q.next()) return -1;
    return q.value(0).toInt();
}

void LabTest::databaseOperations()
{
    Database db;
    QVERIFY2(db.open(":memory:"), qPrintable(db.error()));
    int a = db.addShape(0, 80, 60, QPointF(20, 30));
    int b = db.addShape(0, 90, 70, QPointF(100, 30));
    int c = db.addShape(1, 100, 80, QPointF(200, 30));
    QVERIFY(a > 0 && b > a && c > b);
    QCOMPARE(scalar(db.connection(), "SELECT type_count FROM shape_view WHERE id=1"), 2);
    QVERIFY(db.addLink(a, b));
    QVERIFY(db.addLink(b, c));
    QVERIFY(!db.addLink(b, a));
    QVERIFY(!db.addLink(a, a));
    QVERIFY(!db.addLink(a, 999));
    QCOMPARE(scalar(db.connection(), "SELECT COUNT(*) FROM links"), 2);
    QSqlTableModel model(nullptr, db.connection());
    model.setTable("shape_view");
    model.setFilter("type=0 AND type_count=2 AND id=1");
    QVERIFY(model.select());
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.index(0, 2).data().toString(), QString::number(b));
    model.setFilter("type_count=99");
    QVERIFY(model.select());
    QCOMPARE(model.rowCount(), 0);
    QCOMPARE(scalar(db.connection(), "SELECT COUNT(*) FROM shapes"), 3);
    QVERIFY(db.removeShape(b));
    QCOMPARE(scalar(db.connection(), "SELECT COUNT(*) FROM links"), 0);
    QCOMPARE(scalar(db.connection(), "SELECT type_count FROM shape_view WHERE id=1"), 1);
    QVERIFY(!db.removeShape(999));
    QVERIFY(db.addShape(9, 80, 60, QPointF()) < 0);
    QVERIFY(db.addShape(0, -1, 60, QPointF()) < 0);
}

void LabTest::persistence()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QString file = dir.filePath("test.sqlite");
    {
        Database db;
        QVERIFY(db.open(file));
        QVERIFY(db.addShape(2, 120, 70, QPointF(1, 2)) > 0);
        QVERIFY(db.addShape(1, 90, 90, QPointF(5, 6)) > 0);
        QVERIFY(db.addLink(1, 2));
        QVERIFY(db.moveShape(1, QPointF(150, 200)));
    }
    Database db;
    QVERIFY(db.open(file));
    QCOMPARE(scalar(db.connection(), "SELECT x FROM shapes WHERE id=1"), 150);
    QCOMPARE(scalar(db.connection(), "SELECT y FROM shapes WHERE id=1"), 200);
    QCOMPARE(scalar(db.connection(), "SELECT COUNT(*) FROM links"), 1);
    QCOMPARE(scalar(db.connection(), "SELECT type_count FROM shape_view WHERE id=1"), 1);
}

void LabTest::shapeDimensions()
{
    for (int type = 0; type < 3; ++type) {
        QRectF bounds = shapePath(type, QRectF(0,0,100,70)).boundingRect();
        QVERIFY(qAbs(bounds.width()-100) < 0.001);
        QVERIFY(qAbs(bounds.height()-70) < 0.001);
    }
}

void LabTest::restoredScene()
{
    Database db;
    QVERIFY(db.open(":memory:"));
    for (int i = 0; i < 6; ++i)
        QVERIFY(db.addShape(i%3, 110, 75, QPointF(60+(i%3)*260, 40+(i/3)*150)) > 0);
    QVERIFY(db.addLink(1,2));
    QVERIFY(db.addLink(2,3));
    QVERIFY(db.addLink(3,6));
    QVERIFY(db.addLink(4,5));
    MainWindow window(&db);
    window.show();
    QTest::qWait(100);
    auto table = window.findChild<QTableView *>("table");
    auto view = window.findChild<QGraphicsView *>("view");
    auto type = window.findChild<QComboBox *>("typeFilter");
    auto count = window.findChild<QSpinBox *>("countFilter");
    QCOMPARE(table->model()->rowCount(), 6);
    QCOMPARE(view->scene()->items().size(), 10); // 6 фигур + 4 линии
    type->setCurrentIndex(2); // Эллипсы
    count->setValue(2);
    QVERIFY(QMetaObject::invokeMethod(&window, "applyFilter"));
    QCOMPARE(table->model()->rowCount(), 2);
    QCOMPARE(table->model()->index(0,0).data().toInt(), 2);
    QCOMPARE(table->model()->index(1,0).data().toInt(), 5);
    QVERIFY(QMetaObject::invokeMethod(&window, "resetFilter"));
    table->scrollToTop();
    window.grab().save("preview.png");
    table->selectRow(1); // удаление через таблицу: ID 2
    QVERIFY(QMetaObject::invokeMethod(&window, "deleteShape"));
    QCOMPARE(table->model()->rowCount(), 5);
    QCOMPARE(scalar(db.connection(), "SELECT COUNT(*) FROM links"), 2);
    QCOMPARE(view->scene()->items().size(), 7);
    QVERIFY(scalar(db.connection(), "SELECT COUNT(*) FROM links WHERE first_id=4 AND second_id=5") == 1);
}

void LabTest::removeSelectedLink()
{
    Database db;
    QVERIFY(db.open(":memory:"));
    for (int i = 0; i < 3; ++i)
        QVERIFY(db.addShape(0, 100, 70, QPointF(60 + i * 230, 40)) > 0);
    QVERIFY(db.addLink(1, 2));
    QVERIFY(db.addLink(2, 3));
    MainWindow window(&db);
    window.show();
    QCoreApplication::processEvents();
    auto view = window.findChild<QGraphicsView *>("view");
    auto table = window.findChild<QTableView *>("table");
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(225, 75)));
    QCOMPARE(view->scene()->selectedItems().size(), 1);
    auto button = window.findChild<QPushButton *>("deleteLink");
    QVERIFY(button);
    QTest::mouseClick(button, Qt::LeftButton);
    QCOMPARE(view->scene()->items().size(), 4);
    QCOMPARE(table->model()->rowCount(), 3);
    QCOMPARE(table->model()->index(0, 2).data().toString(), QString());
    QCOMPARE(table->model()->index(1, 2).data().toString(), QString("3"));
    QCOMPARE(scalar(db.connection(), "SELECT COUNT(*) FROM links"), 1);
    QCOMPARE(scalar(db.connection(), "SELECT COUNT(*) FROM links WHERE first_id=2 AND second_id=3"), 1);
}

void LabTest::delegateBoundaries()
{
    QCOMPARE(CountDelegate::iconCount(0), 0);
    QCOMPARE(CountDelegate::iconCount(1), 1);
    QCOMPARE(CountDelegate::iconCount(3), 1);
    QCOMPARE(CountDelegate::iconCount(4), 2);
    QCOMPARE(CountDelegate::iconCount(10), 2);
    QCOMPARE(CountDelegate::iconCount(11), 3);
}

void LabTest::interfaceWorkflow()
{
    Database db;
    QVERIFY(db.open(":memory:"));
    MainWindow window(&db);
    window.show();
    auto table = window.findChild<QTableView *>("table");
    auto view = window.findChild<QGraphicsView *>("view");
    auto type = window.findChild<QComboBox *>("shapeType");
    auto idFilter = window.findChild<QSpinBox *>("idFilter");
    QVERIFY(table && view && type && idFilter);
    for (int i = 0; i < 12; ++i) {
        type->setCurrentIndex(i == 11 ? 2 : 0);
        QVERIFY(QMetaObject::invokeMethod(&window, "addShape"));
    }
    QCOMPARE(table->model()->rowCount(), 12);
    QList<ShapeItem *> shapes;
    for (auto item : view->scene()->items())
        if (auto shape = dynamic_cast<ShapeItem *>(item)) shapes << shape;
    QCOMPARE(shapes.size(), 12);
    shapes[0]->setSelected(true);
    shapes[1]->setSelected(true);
    QVERIFY(QMetaObject::invokeMethod(&window, "connectShapes"));
    QCOMPARE(scalar(db.connection(), "SELECT COUNT(*) FROM links"), 1);
    shapes[0]->setPos(400, 200);
    QCOMPARE(scalar(db.connection(), QString("SELECT x FROM shapes WHERE id=%1").arg(shapes[0]->id())), 400);
    idFilter->setValue(999);
    QVERIFY(QMetaObject::invokeMethod(&window, "applyFilter"));
    QCOMPARE(table->model()->rowCount(), 0);
    QCOMPARE(scalar(db.connection(), "SELECT COUNT(*) FROM shapes"), 12);
    QVERIFY(QMetaObject::invokeMethod(&window, "resetFilter"));
    QCOMPARE(table->model()->rowCount(), 12);
    // Удаляем один конец связи и проверяем одновременно сцену и БД.
    view->scene()->clearSelection();
    shapes[0]->setSelected(true);
    QVERIFY(QMetaObject::invokeMethod(&window, "deleteShape"));
    QCOMPARE(scalar(db.connection(), "SELECT COUNT(*) FROM links"), 0);
    QCOMPARE(table->model()->rowCount(), 11);
    int lines = 0;
    for (auto item : view->scene()->items())
        if (dynamic_cast<QGraphicsLineItem *>(item)) ++lines;
    QCOMPARE(lines, 0);
    window.resize(1150, 760);
    QTest::qWait(100);
    window.grab().save("test-window.png");
}
int main(int argc, char **argv)
{
#ifdef Q_OS_MAC
    qputenv("QT_MAC_WANTS_LAYER", "1");
#endif
    QApplication app(argc, argv);
    LabTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "test_lab.moc"

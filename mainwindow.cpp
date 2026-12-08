#include "mainwindow.h"
#include "database.h"
#include "shapeitem.h"
#include "countdelegate.h"
#include <QtWidgets>
#include <QSqlTableModel>
#include <QSqlQuery>
#include <QSqlError>
#include <limits>

MainWindow::MainWindow(Database *database, QWidget *parent)
    : QMainWindow(parent), database(database)
{
    setWindowTitle("Фигуры и связи — лабораторная работа");
    resize(1150, 800);
    auto central = new QWidget(this);
    auto layout = new QVBoxLayout(central);
    setCentralWidget(central);

    auto controls = new QHBoxLayout;
    shapeType = new QComboBox;
    shapeType->setObjectName("shapeType");
    for (int i = 0; i < 3; ++i) shapeType->addItem(shapeName(i));
    shapeWidth = new QSpinBox;
    shapeHeight = new QSpinBox;
    shapeWidth->setRange(30, 300);
    shapeHeight->setRange(30, 300);
    shapeWidth->setValue(100);
    shapeHeight->setValue(70);
    auto add = new QPushButton("Добавить");
    auto link = new QPushButton("Соединить две фигуры");
    auto removeLink = new QPushButton("Удалить связь");
    removeLink->setObjectName("deleteLink");
    auto remove = new QPushButton("Удалить фигуру");
    controls->addWidget(new QLabel("Фигура:"));
    controls->addWidget(shapeType);
    controls->addWidget(new QLabel("Ширина:"));
    controls->addWidget(shapeWidth);
    controls->addWidget(new QLabel("Высота:"));
    controls->addWidget(shapeHeight);
    controls->addWidget(add);
    controls->addWidget(link);
    controls->addWidget(removeLink);
    controls->addWidget(remove);
    controls->addStretch();
    layout->addLayout(controls);
    auto hint = new QLabel("Перемещение — мышью. Для связи выделите две фигуры с Ctrl (⌘ на Mac) или рамкой. Для удаления связи нажмите на линию.");
    hint->setWordWrap(true);
    layout->addWidget(hint);

    auto splitter = new QSplitter(Qt::Vertical);
    scene = new QGraphicsScene(this);
    scene->setSceneRect(0, 0, 1500, 1000);
    auto view = new QGraphicsView(scene);
    view->setObjectName("view");
    view->setRenderHint(QPainter::Antialiasing);
    view->setDragMode(QGraphicsView::RubberBandDrag);
    view->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    view->setBackgroundBrush(QColor(250,250,250));
    splitter->addWidget(view);

    auto bottom = new QWidget;
    auto bottomLayout = new QVBoxLayout(bottom);
    auto filters = new QHBoxLayout;
    idFilter = new QSpinBox;
    idFilter->setObjectName("idFilter");
    idFilter->setRange(0, std::numeric_limits<int>::max());
    idFilter->setSpecialValueText("Любой");
    typeFilter = new QComboBox;
    typeFilter->setObjectName("typeFilter");
    typeFilter->addItem("Все типы");
    for (int i = 0; i < 3; ++i) typeFilter->addItem(shapeName(i));
    countFilter = new QSpinBox;
    countFilter->setObjectName("countFilter");
    countFilter->setRange(0, std::numeric_limits<int>::max());
    countFilter->setSpecialValueText("Любое");
    auto filter = new QPushButton("Применить");
    auto reset = new QPushButton("Сбросить");
    filters->addWidget(new QLabel("Номер:"));
    filters->addWidget(idFilter);
    filters->addWidget(typeFilter);
    filters->addWidget(new QLabel("Количество этого типа:"));
    filters->addWidget(countFilter);
    filters->addWidget(filter);
    filters->addWidget(reset);
    filters->addStretch();
    bottomLayout->addLayout(filters);
    bottomLayout->addWidget(new QLabel("Фильтры меняют только таблицу. Данные в БД и фигуры на сцене сохраняются."));

    model = new QSqlTableModel(this, database->connection());
    model->setTable("shape_view");
    model->setSort(0, Qt::AscendingOrder);
    const QStringList headers = {"Номер", "Тип фигуры", "Связана с №", "Количество типа", "Ширина", "Высота"};
    for (int i = 0; i < headers.size(); ++i) model->setHeaderData(i, Qt::Horizontal, headers[i]);
    table = new QTableView;
    table->setObjectName("table");
    table->setModel(model);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->setItemDelegateForColumn(1, new TypeDelegate(table));
    table->setItemDelegateForColumn(3, new CountDelegate(table));
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(34);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    bottomLayout->addWidget(table);
    splitter->addWidget(bottom);
    splitter->setSizes({440, 280});
    layout->addWidget(splitter);

    connect(add, &QPushButton::clicked, this, &MainWindow::addShape);
    connect(link, &QPushButton::clicked, this, &MainWindow::connectShapes);
    connect(removeLink, &QPushButton::clicked, this, &MainWindow::deleteLink);
    connect(remove, &QPushButton::clicked, this, &MainWindow::deleteShape);
    connect(filter, &QPushButton::clicked, this, &MainWindow::applyFilter);
    connect(reset, &QPushButton::clicked, this, &MainWindow::resetFilter);
    connect(scene, &QGraphicsScene::selectionChanged, this, &MainWindow::sceneSelectionChanged);
    connect(table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MainWindow::tableSelectionChanged);
    loadScene();
    refreshTable();
    QTimer::singleShot(0, view, [view]() { view->ensureVisible(QRectF(0, 0, 400, 250)); });
}

void MainWindow::showDatabaseError()
{ QMessageBox::warning(this, "Ошибка базы данных", database->error()); }

void MainWindow::loadScene()
{
    syncing = true;
    links.clear();
    figures.clear();
    scene->clear();
    QSqlQuery query(database->connection());
    if (!query.exec("SELECT id,type,width,height,x,y FROM shapes ORDER BY id")) {
        QMessageBox::warning(this, "Ошибка чтения", query.lastError().text());
        syncing = false;
        return;
    }
    while (query.next()) {
        int id = query.value(0).toInt();
        auto item = new ShapeItem(id, query.value(1).toInt(), query.value(2).toInt(), query.value(3).toInt());
        item->setPos(query.value(4).toDouble(), query.value(5).toDouble());
        scene->addItem(item);
        figures.insert(id, item);
        connect(item, &ShapeItem::positionChanged, this, &MainWindow::shapeMoved);
    }
    if (!query.exec("SELECT first_id,second_id FROM links")) {
        QMessageBox::warning(this, "Ошибка чтения", query.lastError().text());
    } else while (query.next()) {
        int first = query.value(0).toInt(), second = query.value(1).toInt();
        if (figures.contains(first) && figures.contains(second))
            addSceneLink(first, second);
    }
    updateLines();
    syncing = false;
}

void MainWindow::addSceneLink(int first, int second)
{
    auto line = scene->addLine(QLineF(), QPen(QColor(80,90,100), 4));
    line->setFlag(QGraphicsItem::ItemIsSelectable);
    links.append({first, second, line});
}

QList<ShapeItem *> MainWindow::selectedShapes() const
{
    QList<ShapeItem *> selected;
    for (auto item : scene->selectedItems())
        if (auto figure = dynamic_cast<ShapeItem *>(item)) selected.append(figure);
    return selected;
}

void MainWindow::updateLines()
{
    for (const Link &link : links) {
        auto first = figures.value(link.first);
        auto second = figures.value(link.second);
        link.line->setLine(QLineF(first->sceneBoundingRect().center(), second->sceneBoundingRect().center()));
    }
    scene->setSceneRect(scene->itemsBoundingRect().adjusted(-40,-40,80,80).united(QRectF(0,0,1500,1000)));
}

void MainWindow::refreshTable()
{
    syncing = true;
    if (!model->select()) QMessageBox::warning(this, "Ошибка таблицы", model->lastError().text());
    // SQLite-модель загружает строки порциями: получаем все для выбора по ID.
    while (model->canFetchMore()) model->fetchMore();
    syncing = false;
    sceneSelectionChanged();
    statusBar()->showMessage(QString("Фигур на сцене: %1. Строк в таблице: %2. Связей: %3.")
                             .arg(figures.size()).arg(model->rowCount()).arg(links.size()));
}

void MainWindow::addShape()
{
    int n = figures.size();
    QPointF position(30 + (n%4)*340, 30 + (n/4)*340);
    int id = database->addShape(shapeType->currentIndex(), shapeWidth->value(), shapeHeight->value(), position);
    if (id < 0) { showDatabaseError(); return; }
    auto item = new ShapeItem(id, shapeType->currentIndex(), shapeWidth->value(), shapeHeight->value());
    item->setPos(position);
    scene->addItem(item);
    figures.insert(id, item);
    connect(item, &ShapeItem::positionChanged, this, &MainWindow::shapeMoved);
    scene->clearSelection();
    item->setSelected(true);
    scene->views().first()->ensureVisible(item);
    updateLines();
    refreshTable();
}

void MainWindow::connectShapes()
{
    auto selected = selectedShapes();
    if (selected.size() != 2) {
        statusBar()->showMessage("Для связи выделите ровно две фигуры на сцене.");
        return;
    }
    auto first = selected[0];
    auto second = selected[1];
    for (const Link &link : links) {
        if ((link.first == first->id() && link.second == second->id()) ||
            (link.first == second->id() && link.second == first->id())) {
            statusBar()->showMessage("Эти фигуры уже соединены.");
            return;
        }
    }
    if (!database->addLink(first->id(), second->id())) { showDatabaseError(); return; }
    addSceneLink(first->id(), second->id());
    updateLines();
    refreshTable();
}

void MainWindow::deleteLink()
{
    const auto selected = scene->selectedItems();
    if (selected.size() == 1) {
        for (int i = 0; i < links.size(); ++i) {
            const Link link = links.at(i);
            if (link.line != selected.first()) continue;
            if (!database->removeLink(link.first, link.second)) { showDatabaseError(); return; }
            links.removeAt(i);
            scene->removeItem(link.line);
            delete link.line;
            refreshTable();
            return;
        }
    }
    statusBar()->showMessage("Для удаления связи выберите одну линию на сцене.");
}

void MainWindow::deleteShape()
{
    auto selected = selectedShapes();
    if (selected.size() != 1) {
        statusBar()->showMessage("Для удаления выберите одну фигуру на сцене или строку таблицы.");
        return;
    }
    auto item = selected.first();
    if (!database->removeShape(item->id())) { showDatabaseError(); return; }
    loadScene();
    refreshTable();
}

void MainWindow::applyFilter()
{
    QStringList conditions;
    if (idFilter->value() > 0) conditions << QString("id=%1").arg(idFilter->value());
    if (typeFilter->currentIndex() > 0) conditions << QString("type=%1").arg(typeFilter->currentIndex()-1);
    if (countFilter->value() > 0) conditions << QString("type_count=%1").arg(countFilter->value());
    syncing = true;
    model->setFilter(conditions.join(" AND "));
    syncing = false;
    refreshTable();
}

void MainWindow::resetFilter()
{
    idFilter->setValue(0);
    typeFilter->setCurrentIndex(0);
    countFilter->setValue(0);
    applyFilter();
}

void MainWindow::sceneSelectionChanged()
{
    if (syncing) return;
    syncing = true;
    table->clearSelection();
    for (const Link &link : links) {
        QColor color = link.line->isSelected() ? QColor(200, 70, 35) : QColor(80, 90, 100);
        link.line->setPen(QPen(color, 4));
    }
    auto selected = selectedShapes();
    if (selected.size() == 1) {
        auto item = dynamic_cast<ShapeItem *>(selected.first());
        if (item) for (int row = 0; row < model->rowCount(); ++row) {
            if (model->index(row,0).data().toInt() == item->id()) {
                table->selectRow(row);
                break;
            }
        }
    }
    syncing = false;
}

void MainWindow::tableSelectionChanged()
{
    if (syncing) return;
    syncing = true;
    scene->clearSelection();
    const auto selected = table->selectionModel()->selectedRows();
    if (!selected.isEmpty()) {
        int id = model->index(selected.first().row(),0).data().toInt();
        if (figures.contains(id)) {
            figures[id]->setSelected(true);
            scene->views().first()->ensureVisible(figures[id]);
        }
    }
    syncing = false;
    for (const Link &link : links)
        link.line->setPen(QPen(QColor(80, 90, 100), 4));
}

void MainWindow::shapeMoved(int id, const QPointF &position)
{
    if (!database->moveShape(id, position)) {
        // Вернём последнее сохранённое положение, если запись не удалась.
        QSqlQuery query(database->connection());
        query.prepare("SELECT x,y FROM shapes WHERE id=?");
        query.addBindValue(id);
        if (query.exec() && query.next()) {
            QSignalBlocker blocker(figures[id]);
            figures[id]->setPos(query.value(0).toDouble(), query.value(1).toDouble());
        }
        statusBar()->showMessage("Не удалось сохранить положение: " + database->error());
    }
    updateLines();
}

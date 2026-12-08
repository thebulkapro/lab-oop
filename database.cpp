#include "database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QUuid>
#include <QVariant>
#include <algorithm>

Database::Database() : connectionName(QUuid::createUuid().toString()) {}

Database::~Database()
{
    db.close();
    db = QSqlDatabase();
    QSqlDatabase::removeDatabase(connectionName);
}

bool Database::execute(const QString &sql)
{
    QSqlQuery query(db);
    if (query.exec(sql)) return true;
    lastError = query.lastError().text();
    return false;
}

bool Database::open(const QString &fileName)
{
    db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    db.setDatabaseName(fileName);
    if (!db.open()) {
        lastError = db.lastError().text();
        return false;
    }
    // Внешние ключи нужны для автоматического удаления связей.
    if (!execute("PRAGMA foreign_keys = ON")) return false;
    if (!db.transaction()) { lastError = db.lastError().text(); return false; }
    const QStringList commands = {
        "CREATE TABLE IF NOT EXISTS shapes ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "type INTEGER NOT NULL CHECK(type BETWEEN 0 AND 2), "
        "width INTEGER NOT NULL CHECK(width > 0), "
        "height INTEGER NOT NULL CHECK(height > 0), "
        "x REAL NOT NULL, y REAL NOT NULL)",
        "CREATE TABLE IF NOT EXISTS links ("
        "first_id INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE, "
        "second_id INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE, "
        "PRIMARY KEY(first_id, second_id), CHECK(first_id < second_id))",
        "CREATE TABLE IF NOT EXISTS type_counts ("
        "type INTEGER PRIMARY KEY, total INTEGER NOT NULL DEFAULT 0)",
        "INSERT OR IGNORE INTO type_counts(type,total) VALUES(0,0),(1,0),(2,0)",
        // Подсчёт хранится физически и меняется в той же операции, что и фигура.
        "CREATE TRIGGER IF NOT EXISTS shape_added AFTER INSERT ON shapes BEGIN "
        "UPDATE type_counts SET total=total+1 WHERE type=NEW.type; END",
        "CREATE TRIGGER IF NOT EXISTS shape_deleted AFTER DELETE ON shapes BEGIN "
        "UPDATE type_counts SET total=total-1 WHERE type=OLD.type; END",
        "CREATE VIEW IF NOT EXISTS shape_view AS SELECT s.id, s.type, "
        "COALESCE((SELECT group_concat(neighbor, ', ') FROM "
        "(SELECT second_id AS neighbor FROM links WHERE first_id=s.id "
        "UNION SELECT first_id AS neighbor FROM links WHERE second_id=s.id "
        "ORDER BY neighbor)), '') AS linked_ids, "
        "c.total AS type_count, s.width, s.height "
        "FROM shapes s JOIN type_counts c ON s.type=c.type"
    };
    for (const QString &sql : commands) {
        if (!execute(sql)) { db.rollback(); return false; }
    }
    if (!db.commit()) { lastError = db.lastError().text(); return false; }
    return true;
}

int Database::addShape(int type, int width, int height, const QPointF &position)
{
    QSqlQuery query(db);
    query.prepare("INSERT INTO shapes(type,width,height,x,y) VALUES(?,?,?,?,?)");
    query.addBindValue(type);
    query.addBindValue(width);
    query.addBindValue(height);
    query.addBindValue(position.x());
    query.addBindValue(position.y());
    if (!query.exec()) { lastError = query.lastError().text(); return -1; }
    return query.lastInsertId().toInt();
}

bool Database::addLink(int first, int second)
{
    // Упорядоченная пара исключает повторную связь B–A после A–B.
    if (first > second) std::swap(first, second);
    QSqlQuery query(db);
    query.prepare("INSERT INTO links(first_id,second_id) VALUES(?,?)");
    query.addBindValue(first);
    query.addBindValue(second);
    if (query.exec()) return true;
    lastError = query.lastError().text();
    return false;
}

bool Database::removeLink(int first, int second)
{
    if (first > second) std::swap(first, second);
    QSqlQuery query(db);
    query.prepare("DELETE FROM links WHERE first_id=? AND second_id=?");
    query.addBindValue(first);
    query.addBindValue(second);
    if (!query.exec()) { lastError = query.lastError().text(); return false; }
    if (query.numRowsAffected() == 1) return true;
    lastError = QString::fromUtf8("Связь не найдена.");
    return false;
}

bool Database::removeShape(int id)
{
    QSqlQuery query(db);
    query.prepare("DELETE FROM shapes WHERE id=?");
    query.addBindValue(id);
    if (!query.exec()) { lastError = query.lastError().text(); return false; }
    if (query.numRowsAffected() == 1) return true;
    lastError = QString::fromUtf8("Фигура не найдена.");
    return false;
}

bool Database::moveShape(int id, const QPointF &position)
{
    QSqlQuery query(db);
    query.prepare("UPDATE shapes SET x=?, y=? WHERE id=?");
    query.addBindValue(position.x());
    query.addBindValue(position.y());
    query.addBindValue(id);
    if (!query.exec()) { lastError = query.lastError().text(); return false; }
    if (query.numRowsAffected() == 1) return true;
    lastError = QString::fromUtf8("Фигура не найдена.");
    return false;
}

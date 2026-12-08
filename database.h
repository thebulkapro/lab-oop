#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QPointF>

// Все изменения БД проходят через этот класс.
class Database {
public:
    Database();
    ~Database();
    bool open(const QString &fileName);
    QSqlDatabase connection() const { return db; }
    QString error() const { return lastError; }
    int addShape(int type, int width, int height, const QPointF &position);
    bool addLink(int first, int second);
    bool removeLink(int first, int second);
    bool removeShape(int id);
    bool moveShape(int id, const QPointF &position);
private:
    QSqlDatabase db;
    QString connectionName;
    QString lastError;
    bool execute(const QString &sql);
    Q_DISABLE_COPY(Database)
};
#endif

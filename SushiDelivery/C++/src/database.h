#pragma once
#include <QSqlDatabase>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector>
#include "schema.h"

struct Result {
    QStringList headers;
    QVector<QVariantList> rows;
};

class Database {
public:
    Database();
    bool open(const QString &password);
    QString error() const { return lastError; }
    Result select(const QString &sql, const QVariantList &args = {});
    Result records(const Table &table);
    QVariantList record(const Table &table, int id);
    bool write(const Table &table, const QVariantList &values, int id);
    bool remove(const Table &table, int id);
private:
    QSqlDatabase connection;
    QString lastError;
    bool modify(const QString &sql, const QVariantList &args);
};

#include "database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QtGlobal>

Database::Database() : connection(QSqlDatabase::addDatabase("QPSQL")) {
    connection.setHostName(qEnvironmentVariable("PGHOST", "localhost"));
    bool ok;
    int port = qEnvironmentVariableIntValue("PGPORT", &ok);
    connection.setPort(ok && port > 0 && port <= 65535 ? port : 5432);
    connection.setDatabaseName(qEnvironmentVariable("PGDATABASE", "sushi_delivery"));
    connection.setUserName(qEnvironmentVariable("PGUSER", "postgres"));
}

bool Database::open(const QString &password) {
    lastError.clear();
    if (connection.open(connection.userName(), password)) return true;
    lastError = connection.lastError().text();
    return false;
}

Result Database::select(const QString &sql, const QVariantList &args) {
    lastError.clear();
    QSqlQuery query(connection);
    bool success;
    if (args.isEmpty()) {
        success = query.exec(sql);
    } else {
        success = query.prepare(sql);
        if (success) {
            for (const auto &arg : args) query.addBindValue(arg);
            success = query.exec();
        }
    }
    if (!success) {
        lastError = query.lastError().text();
        return {};
    }
    Result result;
    for (int i = 0; i < query.record().count(); ++i)
        result.headers << query.record().fieldName(i);
    while (query.next()) {
        QVariantList row;
        for (int i = 0; i < result.headers.size(); ++i) row << query.value(i);
        result.rows.append(row);
    }
    if (query.lastError().isValid()) lastError = query.lastError().text();
    return result;
}

Result Database::records(const Table &table) {
    QStringList columns{"id"};
    for (const auto &field : table.fields) columns << field.name;
    return select("SELECT " + columns.join(", ") + " FROM " + table.name + " ORDER BY id");
}

QVariantList Database::record(const Table &table, int id) {
    QStringList columns;
    for (const auto &field : table.fields) columns << field.name;
    Result result = select("SELECT " + columns.join(", ") + " FROM " + table.name + " WHERE id = ?", {id});
    return result.rows.isEmpty() ? QVariantList{} : result.rows.first();
}

bool Database::modify(const QString &sql, const QVariantList &args) {
    lastError.clear();
    if (!connection.transaction()) {
        lastError = connection.lastError().text();
        return false;
    }
    QSqlQuery query(connection);
    bool success = query.prepare(sql);
    if (success) {
        for (const auto &arg : args) query.addBindValue(arg);
        success = query.exec();
    }
    if (!success) lastError = query.lastError().text();
    else if (query.numRowsAffected() == 0) lastError = "Запись не найдена.";
    if (!lastError.isEmpty()) {
        connection.rollback();
        return false;
    }
    if (!connection.commit()) {
        lastError = connection.lastError().text();
        connection.rollback();
        return false;
    }
    return true;
}

bool Database::write(const Table &table, const QVariantList &values, int id) {
    QStringList names, placeholders, assignments;
    for (const auto &field : table.fields) {
        names << field.name;
        placeholders << "?";
        assignments << field.name + " = ?";
    }
    if (id == 0)
        return modify("INSERT INTO " + table.name + " (" + names.join(", ") + ") VALUES (" +
                      placeholders.join(", ") + ")", values);
    QVariantList args = values;
    args << id;
    return modify("UPDATE " + table.name + " SET " + assignments.join(", ") + " WHERE id = ?", args);
}

bool Database::remove(const Table &table, int id) {
    return modify("DELETE FROM " + table.name + " WHERE id = ?", {id});
}

#pragma once
#include <QString>
#include <QVector>

struct Field {
    QString name;
    QString label;
    QString reference;
    bool nullable = false;
    QString initial;
};

struct Table {
    QString name;
    QString title;
    QVector<Field> fields;
};

const QVector<Table> &tables();

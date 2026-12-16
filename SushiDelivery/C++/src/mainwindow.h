#pragma once
#include <QMainWindow>
#include "database.h"

class QTabWidget;
class QTableWidget;
class QLabel;
class QComboBox;
class QPlainTextEdit;
class QPushButton;

class MainWindow : public QMainWindow {
public:
    MainWindow();
private:
    Database db;
    QTabWidget *tabs;
    QLabel *status;
    QPushButton *connectButton;
    QVector<QTableWidget *> views;
    QComboBox *queryBox;
    QPlainTextEdit *sqlText;
    QTableWidget *queryResult;
    QStringList statements;
    void connectToDatabase();
    QWidget *tablePage(int index);
    QWidget *queryPage();
    void refresh(int index);
    void refreshAll();
    int selectedId(int index);
    void edit(int index, bool adding);
    void remove(int index);
    void runQuery();
    void showResult(QTableWidget *view, const Result &result);
    void error(const QString &message);
};

#include "mainwindow.h"
#include <QComboBox>
#include <QDateTime>
#include <QMetaType>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
QString display(const QVariant &value) {
    if (value.isNull()) return QString::fromUtf8("—");
    if (value.userType() == QMetaType::QDateTime)
        return value.toDateTime().toString("yyyy-MM-dd HH:mm:ss");
    return value.toString();
}
QString resourceText(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    return QString::fromUtf8(file.readAll());
}
QTableWidget *makeView(QWidget *parent) {
    auto *view = new QTableWidget(parent);
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view->setAlternatingRowColors(true);
    view->horizontalHeader()->setStretchLastSection(true);
    return view;
}
}

MainWindow::MainWindow() {
    setWindowTitle("Доставка суши");
    resize(1150, 680);
    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    auto *top = new QHBoxLayout;
    connectButton = new QPushButton("Подключиться к PostgreSQL");
    status = new QLabel("База данных не подключена");
    top->addWidget(connectButton);
    top->addWidget(status, 1);
    layout->addLayout(top);
    tabs = new QTabWidget;
    for (int i = 0; i < tables().size(); ++i)
        tabs->addTab(tablePage(i), tables()[i].title);
    tabs->addTab(queryPage(), "SQL-запросы");
    tabs->setEnabled(false);
    layout->addWidget(tabs);
    setCentralWidget(central);
    connect(connectButton, &QPushButton::clicked, this, &MainWindow::connectToDatabase);
}

void MainWindow::connectToDatabase() {
    bool accepted;
    QString password = QInputDialog::getText(this, "Подключение", "Пароль PostgreSQL:",
                                            QLineEdit::Password, "", &accepted);
    if (!accepted) return;
    if (!db.open(password)) { error(db.error()); return; }
    tabs->setEnabled(true);
    connectButton->setEnabled(false);
    refreshAll();
}

QWidget *MainWindow::tablePage(int index) {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton("Добавить");
    auto *change = new QPushButton("Изменить");
    auto *del = new QPushButton("Удалить");
    auto *reload = new QPushButton("Обновить");
    buttons->addWidget(add);
    buttons->addWidget(change);
    buttons->addWidget(del);
    buttons->addWidget(reload);
    buttons->addStretch();
    layout->addLayout(buttons);
    auto *view = makeView(page);
    views << view;
    layout->addWidget(view);
    connect(add, &QPushButton::clicked, this, [this, index] { edit(index, true); });
    connect(change, &QPushButton::clicked, this, [this, index] { edit(index, false); });
    connect(del, &QPushButton::clicked, this, [this, index] { remove(index); });
    connect(reload, &QPushButton::clicked, this, [this, index] { refresh(index); });
    connect(view, &QTableWidget::cellDoubleClicked, this, [this, index](int, int) { edit(index, false); });
    return page;
}

void MainWindow::showResult(QTableWidget *view, const Result &result) {
    view->clear();
    view->setColumnCount(result.headers.size());
    view->setRowCount(result.rows.size());
    view->setHorizontalHeaderLabels(result.headers);
    for (int row = 0; row < result.rows.size(); ++row)
        for (int col = 0; col < result.headers.size(); ++col)
            view->setItem(row, col, new QTableWidgetItem(display(result.rows[row][col])));
    view->resizeColumnsToContents();
}

void MainWindow::refresh(int index) {
    const auto &table = tables()[index];
    Result result = db.records(table);
    if (!db.error().isEmpty()) { error(db.error()); return; }
    result.headers = QStringList{"ID"};
    for (const auto &field : table.fields) result.headers << field.label;
    showResult(views[index], result);
    status->setText(table.title + ": записей " + QString::number(result.rows.size()));
}

void MainWindow::refreshAll() {
    for (int i = 0; i < tables().size(); ++i) refresh(i);
}

int MainWindow::selectedId(int index) {
    auto *view = views[index];
    int row = view->currentRow();
    if (row < 0 || !view->item(row, 0)) { error("Выберите запись."); return 0; }
    return view->item(row, 0)->text().toInt();
}

void MainWindow::edit(int index, bool adding) {
    const auto &table = tables()[index];
    int id = adding ? 0 : selectedId(index);
    if (!adding && !id) return;
    QVariantList current;
    if (!adding) {
        current = db.record(table, id);
        if (current.isEmpty()) { error(db.error().isEmpty() ? "Запись не найдена." : db.error()); return; }
    }

    QDialog dialog(this);
    dialog.setWindowTitle(adding ? "Добавление записи" : "Изменение записи");
    auto *layout = new QFormLayout(&dialog);
    QVector<QWidget *> fields;
    for (int i = 0; i < table.fields.size(); ++i) {
        const auto &field = table.fields[i];
        if (!field.reference.isEmpty()) {
            auto *box = new QComboBox(&dialog);
            QString sql = field.reference == "orders" ? "SELECT id, address FROM orders ORDER BY id"
                : "SELECT id, name FROM " + field.reference + " ORDER BY id";
            Result choices = db.select(sql);
            if (!db.error().isEmpty()) { error(db.error()); return; }
            for (const auto &row : choices.rows)
                box->addItem(row[0].toString() + " — " + display(row[1]), row[0]);
            if (!adding) box->setCurrentIndex(box->findData(current[i]));
            fields << box;
            layout->addRow(field.label, box);
        } else {
            auto *line = new QLineEdit(&dialog);
            if (!adding && !current[i].isNull()) line->setText(display(current[i]));
            else if (adding) {
                if (field.initial == "now") line->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
                else if (field.initial == "hour") line->setText(QDateTime::currentDateTime().addSecs(3600).toString("yyyy-MM-dd HH:mm:ss"));
                else line->setText(field.initial);
            }
            fields << line;
            layout->addRow(field.label, line);
        }
    }
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    layout->addRow(buttons);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        QVariantList values;
        for (int i = 0; i < fields.size(); ++i) {
            if (auto *box = qobject_cast<QComboBox *>(fields[i])) {
                if (box->currentIndex() < 0) { error("Нет доступной связанной записи."); return; }
                values << box->currentData();
            } else {
                QString value = qobject_cast<QLineEdit *>(fields[i])->text().trimmed();
                if (value.isEmpty() && !table.fields[i].nullable) {
                    error("Заполните поле: " + table.fields[i].label); return;
                }
                values << (value.isEmpty() ? QVariant(QVariant::String) : QVariant(value));
            }
        }
        if (!db.write(table, values, id)) { error(db.error()); return; }
        dialog.accept();
    });
    if (dialog.exec() == QDialog::Accepted) {
        refreshAll();
        status->setText("Изменения сохранены в PostgreSQL.");
    }
}

void MainWindow::remove(int index) {
    int id = selectedId(index);
    if (!id) return;
    QString message = index == 3 ? "Удалить заказ и все его позиции?" : "Удалить выбранную запись?";
    if (QMessageBox::question(this, "Удаление", message) != QMessageBox::Yes) return;
    if (!db.remove(tables()[index], id)) { error(db.error()); return; }
    refreshAll();
    status->setText("Запись удалена.");
}

QWidget *MainWindow::queryPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *controls = new QHBoxLayout;
    queryBox = new QComboBox;
    auto *run = new QPushButton("Выполнить");
    for (const QString &title : resourceText(":/sql/query_titles.txt").split('\n'))
        if (!title.trimmed().isEmpty()) queryBox->addItem(title.trimmed());
    for (const QString &sql : resourceText(":/sql/queries.sql").split(';'))
        if (!sql.trimmed().isEmpty()) statements << sql.trimmed() + ";";
    controls->addWidget(queryBox, 1);
    controls->addWidget(run);
    layout->addLayout(controls);
    sqlText = new QPlainTextEdit;
    sqlText->setReadOnly(true);
    sqlText->setMaximumHeight(150);
    sqlText->setPlainText(statements.value(0));
    layout->addWidget(sqlText);
    queryResult = makeView(page);
    layout->addWidget(queryResult);
    connect(queryBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int i) {
        sqlText->setPlainText(statements.value(i));
        queryResult->clear();
        queryResult->setRowCount(0);
    });
    run->setEnabled(statements.size() == 10 && queryBox->count() == 10);
    connect(run, &QPushButton::clicked, this, &MainWindow::runQuery);
    return page;
}

void MainWindow::runQuery() {
    Result result = db.select(statements.value(queryBox->currentIndex()));
    if (!db.error().isEmpty()) { error(db.error()); return; }
    showResult(queryResult, result);
    status->setText("Получено строк: " + QString::number(result.rows.size()));
}

void MainWindow::error(const QString &message) {
    QMessageBox::warning(this, "Ошибка", message);
}

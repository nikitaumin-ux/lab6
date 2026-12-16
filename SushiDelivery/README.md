# Лабораторная работа № 6 — Базы данных. Доставка суши

Две программы работают с одной PostgreSQL БД sushi_delivery. Таблицы: categories,
dishes, customers, orders, order_items. В заказе может быть несколько блюд.
Цена в order_items фиксируется в момент ввода и не зависит от дальнейшего изменения цены в меню.

## Подготовка Ubuntu
```bash
sudo apt update
sudo apt install postgresql postgresql-contrib qtbase5-dev qt5-qmake libqt5sql5-psql build-essential golang-go
sudo systemctl start postgresql
sudo -u postgres psql
```
В psql задайте собственный пароль пользователя postgres и создайте отдельную базу:
```sql
\password postgres
CREATE DATABASE sushi_delivery;
\q
```
Запускайте команды из корня распакованного архива.
```bash
psql -h localhost -U postgres -d sushi_delivery -v ON_ERROR_STOP=1 -f C++/sql/create.sql
```
Скрипт предназначен для пустой базы. SQL-файлы в Go/sql идентичны C++/sql.

## C++ (Qt Widgets, Qt SQL)
```bash
cd C++
qmake SushiDelivery.pro
make -j2
./sushi_delivery
```
Нажмите «Подключиться к PostgreSQL», введите свой пароль. На пяти вкладках
можно просматривать, добавлять, изменять и удалять записи. ID связанной записи
выбирается в выпадающем списке. «Сохранить» в диалоге сразу записывает
данные в транзакции; «Отмена» не меняет БД. Для заказа сначала создайте
строку во вкладке «Заказы», затем добавьте позиции во вкладке «Состав заказов».
Укажите цену порции на момент заказа вручную. Пустое поле delivered_at означает
активную доставку; заполните фактическое время для её завершения.

## Go (консоль)
```bash
cd Go
go mod tidy
go build -o sushi_delivery .
read -rsp 'Пароль PostgreSQL: ' PGPASSWORD; echo
export PGPASSWORD
./sushi_delivery
unset PGPASSWORD
```
Если используется другой адрес или имя пользователя, настройте PGHOST, PGPORT,
PGDATABASE, PGUSER; в C++ пароль вводится в приложении, в Go — через PGPASSWORD.
По умолчанию localhost:5432, sushi_delivery, postgres.
В Go для изменения оставьте поле пустым, чтобы сохранить текущее значение.
NULL очищает nullable-поле delivered_at.

## Проверка
Из корня архива после создания БД:
```bash
psql -h localhost -U postgres -d sushi_delivery -v ON_ERROR_STOP=1 -f tests/verify.sql
psql -h localhost -U postgres -d sushi_delivery -v ON_ERROR_STOP=1 -f C++/sql/queries.sql
```
Тест verify.sql рассчитан на исходный набор и откатывает изменения. Запускать
сразу после create.sql. Проверка на SQLite с адаптацией синтаксиса дат и SERIAL:
```bash
python3 tests/check_sql.py
```
Она проверяет 10 запросов, CRUD, ключи и ограничения. Это не заменяет проверку 
в PostgreSQL и запуск двух приложений.

## Скриншоты для отчёта
1. Пять вкладок таблиц с исходными данными.
2. Добавление категории «Соусы», переименование в «Добавки», удаление.
3. Вкладка SQL-запросов: выбрать каждый из десяти запросов и нажать «Выполнить».

Исходные заказы задаются относительно времени создания БД. По мере истечения
срока их доставки количество просроченных заказов может увеличиться.
Учебная версия не реализует оплату, назначение курьеров и автоматическое
расчёт времени доставки.

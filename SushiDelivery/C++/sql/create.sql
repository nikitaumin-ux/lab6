BEGIN;

CREATE TABLE categories (
    id SERIAL PRIMARY KEY,
    name VARCHAR(100) NOT NULL UNIQUE CHECK (btrim(name) <> '')
);

CREATE TABLE dishes (
    id SERIAL PRIMARY KEY,
    name VARCHAR(150) NOT NULL UNIQUE CHECK (btrim(name) <> ''),
    category_id INTEGER NOT NULL REFERENCES categories(id),
    price INTEGER NOT NULL CHECK (price > 0),
    weight INTEGER NOT NULL CHECK (weight > 0)
);

CREATE TABLE customers (
    id SERIAL PRIMARY KEY,
    name VARCHAR(150) NOT NULL CHECK (btrim(name) <> ''),
    phone VARCHAR(30) NOT NULL CHECK (btrim(phone) <> '')
);

CREATE TABLE orders (
    id SERIAL PRIMARY KEY,
    customer_id INTEGER NOT NULL REFERENCES customers(id),
    address VARCHAR(200) NOT NULL CHECK (btrim(address) <> ''),
    ordered_at TIMESTAMP NOT NULL DEFAULT LOCALTIMESTAMP,
    promised_at TIMESTAMP NOT NULL CHECK (promised_at >= ordered_at),
    delivered_at TIMESTAMP CHECK (delivered_at >= ordered_at)
);

CREATE TABLE order_items (
    id SERIAL PRIMARY KEY,
    order_id INTEGER NOT NULL REFERENCES orders(id) ON DELETE CASCADE,
    dish_id INTEGER NOT NULL REFERENCES dishes(id),
    quantity INTEGER NOT NULL CHECK (quantity > 0),
    unit_price INTEGER NOT NULL CHECK (unit_price > 0),
    UNIQUE (order_id, dish_id)
);

INSERT INTO categories(name) VALUES
('Классические роллы'), ('Запечённые роллы'), ('Суши'),
('Сеты'), ('Напитки'), ('Десерты');

INSERT INTO dishes(name, category_id, price, weight) VALUES
('Филадельфия', 1, 490, 260),
('Калифорния', 1, 410, 240),
('Ролл с огурцом', 1, 190, 130),
('Запечённый лосось', 2, 520, 270),
('Запечённая креветка', 2, 480, 250),
('Суши с лососем', 3, 140, 35),
('Суши с тунцом', 3, 160, 35),
('Сет Токио', 4, 1390, 900),
('Сет Осака', 4, 1090, 750),
('Морс', 5, 120, 300);

INSERT INTO customers(name, phone) VALUES
('Алексей Орлов', '100-201'), ('Мария Волкова', '100-202'),
('Илья Соколов', '100-203'), ('Анна Лебедева', '100-204'),
('Денис Козлов', '100-205'), ('Ольга Морозова', '100-206'),
('Никита Павлов', '100-207');

INSERT INTO orders(customer_id, address, ordered_at, promised_at, delivered_at) VALUES
(1, 'ул. Ленина, 10', LOCALTIMESTAMP - INTERVAL '5 hours', LOCALTIMESTAMP - INTERVAL '4 hours', LOCALTIMESTAMP - INTERVAL '4 hours 15 minutes'),
(2, 'ул. Гоголя, 15', LOCALTIMESTAMP - INTERVAL '4 hours', LOCALTIMESTAMP - INTERVAL '3 hours', LOCALTIMESTAMP - INTERVAL '3 hours 10 minutes'),
(3, 'ул. Кирова, 8', LOCALTIMESTAMP - INTERVAL '90 minutes', LOCALTIMESTAMP - INTERVAL '30 minutes', NULL),
(4, 'ул. Садовая, 12', LOCALTIMESTAMP - INTERVAL '20 minutes', LOCALTIMESTAMP + INTERVAL '40 minutes', NULL),
(2, 'ул. Гоголя, 15', LOCALTIMESTAMP - INTERVAL '10 minutes', LOCALTIMESTAMP + INTERVAL '50 minutes', NULL),
(5, 'ул. Советская, 6', LOCALTIMESTAMP - INTERVAL '3 hours', LOCALTIMESTAMP - INTERVAL '2 hours', LOCALTIMESTAMP - INTERVAL '2 hours 5 minutes'),
(3, 'ул. Кирова, 8', LOCALTIMESTAMP - INTERVAL '6 hours', LOCALTIMESTAMP - INTERVAL '5 hours', LOCALTIMESTAMP - INTERVAL '5 hours 20 minutes');

INSERT INTO order_items(order_id, dish_id, quantity, unit_price) VALUES
(1, 1, 2, 490), (1, 10, 2, 120),
(2, 8, 1, 1390), (2, 6, 3, 140),
(3, 4, 1, 520), (3, 1, 1, 490),
(4, 9, 1, 1090), (4, 10, 2, 120),
(5, 2, 2, 410), (5, 7, 2, 160),
(6, 5, 1, 480), (7, 1, 2, 490);

COMMIT;

-- Запуск после create.sql. Все тестовые изменения откатываются.
BEGIN;
DO $$
DECLARE
    test_id integer;
BEGIN
    IF (SELECT count(*) FROM categories) <> 6
        OR (SELECT count(*) FROM dishes) <> 10
        OR (SELECT count(*) FROM customers) <> 7
        OR (SELECT count(*) FROM orders) <> 7
        OR (SELECT count(*) FROM order_items) <> 12 THEN
        RAISE EXCEPTION 'Не совпадает количество исходных записей';
    END IF;
    INSERT INTO categories(name) VALUES ('Тестовые соусы') RETURNING id INTO test_id;
    UPDATE categories SET name = 'Тестовые добавки' WHERE id = test_id;
    IF NOT EXISTS (SELECT 1 FROM categories WHERE id = test_id AND name = 'Тестовые добавки') THEN
        RAISE EXCEPTION 'Ошибка UPDATE';
    END IF;
    DELETE FROM categories WHERE id = test_id;
    IF EXISTS (SELECT 1 FROM categories WHERE id = test_id) THEN RAISE EXCEPTION 'Ошибка DELETE'; END IF;
    BEGIN
        UPDATE dishes SET price = 0 WHERE id = 1;
        RAISE EXCEPTION 'Не сработал CHECK';
    EXCEPTION WHEN check_violation THEN NULL;
    END;
    BEGIN
        INSERT INTO dishes(name, category_id, price, weight) VALUES ('Тест', -1, 200, 150);
        RAISE EXCEPTION 'Не сработал внешний ключ';
    EXCEPTION WHEN foreign_key_violation THEN NULL;
    END;
    IF (SELECT SUM(quantity) FROM order_items WHERE dish_id = 1) <> 5 THEN
        RAISE EXCEPTION 'Ошибка подсчёта порций';
    END IF;
    DELETE FROM orders WHERE id = 1;
    IF EXISTS (SELECT 1 FROM order_items WHERE order_id = 1) THEN
        RAISE EXCEPTION 'Не сработало каскадное удаление';
    END IF;
    RAISE NOTICE 'SQL-тесты пройдены';
END $$;
ROLLBACK;

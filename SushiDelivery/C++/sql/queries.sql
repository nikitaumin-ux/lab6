SELECT d.name AS dish, c.name AS category, d.price, d.weight
FROM dishes d INNER JOIN categories c ON c.id = d.category_id
ORDER BY c.name, d.name;

SELECT name, price, weight
FROM dishes
ORDER BY price DESC, id
LIMIT 5;

SELECT name, price
FROM dishes
WHERE price < (SELECT AVG(price) FROM dishes)
ORDER BY price, name;

SELECT c.name AS customer, COUNT(o.id) AS orders_count
FROM customers c LEFT JOIN orders o ON o.customer_id = c.id
GROUP BY c.id, c.name
ORDER BY orders_count DESC, c.name;

SELECT c.name, c.phone
FROM customers c
WHERE NOT EXISTS (SELECT 1 FROM orders o WHERE o.customer_id = c.id)
ORDER BY c.name;

SELECT o.id, c.name AS customer, o.address, o.promised_at
FROM orders o JOIN customers c ON c.id = o.customer_id
WHERE o.delivered_at IS NULL
ORDER BY o.promised_at, o.id;

SELECT c.name AS category, COUNT(d.id) AS positions,
       ROUND(AVG(d.price), 2) AS average_price
FROM dishes d RIGHT JOIN categories c ON d.category_id = c.id
GROUP BY c.id, c.name
ORDER BY c.name;

SELECT c.name AS category, COUNT(d.id) AS positions
FROM categories c JOIN dishes d ON d.category_id = c.id
GROUP BY c.id, c.name
HAVING COUNT(d.id) > 1
ORDER BY positions DESC, c.name;

SELECT d.name AS dish, COALESCE(SUM(i.quantity), 0) AS portions
FROM dishes d LEFT JOIN order_items i ON i.dish_id = d.id
GROUP BY d.id, d.name
ORDER BY portions DESC, d.name;

SELECT o.id, c.name AS customer, o.promised_at,
       COALESCE(SUM(i.quantity * i.unit_price), 0) AS total_rub
FROM orders o JOIN customers c ON c.id = o.customer_id
LEFT JOIN order_items i ON i.order_id = o.id
WHERE o.delivered_at IS NULL AND o.promised_at < LOCALTIMESTAMP
GROUP BY o.id, c.name, o.promised_at
ORDER BY o.promised_at, o.id;

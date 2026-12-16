"""Локальная проверка логики SQL на SQLite (не заменяет проверку PostgreSQL)."""
import json
import re
import sqlite3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SQL = ROOT / 'C++' / 'sql'
NOW = '2026-12-16 13:00:00'
TABLES = ['categories', 'dishes', 'customers', 'orders', 'order_items']

def translate(sql):
    sql = sql.replace('SERIAL PRIMARY KEY', 'INTEGER PRIMARY KEY AUTOINCREMENT')
    sql = sql.replace('DEFAULT LOCALTIMESTAMP', 'DEFAULT CURRENT_TIMESTAMP')
    def date_expr(match):
        sign, interval = match.groups()
        units = re.findall(r'(\d+) (hours?|minutes?)', interval)
        modifiers = ', '.join(f"'{sign}{num} {unit}'" for num, unit in units)
        return f"datetime('{NOW}', {modifiers})"
    sql = re.sub(r"LOCALTIMESTAMP\s*([+-])\s*INTERVAL '([^']+)'", date_expr, sql)
    return sql.replace('LOCALTIMESTAMP', f"'{NOW}'")

def collect(cur):
    return {'headers': [d[0] for d in cur.description], 'rows': cur.fetchall()}

def main():
    con = sqlite3.connect(':memory:')
    con.execute('PRAGMA foreign_keys=ON')
    con.create_function('btrim', 1, lambda s: s.strip())
    con.executescript(translate((SQL / 'create.sql').read_text(encoding='utf-8')))
    data = {t: collect(con.execute(f'SELECT * FROM {t} ORDER BY id')) for t in TABLES}
    queries = [q.strip() for q in (SQL / 'queries.sql').read_text(encoding='utf-8').split(';') if q.strip()]
    results = [collect(con.execute(translate(q))) for q in queries]
    counts = [len(v['rows']) for v in results]
    assert counts == [10, 5, 7, 7, 2, 3, 6, 4, 10, 1], counts
    assert results[9]['rows'][0][-1] == 1010
    assert results[8]['rows'][0] == ('Филадельфия', 5)
    con.execute("INSERT INTO categories(name) VALUES ('Соусы')")
    added = collect(con.execute('SELECT * FROM categories ORDER BY id'))
    con.execute("UPDATE categories SET name='Добавки' WHERE name='Соусы'")
    edited = collect(con.execute('SELECT * FROM categories ORDER BY id'))
    con.execute("DELETE FROM categories WHERE name='Добавки'")
    deleted = collect(con.execute('SELECT * FROM categories ORDER BY id'))
    assert [len(x['rows']) for x in [added,edited,deleted]] == [7,7,6]
    for stmt in ["INSERT INTO dishes(name,category_id,price,weight) VALUES ('Test',999,10,10)",
                 "UPDATE dishes SET price=0 WHERE id=1",
                 "INSERT INTO order_items(order_id,dish_id,quantity,unit_price) VALUES (1,1,1,490)",
                 "DELETE FROM dishes WHERE id=1"]:
        try:
            con.execute(stmt)
        except sqlite3.IntegrityError:
            pass
        else:
            raise AssertionError('Ограничение не сработало: '+stmt)
    con.execute('SAVEPOINT cascade_test')
    con.execute('DELETE FROM orders WHERE id=1')
    assert con.execute('SELECT COUNT(*) FROM order_items WHERE order_id=1').fetchone()[0]==0
    con.execute('ROLLBACK TO cascade_test')
    con.execute('RELEASE cascade_test')
    result={'tables': data, 'queries':results,'crud':[added,edited,deleted], 'now':NOW}
    print(json.dumps(result,ensure_ascii=False,indent=2))

if __name__ == '__main__':
    main()

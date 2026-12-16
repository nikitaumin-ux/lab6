#include "schema.h"

const QVector<Table> &tables() {
    static const QVector<Table> data{
        {"categories", "Категории", {{"name", "Название", ""}}},
        {"dishes", "Меню", {
            {"name", "Блюдо", ""}, {"category_id", "Категория", "categories"},
            {"price", "Цена, руб.", ""}, {"weight", "Масса, г", ""}
        }},
        {"customers", "Клиенты", {
            {"name", "Имя", ""}, {"phone", "Телефон", ""}
        }},
        {"orders", "Заказы", {
            {"customer_id", "Клиент", "customers"}, {"address", "Адрес", ""},
            {"ordered_at", "Принят (ГГГГ-ММ-ДД ЧЧ:ММ:СС)", "", false, "now"},
            {"promised_at", "Доставить до", "", false, "hour"},
            {"delivered_at", "Доставлен (пусто, если нет)", "", true}
        }},
        {"order_items", "Состав заказов", {
            {"order_id", "Номер заказа", "orders"}, {"dish_id", "Блюдо", "dishes"},
            {"quantity", "Порций", "", false, "1"}, {"unit_price", "Цена порции, руб.", ""}
        }}
    };
    return data;
}

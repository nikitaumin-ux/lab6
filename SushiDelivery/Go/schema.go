package main

type Field struct {
    Name, Label, Reference, Default string
    Nullable bool
}

type Table struct {
    Name, Title string
    Fields []Field
}

var tables = []Table{
    {"categories", "Категории", []Field{
        {Name: "name", Label: "Название"},
    }},
    {"dishes", "Меню", []Field{
        {Name: "name", Label: "Блюдо"},
        {Name: "category_id", Label: "ID категории", Reference: "categories"},
        {Name: "price", Label: "Цена, руб."},
        {Name: "weight", Label: "Масса, г"},
    }},
    {"customers", "Клиенты", []Field{
        {Name: "name", Label: "Имя"},
        {Name: "phone", Label: "Телефон"},
    }},
    {"orders", "Заказы", []Field{
        {Name: "customer_id", Label: "ID клиента", Reference: "customers"},
        {Name: "address", Label: "Адрес доставки"},
        {Name: "ordered_at", Label: "Принят (ГГГГ-ММ-ДД ЧЧ:ММ:СС)", Default: "now"},
        {Name: "promised_at", Label: "Доставить до (ГГГГ-ММ-ДД ЧЧ:ММ:СС)", Default: "hour"},
        {Name: "delivered_at", Label: "Доставлен (ГГГГ-ММ-ДД ЧЧ:ММ:СС)", Nullable: true},
    }},
    {"order_items", "Состав заказов", []Field{
        {Name: "order_id", Label: "ID заказа", Reference: "orders"},
        {Name: "dish_id", Label: "ID блюда", Reference: "dishes"},
        {Name: "quantity", Label: "Количество порций", Default: "1"},
        {Name: "unit_price", Label: "Цена порции, руб."},
    }},
}

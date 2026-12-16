package main

import (
    "bufio"
    "database/sql"
    "fmt"
    "io"
    "strconv"
    "strings"
    "time"
    "unicode/utf8"
)

type Console struct {
    in *bufio.Scanner
    db *sql.DB
}

func (c Console) read(prompt string) (string,error) {
    fmt.Print(prompt)
    if c.in.Scan() { return strings.TrimSpace(c.in.Text()),nil }
    if err := c.in.Err(); err != nil { return "",err }
    return "",io.EOF
}

func (c Console) number(prompt string) (int,error) {
    s,err := c.read(prompt)
    if err != nil { return 0,err }
    n,err := strconv.Atoi(s)
    if err != nil { return 0,fmt.Errorf("введите целое число") }
    return n,nil
}

func printable(v any) string {
    switch x := v.(type) {
    case nil: return "NULL"
    case []byte: return string(x)
    case time.Time: return x.Format("2006-01-02 15:04:05")
    default: return fmt.Sprint(v)
    }
}

func (c Console) selectRows(statement string,args ...any) error {
    rows,err := c.db.Query(statement,args...)
    if err != nil { return err }
    defer rows.Close()
    header,err := rows.Columns()
    if err != nil { return err }
    data := [][]string{header}
    widths := make([]int,len(header))
    for j,v := range header { widths[j] = utf8.RuneCountInString(v) }
    for rows.Next() {
        values := make([]any,len(header))
        ptrs := make([]any,len(header))
        for j := range values { ptrs[j] = &values[j] }
        if err = rows.Scan(ptrs...); err != nil {return err}
        line := make([]string,len(header))
        for j,v := range values {
            line[j] = strings.NewReplacer("\n"," ","\r"," ","\t"," ").Replace(printable(v))
            if n := utf8.RuneCountInString(line[j]); n > widths[j] { widths[j] = n }
        }
        data = append(data,line)
    }
    if err = rows.Err(); err != nil { return err }
    for i,line := range data {
        for j,v := range line {
            if j>0 { fmt.Print(" | ") }
            fmt.Print(v, strings.Repeat(" ",widths[j]-utf8.RuneCountInString(v)))
        }
        fmt.Println()
        if i==0 {
            parts := make([]string,len(widths))
            for j,w := range widths { parts[j] = strings.Repeat("-",w) }
            fmt.Println(strings.Join(parts,"-+-"))
        }
    }
    fmt.Printf("Получено строк: %d\n",len(data)-1)
    return nil
}

func (c Console) show(t Table) error {
    return c.selectRows("SELECT id, " + columns(t) + " FROM " + t.Name + " ORDER BY id")
}

func defaultValue(value string) string {
    now := time.Now()
    if value == "hour" { now = now.Add(time.Hour) }
    if value == "now" || value == "hour" { return now.Format("2006-01-02 15:04:05") }
    return value
}

func (c Console) readValues(t Table,current []any) ([]any,error) {
    result := make([]any,len(t.Fields))
    for j,f := range t.Fields {
        if f.Reference != "" {
            label := "name"
            if f.Reference == "orders" { label = "address" }
            if err := c.selectRows("SELECT id, " + label + " FROM " + f.Reference + " ORDER BY id"); err != nil { return nil,err }
        }
        prompt := f.Label
        initial := defaultValue(f.Default)
        if current != nil { prompt += " ["+printable(current[j])+", Enter — оставить]" } else if initial != "" { prompt += " ["+initial+"]" }
        if f.Nullable { prompt += " (NULL — пусто)" }
        s,err := c.read(prompt+": ")
        if err != nil { return nil,err }
        switch {
        case s=="" && current!=nil: result[j]=current[j]
        case f.Nullable && (strings.EqualFold(s,"NULL") || s==""): result[j]=nil
        case s=="" && initial!="": result[j]=initial
        case s=="": return nil,fmt.Errorf("поле %s обязательно",f.Label)
        default: result[j]=s
        }
    }
    return result,nil
}

func (c Console) add(t Table) error {
    values,err := c.readValues(t,nil)
    if err != nil {return err}
    var id int
    if err=c.db.QueryRow(insertStatement(t),values...).Scan(&id); err!=nil {return err}
    fmt.Printf("Добавлена запись ID %d\n",id)
    return nil
}

func (c Console) edit(t Table) error {
    if err:=c.show(t); err!=nil {return err}
    id,err:=c.number("ID: ")
    if err!=nil {return err}
    values:=make([]any,len(t.Fields))
    ptrs:=make([]any,len(values))
    for j:=range values {ptrs[j]=&values[j]}
    if err=c.db.QueryRow("SELECT "+columns(t)+" FROM "+t.Name+" WHERE id=$1",id).Scan(ptrs...); err!=nil {return err}
    values,err=c.readValues(t,values)
    if err!=nil {return err}
    if err=modify(c.db,updateStatement(t),append(values,id)...);err!=nil {return err}
    fmt.Println("Запись изменена.")
    return nil
}

func (c Console) remove(t Table) error {
    if err:=c.show(t);err!=nil {return err}
    id,err:=c.number("ID: ")
    if err!=nil {return err}
    prompt:="Удалить запись? (да/нет): "
    if t.Name=="orders" {prompt="Удалить заказ и его позиции? (да/нет): "}
    answer,err:=c.read(prompt)
    if err!=nil {return err}
    if !strings.EqualFold(answer,"да") {fmt.Println("Удаление отменено.");return nil}
    if err=modify(c.db,"DELETE FROM "+t.Name+" WHERE id=$1",id);err!=nil {return err}
    fmt.Println("Запись удалена.")
    return nil
}

func (c Console) tableMenu(t Table) error {
    for {
        fmt.Printf("\n%s\n1. Просмотр\n2. Добавление\n3. Изменение\n4. Удаление\n0. Назад\n",t.Title)
        n,err:=c.number("Выбор: ")
        if err==io.EOF{return err}
        if err!=nil {fmt.Println("Ошибка:",err);continue}
        switch n {
        case 0:return nil
        case 1:err=c.show(t)
        case 2:err=c.add(t)
        case 3:err=c.edit(t)
        case 4:err=c.remove(t)
        default:fmt.Println("Нет такого пункта.")
        }
        if err==io.EOF{return err}
        if err!=nil{fmt.Println("Ошибка:",err)}
    }
}

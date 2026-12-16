package main

import (
    "bufio"
    "fmt"
    "io"
    "os"
)

func run() error {
    db,err:=openDatabase()
    if err!=nil{return err}
    defer db.Close()
    c:=Console{in:bufio.NewScanner(os.Stdin),db:db}
    fmt.Println("Подключено к PostgreSQL.")
    for {
        fmt.Println("\nДоставка суши")
        for j,t:=range tables{fmt.Printf("%d. %s\n",j+1,t.Title)}
        fmt.Println("6. SQL-запросы\n0. Выход")
        n,err:=c.number("Выбор: ")
        if err==io.EOF{return nil}
        if err!=nil{fmt.Println("Ошибка:",err);continue}
        switch {
        case n==0:return nil
        case n>=1&&n<=len(tables):err=c.tableMenu(tables[n-1])
        case n==6:err=c.queryMenu()
        default:fmt.Println("Нет такого пункта.")
        }
        if err==io.EOF{return nil}
        if err!=nil{fmt.Println("Ошибка:",err)}
    }
}

func main(){
    if err:=run();err!=nil{
        fmt.Fprintln(os.Stderr,"Ошибка:",err)
        os.Exit(1)
    }
}

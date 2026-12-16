package main

import (
    _ "embed"
    "fmt"
    "io"
    "strings"
)

//go:embed sql/queries.sql
var querySQL string

//go:embed sql/query_titles.txt
var queryNames string

func splitNonEmpty(s,sep string) []string {
    var values []string
    for _,v:=range strings.Split(s,sep) {
        if v=strings.TrimSpace(v);v!="" {values=append(values,v)}
    }
    return values
}

func (c Console) queryMenu() error {
    titles,queries:=splitNonEmpty(queryNames,"\n"),splitNonEmpty(querySQL,";")
    if len(titles)!=10 || len(queries)!=len(titles) {return fmt.Errorf("ошибка списка запросов")}
    for {
        fmt.Println("\nSQL-запросы")
        for _,title:=range titles {fmt.Println(title)}
        fmt.Println("0. Назад")
        n,err:=c.number("Номер запроса: ")
        if err==io.EOF{return err}
        if err!=nil {fmt.Println("Ошибка:",err);continue}
        if n==0{return nil}
        if n<1||n>len(queries) {fmt.Println("Нет такого запроса.");continue}
        fmt.Println(queries[n-1]+";")
        if err=c.selectRows(queries[n-1]);err!=nil {fmt.Println("Ошибка SQL:",err)}
    }
}

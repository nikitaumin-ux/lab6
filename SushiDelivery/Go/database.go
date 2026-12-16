package main

import (
    "context"
    "database/sql"
    "fmt"
    "net"
    "net/url"
    "os"
    "strings"
    "time"

    _ "github.com/lib/pq"
)

func env(key, fallback string) string {
    if v := os.Getenv(key); v != "" { return v }
    return fallback
}

func openDatabase() (*sql.DB, error) {
    u := url.URL{Scheme: "postgres", Host: net.JoinHostPort(env("PGHOST","localhost"), env("PGPORT","5432")),
        Path: "/" + env("PGDATABASE","sushi_delivery"), User: url.User(env("PGUSER","postgres"))}
    if password, ok := os.LookupEnv("PGPASSWORD"); ok {
        u.User = url.UserPassword(env("PGUSER","postgres"), password)
    }
    options := u.Query()
    options.Set("sslmode", env("PGSSLMODE","disable"))
    u.RawQuery = options.Encode()
    db, err := sql.Open("postgres", u.String())
    if err != nil { return nil, err }
    ctx, cancel := context.WithTimeout(context.Background(), 5*time.Second)
    defer cancel()
    if err = db.PingContext(ctx); err != nil { db.Close(); return nil, err }
    return db, nil
}

func columns(t Table) string {
    names := make([]string,len(t.Fields))
    for j,f := range t.Fields { names[j] = f.Name }
    return strings.Join(names,", ")
}

func insertStatement(t Table) string {
    marks := make([]string,len(t.Fields))
    for j := range marks { marks[j] = fmt.Sprintf("$%d",j+1) }
    return fmt.Sprintf("INSERT INTO %s (%s) VALUES (%s) RETURNING id",t.Name,columns(t),strings.Join(marks,", "))
}

func updateStatement(t Table) string {
    pairs := make([]string,len(t.Fields))
    for j,f := range t.Fields { pairs[j] = fmt.Sprintf("%s = $%d",f.Name,j+1) }
    return fmt.Sprintf("UPDATE %s SET %s WHERE id = $%d",t.Name,strings.Join(pairs,", "),len(pairs)+1)
}

func modify(db *sql.DB, statement string, args ...any) error {
    res,err := db.Exec(statement,args...)
    if err != nil { return err }
    n,err := res.RowsAffected()
    if err != nil { return err }
    if n == 0 { return fmt.Errorf("запись не найдена") }
    return nil
}

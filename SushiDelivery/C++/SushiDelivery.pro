QT += widgets sql
CONFIG += c++17
TEMPLATE = app
TARGET = sushi_delivery
SOURCES += src/main.cpp src/database.cpp src/mainwindow.cpp src/schema.cpp
HEADERS += src/database.h src/mainwindow.h src/schema.h
RESOURCES += resources.qrc

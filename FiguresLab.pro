QT += core gui widgets sql
CONFIG += c++11
TEMPLATE = app
TARGET = FiguresLab
SOURCES += main.cpp database.cpp mainwindow.cpp shapeitem.cpp countdelegate.cpp
HEADERS += database.h mainwindow.h shapeitem.h countdelegate.h
# Официальный Qt 5.14.2 для macOS поставлялся для Intel.
include(macos.pri)

QT += widgets sql testlib
CONFIG += console testcase c++11
CONFIG -= app_bundle
TEMPLATE = app
TARGET = lab_tests
INCLUDEPATH += ..
SOURCES += test_lab.cpp ../database.cpp ../shapeitem.cpp ../countdelegate.cpp ../mainwindow.cpp
HEADERS += ../database.h ../shapeitem.h ../countdelegate.h ../mainwindow.h
include(../macos.pri)

QT += core gui widgets
CONFIG += c++17
TARGET = attendance_system
TEMPLATE = app

SOURCES += main.cpp \
           sqlite3.c

HEADERS += sqlite3.h

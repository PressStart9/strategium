QT += core gui widgets network testlib

CONFIG += c++17 testcase
TEMPLATE = app
TARGET = strategium_client_tests

INCLUDEPATH += $$PWD/../src

HEADERS += \
    ../src/client_types.h \
    ../src/client_state.h \
    ../src/network_client.h \
    ../src/state_processor.h \
    ../src/map_view.h \
    ../src/minimap_widget.h \
    ../src/main_window.h

SOURCES += \
    client_state_test.cpp \
    ../src/client_state.cpp \
    ../src/network_client.cpp \
    ../src/state_processor.cpp \
    ../src/map_view.cpp \
    ../src/minimap_widget.cpp \
    ../src/main_window.cpp

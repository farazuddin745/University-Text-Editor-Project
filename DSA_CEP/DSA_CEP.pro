# Qt Widgets project (qmake). Open this file in Qt Creator.

QT += widgets            # use the Qt Widgets module
CONFIG += c++17          # C++17 standard

INCLUDEPATH += include   # lets the .cpp files write #include "Document.h"

SOURCES += \
    main.cpp \
    src/Document.cpp \
    src/DocumentEditing.cpp \
    src/FileManager.cpp \
    src/MainWindow.cpp \
    src/ReplaceAlgorithms.cpp \
    src/SearchAlgorithms.cpp \
    src/TextEditorController.cpp

HEADERS += \
    include/Document.h \
    include/DynamicArray.h \
    include/FileManager.h \
    include/MainWindow.h \
    include/ReplaceAlgorithms.h \
    include/SearchAlgorithms.h \
    include/TextEditorController.h \
    include/Stack.h \
    include/TextBuffer.h \
    include/TextEdit.h

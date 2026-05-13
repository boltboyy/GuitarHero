QT += widgets multimedia
QT += core gui widgets multimedia sql

CONFIG += c++17

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    screens/beatmaploader.cpp \
    screens/gamescreen.cpp \
    screens/menuscreen.cpp \
    screens/optionsscreen.cpp \
    screens/recordsscreen.cpp \
    splashscreen.cpp

HEADERS += \
    mainwindow.h \
    screens/beatmaploader.h \
    screens/gamescreen.h \
    screens/menuscreen.h \
    screens/optionsscreen.h \
    screens/recordsscreen.h \
    splashscreen.h

RESOURCES += \
    resources.qrc \
    resources.qrc

DISTFILES += \
    README.md

# Автоматически копирует аудио в папку сборки при каждом билде
win32 {
    copyfiles.commands = \
        $(COPY_FILE) $$shell_path($$PWD/assets/sounds/demon_fire.opus) $$shell_path($$OUT_PWD/debug/demon_fire.opus) & \
        $(COPY_FILE) $$shell_path($$PWD/assets/sounds/breaking_habit.opus) $$shell_path($$OUT_PWD/debug/breaking_habit.opus) & \
        $(COPY_FILE) $$shell_path($$PWD/assets/sounds/heart_shaped_box.opus) $$shell_path($$OUT_PWD/debug/heart_shaped_box.opus)
    QMAKE_EXTRA_TARGETS += copyfiles
    POST_TARGETDEPS += copyfiles
}
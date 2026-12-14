QT       += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0
RC_ICONS = qq.ico
# day05：exe 直接输出到工程根目录（原来写死 C:\Users\L\... ，重装后用户名改成
# lenovo，靠 C:\Users\L 目录联接才能用；改成 $$PWD 后不再依赖旧路径，
# 也让下面 config.ini 的拷贝脚本源/目标路径一致）。
DESTDIR = $${PWD}
SOURCES += \
    global.cpp \
    httpmgr.cpp \
    logindialog.cpp \
    main.cpp \
    mainwindow.cpp \
    regist.cpp

HEADERS += \
    global.h \
    httpmgr.h \
    logindialog.h \
    mainwindow.h \
    regist.h \
    singleton.h

FORMS += \
    logindialog.ui \
    mainwindow.ui \
    regist.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    rc.qrc

DISTFILES += \
    config.ini \
    style/stylesheet.qss

# 教程写法：把工程目录下的 config.ini 拷到 exe 所在目录。
# 这里 Debug / Release 都拷（教程只在 release），且用 Windows 反斜杠路径 + cmd，
# 保证 Qt Creator(cmd) 和命令行 Git Bash(sh) 生成的 Makefile 都能执行。
# 注意：本工程 DESTDIR 就是工程根，源文件已经在 exe 旁边，此时源=目标，
# Windows copy 会报"文件不能复制到自身"，所以由 qmake 判断：路径相同就跳过；
# 以后把 DESTDIR 改到 bin 之类的目录，拷贝命令会自动生效。
win32 {
    TargetConfig = $${PWD}/config.ini
    TargetConfig = $$replace(TargetConfig, /, \\)
    TargetFile = $${DESTDIR}/config.ini
    TargetFile = $$replace(TargetFile, /, \\)

    !equals(TargetConfig, TargetFile) {
        QMAKE_POST_LINK += cmd /c copy /Y \"$$TargetConfig\" \"$$TargetFile\"
    }
}

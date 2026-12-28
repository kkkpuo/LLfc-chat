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
    clickedlabel.cpp \
    global.cpp \
    httpmgr.cpp \
    logindialog.cpp \
    main.cpp \
    mainwindow.cpp \
    regist.cpp \
    resetdialog.cpp \
    tcpMgr.cpp \
    timerbtn.cpp

HEADERS += \
    clickedlabel.h \
    global.h \
    httpmgr.h \
    logindialog.h \
    mainwindow.h \
    regist.h \
    resetdialog.h \
    singleton.h \
    tcpMgr.h \
    timerbtn.h

FORMS += \
    logindialog.ui \
    mainwindow.ui \
    regist.ui \
    resetdialog.ui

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
# Windows copy 会报"文件不能复制到自身"并返回 errorlevel 1，make 会误报
# "Makefile.Debug:99: ...LLFC_chat.exe Error 1"（链接其实已成功）。
# 所以用 qmake 先比「正斜杠原始路径」相同就跳过；注意不能拿反斜杠路径直接
# equals()——qmake 会把 \ 当转义符，比较结果恒为不等（2026-12-15 踩过）。
# 以后把 DESTDIR 改到 bin 之类的目录，拷贝命令会自动生效。
win32 {
    TargetConfigRaw = $${PWD}/config.ini
    TargetFileRaw = $${DESTDIR}/config.ini

    !equals(TargetConfigRaw, $$TargetFileRaw) {
        TargetConfig = $$replace(TargetConfigRaw, /, \\)
        TargetFile = $$replace(TargetFileRaw, /, \\)
        QMAKE_POST_LINK += cmd /c copy /Y \"$$TargetConfig\" \"$$TargetFile\"
    }
}

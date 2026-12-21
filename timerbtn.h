#ifndef TIMERBTN_H
#define TIMERBTN_H

#include <QPushButton>
#include <QTimer>

// day12 · 带倒计时的按钮：点击后禁用并显示 10s 倒计时，结束后恢复可点
// 注意：没有 Q_OBJECT（不需要自定义信号槽），复用 QPushButton 自带的 clicked 信号
class TimerBtn : public QPushButton
{
public:
    TimerBtn(QWidget *parent = nullptr);
    ~TimerBtn();

    // 重写 mouseReleaseEvent：点击后先禁用自己再发射 clicked
    void mouseReleaseEvent(QMouseEvent *e) override;

private:
    QTimer *_timer;
    int _counter;
};

#endif // TIMERBTN_H

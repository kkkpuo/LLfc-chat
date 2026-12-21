#include "timerbtn.h"
#include <QMouseEvent>
#include <QDebug>

TimerBtn::TimerBtn(QWidget *parent) : QPushButton(parent), _counter(10)
{
    _timer = new QTimer(this);

    connect(_timer, &QTimer::timeout, this, [this]() {
        _counter--;
        if (_counter <= 0) {
            _timer->stop();
            _counter = 10;
            this->setText(tr("获取"));
            this->setEnabled(true);
            return;
        }
        this->setText(QString::number(_counter));
    });
}

TimerBtn::~TimerBtn()
{
    _timer->stop();
}

void TimerBtn::mouseReleaseEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton) {
        // 先禁用自己：QAbstractButton 收到 EnabledChange 会把按下态清掉，
        // 所以下面基类的 mouseReleaseEvent 不会再触发一次 clicked，
        // 这里手动 emit clicked() 正好一次。
        this->setEnabled(false);
        this->setText(QString::number(_counter));
        _timer->start(1000);
        emit clicked();
    }
    // 调用基类保证正常的点击处理
    QPushButton::mouseReleaseEvent(e);
}

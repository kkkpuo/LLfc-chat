#include "clickedlabel.h"
#include <QMouseEvent>
#include <QEnterEvent>
#include <QDebug>

ClickedLabel::ClickedLabel(QWidget *parent)
    : QLabel(parent)
    , _curstate(ClickLbState::Normal)
{
}

// 处理鼠标点击事件：Normal <-> Selected 来回切换
void ClickedLabel::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        if (_curstate == ClickLbState::Normal) {
            _curstate = ClickLbState::Selected;
            setProperty("state", _selected_hover);
            repolish(this);
            update();
        } else {
            _curstate = ClickLbState::Normal;
            setProperty("state", _normal_hover);
            repolish(this);
            update();
        }
        emit clicked();
    }
    QLabel::mousePressEvent(event);
}

// 鼠标悬停进入
void ClickedLabel::enterEvent(QEnterEvent *event)
{
    if (_curstate == ClickLbState::Normal) {
        setProperty("state", _normal_hover);
    } else {
        setProperty("state", _selected_hover);
    }
    repolish(this);
    update();
    QLabel::enterEvent(event);
}

// 鼠标悬停离开
void ClickedLabel::leaveEvent(QEvent *event)
{
    if (_curstate == ClickLbState::Normal) {
        setProperty("state", _normal);
    } else {
        setProperty("state", _selected);
    }
    repolish(this);
    update();
    QLabel::leaveEvent(event);
}

void ClickedLabel::SetState(QString normal, QString hover, QString press,
                            QString select, QString select_hover, QString select_press)
{
    _normal = normal;
    _normal_hover = hover;
    _normal_press = press;

    _selected = select;
    _selected_hover = select_hover;
    _selected_press = select_press;

    setProperty("state", normal);
    repolish(this);
}

ClickLbState ClickedLabel::GetCurState()
{
    return _curstate;
}

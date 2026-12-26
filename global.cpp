#include"global.h"
std::function<void(QWidget*)> repolish =[](QWidget *w){
    w->style()->unpolish(w);
    w->style()->polish(w);
};

QString gate_url_prefix = "";


QString xorString(QString input)
{
    int length = input.length() % 255;
    for (int i = 0; i < input.length(); ++i) {
        input[i] = QChar(static_cast<ushort>(input[i].unicode() ^ static_cast<ushort>(length)));
    }
    return input;
}

#pragma once

#include <basewidgets/Inputs/LineEdit.h>
#include <QKeyEvent>

namespace basewidgets {

// 仅供已自行处理 returnPressed 的复合控件使用。保留输入法、补全及校验器处理，
// 不让同一按键继续激活宿主 QDialog 的默认按钮。
class SubmitLineEdit : public LineEdit {
public:
    explicit SubmitLineEdit(QWidget* parent) : LineEdit(parent) {}

protected:
    void keyPressEvent(QKeyEvent* event) override
    {
        LineEdit::keyPressEvent(event);
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
            event->accept();
    }
};

} // namespace basewidgets

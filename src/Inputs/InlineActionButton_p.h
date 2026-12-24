#pragma once

#include <basewidgets/Inputs/PushButton.h>
#include <QKeyEvent>

namespace basewidgets {

// 复合控件内部的独立动作。保留按钮的键盘操作，不接管宿主对话框的默认动作。
class InlineActionButton : public PushButton {
public:
    explicit InlineActionButton(QWidget* parent) : PushButton(parent) { setAutoDefault(false); }
    InlineActionButton(const QString& text, QWidget* parent) : InlineActionButton(parent) { setText(text); }

protected:
    void keyPressEvent(QKeyEvent* event) override
    {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
            event->accept();
            if (!event->isAutoRepeat()) click();
            return;
        }
        PushButton::keyPressEvent(event);
    }
};

} // namespace basewidgets

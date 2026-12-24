#pragma once
#include <basewidgets/Inputs/PushButton.h>

namespace basewidgets {
/** 独立文字操作。默认不接管宿主对话框的默认按钮，Enter、Space 和鼠标沿用 clicked(bool)。
 * 支持 Qt 助记键，字面 & 请写成 &&。只负责交互，不主动打开链接。GUI 线程使用。 */
class ACSS_UI_EXPORT TextActionButton : public PushButton {
    Q_OBJECT
public:
    explicit TextActionButton(QWidget* parent=nullptr);
    TextActionButton(const QString& text, QWidget* parent=nullptr);
    QSize minimumSizeHint() const override;
protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
};
}

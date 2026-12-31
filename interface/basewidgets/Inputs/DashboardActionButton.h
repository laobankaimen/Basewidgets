#pragma once
#include <basewidgets/Inputs/ToolButton.h>

namespace basewidgets {
// Text-only cut-corner action. Icon and menu actions use ToolButton's native layout.
class ACSS_UI_EXPORT DashboardActionButton : public ToolButton {
    Q_OBJECT
public:
    explicit DashboardActionButton(QWidget* parent=nullptr);
    QSize sizeHint() const override;
protected:
    void paintEvent(QPaintEvent*) override;
};
}

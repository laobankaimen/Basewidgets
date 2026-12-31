#pragma once
#include <basewidgets/Core/CustomTitleBar.h>

namespace basewidgets {
// Standalone main-window title bar. Use applyTo for windows with an existing title bar.
class ACSS_UI_EXPORT DashboardTitleBar : public CustomTitleBar {
    Q_OBJECT
public:
    explicit DashboardTitleBar(QWidget* parent=nullptr);
    // Changes presentation only. Existing actions, window binding and identity remain intact.
    static void applyTo(CustomTitleBar& bar);
};
}

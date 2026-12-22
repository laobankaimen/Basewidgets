#pragma once
#include <basewidgets/Core/ScreenWindow.h>
#include "DemoOptions.h"
class QApplication;
namespace widgets_demo {
class DemoMainWindow : public basewidgets::ScreenWindow {
protected:
    void closeEvent(QCloseEvent* event) override;
};
DemoMainWindow* createDemoWindow(QApplication& app, const DemoOptions& options);
}

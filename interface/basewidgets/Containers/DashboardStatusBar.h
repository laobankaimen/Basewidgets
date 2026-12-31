#pragma once
#include <basewidgets/Containers/StatusBar.h>


namespace basewidgets {
class DashboardUsage;
// The caller supplies utilization. A negative value hides the metric.
class ACSS_UI_EXPORT DashboardStatusBar : public StatusBar {
    Q_OBJECT
public:
    explicit DashboardStatusBar(QWidget* parent=nullptr);
    void setUtilization(const QString& label,int percent);
protected:
    void paintEvent(QPaintEvent*) override;
private:
    DashboardUsage* m_metric;
};
}

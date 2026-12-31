#pragma once
#include <basewidgets/QtAdvancedUIExport.h>
#include <QWidget>
class QLabel;
class QProgressBar;
namespace basewidgets {
// Compact label, utilization bar and percentage. No sampling or timers.
class ACSS_UI_EXPORT DashboardUsage : public QWidget {
    Q_OBJECT
public:
    explicit DashboardUsage(QWidget* parent=nullptr);
    // Values outside 0..100 are rejected without changing the displayed metric.
    bool setUsage(const QString& label,int percent);
private:
    QLabel* m_label;
    QLabel* m_value;
    QProgressBar* m_bar;
};
}

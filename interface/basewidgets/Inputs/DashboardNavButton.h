#pragma once
#include <basewidgets/QtAdvancedUIExport.h>
#include <QAbstractButton>

namespace basewidgets {
// Use a QButtonGroup for exclusive selection. Group expansion is independent of selection.
class ACSS_UI_EXPORT DashboardNavButton : public QAbstractButton {
    Q_OBJECT
public:
    enum class Kind { Entry, Group, Child };
    Q_ENUM(Kind)
    explicit DashboardNavButton(QWidget* parent=nullptr);
    void setKind(Kind kind);
    Kind kind() const { return m_kind; }
    void setExpanded(bool expanded);
    bool isExpanded() const { return m_expanded; }
    QSize sizeHint() const override;
signals:
    void expandedChanged(bool expanded);
protected:
    void nextCheckState() override;
    void paintEvent(QPaintEvent*) override;
private:
    Kind m_kind=Kind::Entry;
    bool m_expanded=false;
};

// Checked means collapsed. Connect toggled(bool) to the sidebar's visibility handler.
class ACSS_UI_EXPORT DashboardSidebarHandle : public QAbstractButton {
    Q_OBJECT
public:
    explicit DashboardSidebarHandle(QWidget* parent=nullptr);
    QSize sizeHint() const override;
protected:
    void paintEvent(QPaintEvent*) override;
};
}

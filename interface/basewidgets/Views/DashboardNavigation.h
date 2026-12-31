#pragma once
#include <basewidgets/Views/NavigationList.h>

namespace basewidgets {
// Build once, in display order. A section groups its entries until the next section.
class ACSS_UI_EXPORT DashboardNavigation : public NavigationList {
    Q_OBJECT
public:
    explicit DashboardNavigation(QWidget* parent=nullptr);
    void addSection(const QString& title,const QIcon& icon={});
    void addEntry(const QString& title,int id,const QIcon& icon={});
    void selectEntry(int id);
    // Opt in to a collapsible sidebar with a design width managed by this widget.
    void setSidebarWidth(int designWidth);
    void setCollapsed(bool collapsed);
    bool isCollapsed() const { return m_collapsed; }
protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
private:
    void layoutSidebar();
    QWidget* m_handle=nullptr;
    int m_sidebarWidth=0;
    bool m_collapsed=false;
    void expandSection(int header,bool expand);
};
}

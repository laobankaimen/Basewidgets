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
protected:
    void keyPressEvent(QKeyEvent*) override;
private:
    void expandSection(int header,bool expand);
};
}

#pragma once
#include <basewidgets/Core/StyledWidget.h>
namespace basewidgets { class TabWidget; }
namespace widgets_demo {
/** 带有二级页签的顶层示例页；只负责组合现有页面，不改变页面内部行为。 */
class CompositePage : public basewidgets::StyledWidget {
    Q_OBJECT
public:
    explicit CompositePage(QWidget* parent = nullptr);
    void addPage(QWidget* page, const QString& title);
    basewidgets::TabWidget* tabWidget() const { return m_tabs; }
    int currentIndex() const;
    void setCurrentIndex(int index);
signals:
    void currentPageChanged(int index);
private:
    basewidgets::TabWidget* m_tabs = nullptr;
};
}

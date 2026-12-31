#include "DemoCatalog.h"
#include "DemoWindow.h"
#include <basewidgets/Core/PopupPlacement.h>
#include "pages/CompositePage.h"
#include <basewidgets/Containers/TabWidget.h>
#include <basewidgets/Core/CustomTitleBar.h>
#include <basewidgets/Containers/DashboardUsage.h>
#include <basewidgets/Inputs/DashboardNavButton.h>
#include <basewidgets/Views/DashboardNavigation.h>
#include <QAction>
#include <QRubberBand>
#include <QStatusBar>
#include <QToolButton>
#include <QScrollArea>
#include <QPointer>
#include <QTimer>
#include <QDialog>
#include <QListWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <algorithm>
namespace widgets_demo {
const QVector<CatalogEntry>& demoCatalog() {
    static const QVector<CatalogEntry> entries={
        {"TextActionButton","文字操作",{},{DemoPage::Basic,DemoPage::InputsSub,"DemoTextAction"}},
        {"ValidationSummary","错误摘要",{"表单校验"},{DemoPage::Basic,DemoPage::InputsSub,"DemoFieldValidate"}},
        {"ResultState","结果状态",{"加载失败"},{DemoPage::Common,DemoPage::CommonWidgetsSub,"DemoResultState"}},
        {"LoginDialog","登录",{"验证码"},{DemoPage::Common,DemoPage::CommonWidgetsSub,"CommonDemoLoginOpen"}},
        {"Toast","轻提示",{},{DemoPage::Common,DemoPage::CommonWidgetsSub,"CommonDemoToastSuccess"}},
        {"SearchableComboBox","测站",{},{DemoPage::Basic,DemoPage::InputsSub,"DemoStationCombo"}},
        {"RangeSlider","范围",{},{DemoPage::Basic,DemoPage::InputsSub,"DemoRangeSlider"}},
        {"MultiSelectComboBox","多选",{},{DemoPage::Basic,DemoPage::InputsSub,"DemoMultiSelect"}},
        {"SearchEdit","搜索框",{},{DemoPage::Common,DemoPage::ViewsSub,"CommonDemoSearch"}},
        {"TableView","基础表格",{},{DemoPage::Common,DemoPage::ViewsSub,"CommonDemoTable"}},
        {"TreeTable","树表",{},{DemoPage::Common,DemoPage::ViewsSub,"CommonDemoTree"}},
        {"AdvancedTable","高级表格",{},{DemoPage::Common,DemoPage::AdvancedTableSub,"RecordingAdvancedTable"}},
        {"DashboardTitleBar","顶部标题栏",{"桌面框架"},DemoLocation::inWindow(WindowPart::Title)},
        {"DashboardActionButton","切角按钮",{"组件目录","算法启动"},DemoLocation::inWindow(WindowPart::Action)},
        {"DashboardNavigation","分组导航",{"侧栏"},DemoLocation::inWindow(WindowPart::Navigation)},
        {"DashboardNavButton","导航按钮",{"选中项"},DemoLocation::inWindow(WindowPart::Entry)},
        {"DashboardSidebarHandle","侧栏收放把手",{"折叠按钮"},DemoLocation::inWindow(WindowPart::Handle)},
        {"DashboardStatusBar","底部状态栏",{"状态条"},DemoLocation::inWindow(WindowPart::Status)},
        {"DashboardUsage","资源用量",{"内存"},DemoLocation::inWindow(WindowPart::Usage)},
        {"MetricCard","指标卡",{},{DemoPage::Dashboard,-1,"OverviewMetric"}},
        {"ShareRow","占比进度行",{},{DemoPage::Dashboard,-1,"DashboardShares"}},
        {"ActionSummary","任务摘要",{},{DemoPage::Dashboard,-1,"DashboardTasks"}},
        {"DistributionRing","分段环图",{"存储状态"},{DemoPage::Storage,-1,"RealtimeDistribution"}},
        {"FilterBar","筛选栏",{},{DemoPage::Users,-1,"AccountFilters"}},
        {"TableCellFactory","单元格控件",{"用户管理"},{DemoPage::Users,-1,"AccountTable"}},
        {"Pagination","分页",{},{DemoPage::Common,DemoPage::AdvancedTableSub,"AdvancedTablePagination"}}
    };
    return entries;
}
QVector<CatalogEntry> findComponents(const QString& query) {
    const QString text=query.trimmed();
    QVector<QPair<int,CatalogEntry>> matches;
    if(text.isEmpty())return {};
    for(const auto& entry:demoCatalog()) {
        QStringList words=entry.aliases; words<<entry.id<<entry.title;
        int rank=3;
        for(const auto& word:words) {
            if(word.compare(text,Qt::CaseInsensitive)==0)rank=0;
            else if(word.startsWith(text,Qt::CaseInsensitive))rank=qMin(rank,1);
            else if(word.contains(text,Qt::CaseInsensitive))rank=qMin(rank,2);
        }
        if(rank<3)matches.append({rank,entry});
    }
    std::stable_sort(matches.begin(),matches.end(),[](const QPair<int,CatalogEntry>& a,const QPair<int,CatalogEntry>& b){return a.first<b.first;});
    QVector<CatalogEntry> result; for(const auto& match:matches)result.append(match.second);
    return result;
}
// 窗口部件常驻页面栈之外，定位时保留当前页及其筛选状态。
static QWidget* windowTarget(DemoMainWindow& window,WindowPart part) {
    auto* toggle=window.findChild<QAction*>("WorkspaceSidebarToggle");
    auto* nav=window.findChild<basewidgets::DashboardNavigation*>("DemoSidebarNavigation");
    switch(part) {
    case WindowPart::Title: return window.titleBar();
    case WindowPart::Action:
        for(auto* button:window.titleBar()->findChildren<QToolButton*>())
            if(button->isVisible() && button->defaultAction()==toggle) return button;
        return window.titleBar(); // 窄窗口的命令可能收在更多菜单中
    case WindowPart::Status: return window.statusBar();
    case WindowPart::Usage:
        return window.statusBar()?window.statusBar()->findChild<basewidgets::DashboardUsage*>():nullptr;
    case WindowPart::Navigation:
    case WindowPart::Entry:
    case WindowPart::Handle:
        if(!toggle || !nav) return nullptr;
        toggle->setChecked(true);
        if(part==WindowPart::Handle) return nav->findChild<basewidgets::DashboardSidebarHandle*>();
        nav->setCollapsed(false);
        if(part==WindowPart::Entry) {
            auto* tabs=window.findChild<basewidgets::TabWidget*>("WorkspaceTabs");
            if(!tabs) return nullptr;
            nav->selectEntry(tabs->currentIndex());
        }
        return nav;
    case WindowPart::None: return nullptr;
    }
    return nullptr;
}

bool navigateTo(DemoMainWindow& window,const DemoLocation& target) {
    const int generation=window.property("catalogNavigationGeneration").toInt()+1;
    if(target.part!=WindowPart::None) {
        QPointer<QWidget> widget=windowTarget(window,target.part);
        if(!widget) return false;
        window.setProperty("catalogNavigationGeneration",generation);
        // 等待侧栏展开并重新布局后再标出实际区域。
        QTimer::singleShot(0,&window,[&window,widget,generation,part=target.part] {
            if(!widget || !widget->isVisible() || generation!=window.property("catalogNavigationGeneration").toInt()) return;
            if(widget->focusPolicy()!=Qt::NoFocus) widget->setFocus(Qt::ShortcutFocusReason);
            QRect bounds=widget->rect();
            if(part==WindowPart::Entry) {
                auto* nav=qobject_cast<basewidgets::DashboardNavigation*>(widget.data());
                nav->scrollToItem(nav->currentItem());
                bounds=nav->visualItemRect(nav->currentItem()).translated(nav->viewport()->pos());
            }
            auto* marker=new QRubberBand(QRubberBand::Rectangle,widget);
            marker->setGeometry(bounds);
            marker->show();
            QTimer::singleShot(1000,marker,&QObject::deleteLater);
        });
        return true;
    }
    auto* tabs=window.findChild<basewidgets::TabWidget*>("WorkspaceTabs");
    if(!tabs || target.top<0 || target.top>=tabs->count())return false;
    QWidget* page=tabs->widget(target.top);
    auto* composite=qobject_cast<CompositePage*>(page);
    if(target.sub>=0) {
        if(!composite || target.sub>=composite->tabWidget()->count())return false;
        page=composite->tabWidget()->widget(target.sub);
    } else if(target.sub!=-1 || composite)return false;
    const auto matches=page->findChildren<QWidget*>(target.objectName);
    if(target.objectName.isEmpty() || matches.size()!=1)return false;
    QPointer<QWidget> focus=matches.first();
    if(!focus->isVisibleTo(page) && target.objectName=="AdvancedTablePagination") {
        focus=page->findChild<QWidget*>("DemoTableMode");
        if(!focus)return false;
        focus->setToolTip(QObject::tr("选择分页模式以查看分页组件"));
    }
    tabs->setCurrentIndex(target.top);
    if(composite)composite->setCurrentIndex(target.sub);
    window.setProperty("catalogNavigationGeneration",generation);
    QPointer<QWidget> expected=page;
    QTimer::singleShot(0,&window,[&window,tabs,composite,target,focus,expected,generation] {
        if(!focus || !expected || generation!=window.property("catalogNavigationGeneration").toInt()
            || tabs->currentIndex()!=target.top || (composite && composite->currentIndex()!=target.sub))return;
        for(auto* parent=focus->parentWidget();parent;parent=parent->parentWidget()) {
            if(auto* scroll=qobject_cast<QScrollArea*>(parent))scroll->ensureWidgetVisible(focus);
        }
        if(focus->isVisible() && focus->focusPolicy()!=Qt::NoFocus)focus->setFocus(Qt::ShortcutFocusReason);
    });
    return true;
}
void installCatalogSearch(DemoMainWindow& window) {
    auto* dialog=new QDialog(&window,Qt::Popup);
    dialog->setObjectName("DemoCatalogResults");
    auto* layout=new QVBoxLayout(dialog);
    auto* status=new QLabel(dialog); status->setTextFormat(Qt::PlainText); layout->addWidget(status);
    auto* list=new QListWidget(dialog); list->setAccessibleName(QObject::tr("组件搜索结果")); layout->addWidget(list);
    auto* title=window.titleBar();
    QObject::connect(title,&basewidgets::CustomTitleBar::searchTextChanged,dialog,[dialog,list](const QString& text){if(text.trimmed().isEmpty()){dialog->hide();list->clear();}});
    QObject::connect(title,&basewidgets::CustomTitleBar::searchSubmitted,dialog,[&window,dialog,list,status](const QString& query) {
        QTimer::singleShot(0,dialog,[&window,dialog,list,status,query] {
            if(query!=window.titleBar()->searchText())return;
            const auto matches=findComponents(query); list->clear();
            if(query.trimmed().isEmpty()){dialog->hide();return;}
            if(matches.size()==1){dialog->hide();navigateTo(window,matches.first().target);return;}
            for(const auto& entry:matches){auto* item=new QListWidgetItem(entry.title+" · "+entry.id,list);item->setData(Qt::UserRole,entry.id);}
            status->setText(matches.isEmpty()?QObject::tr("未找到组件"):QObject::tr("选择组件后按 Enter"));
            basewidgets::PopupPlacement::attach(dialog, window.titleBar(), {{360, 280}, Qt::AlignHCenter, 8});
            dialog->show();
            if(list->count())list->setCurrentRow(0);list->setFocus();
        });
    });
    QObject::connect(list,&QListWidget::itemActivated,dialog,[&window,dialog](QListWidgetItem* item){
        const QString id=item->data(Qt::UserRole).toString(); dialog->hide();
        for(const auto& entry:demoCatalog())if(entry.id==id){navigateTo(window,entry.target);break;}
    });
}
}

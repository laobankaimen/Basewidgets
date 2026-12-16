#pragma once
#include <basewidgets/Core/StyledWidget.h>

/** 数据视图示例：搜索、导航、列表、基础表格与树形汇总。
 * 与“常用组件”页分开，两页各自只有一个外层滚动区。
 */
class CommonViewsPage : public basewidgets::StyledWidget
{
    Q_OBJECT
public:
    explicit CommonViewsPage(QWidget* parent = nullptr);
};

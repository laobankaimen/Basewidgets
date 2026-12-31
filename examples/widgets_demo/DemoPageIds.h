#pragma once
// widgets_demo 页面顺序的单一入口。main.cpp 按相同顺序创建页面，导航与检查复用这些 ID。
namespace DemoPage {
// 顶层页面（左侧导航）。
enum Index { Dashboard, Basic, Dialogs, Common, Monitoring, Domain, Storage, Users, Count };
// 业务入口兼容别名：子页面通过 CompositePage 的二级页签选择。
enum Entry {
    Inputs = Basic,
    Text = Basic,
    Records = Common,
    Gauges = Monitoring,
    Acoustic = Domain,
    Direction = Domain,
};
// CompositePage 内部的二级页签顺序。
enum SubPage {
    InputsSub = 0,
    TextSub = 1,
    CommonWidgetsSub = 0,
    ViewsSub = 1,
    AdvancedTableSub = 2,
    GaugesSub = 0,
    DataManagementSub = 1,
    AcousticSub = 0,
    DirectionSub = 1,
};
}

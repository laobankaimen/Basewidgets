#pragma once
#include <QMenu>
#include <QPointer>
#include <QSet>

namespace basewidgets {
// Scope transient menu state to the column picker, keeping AdvancedTable's layout stable.
class TableColumnMenu final : public QMenu {
public:
    using QMenu::QMenu;
    QPointer<QMenu> contextMenu;
    QSet<int> userHiddenColumns;
};
}

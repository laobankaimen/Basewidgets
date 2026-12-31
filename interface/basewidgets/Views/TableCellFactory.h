#pragma once
#include <basewidgets/QtAdvancedUIExport.h>
#include <QPersistentModelIndex>
#include <functional>
class QTableView;
class QWidget;

namespace basewidgets {
// Install after assigning the model. Intended for small paged views.
class ACSS_UI_EXPORT TableCellFactory {
public:
    using Create = std::function<QWidget*(const QPersistentModelIndex&)>;
    static void install(QTableView* view, int column, Create create);
};
}

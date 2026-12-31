#include <QStyledItemDelegate>
#include <basewidgets/Views/TableCellFactory.h>
#include <QTableView>
#include <QTimer>

namespace basewidgets {
namespace {
class CellBackground : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
protected:
    void initStyleOption(QStyleOptionViewItem* opt,const QModelIndex& index) const override
    {
        QStyledItemDelegate::initStyleOption(opt,index);
        opt->text.clear();
        opt->icon=QIcon();
    }
};
}
void TableCellFactory::install(QTableView* view,int column,Create create)
{
    if(!view || !view->model() || column<0 || !create) return;
    view->setItemDelegateForColumn(column,new CellBackground(view));
    auto* model=view->model();
    auto* refresh=new QTimer(view);
    refresh->setSingleShot(true);
    auto rebuild=[view,model,column,create] {
        if(view->model()!=model || column>=model->columnCount()) return;
        for(int i=0;i<model->rowCount();++i) {
            const auto index=model->index(i,column);
            view->setIndexWidget(index,create(index));
        }
    };
    QObject::connect(refresh,&QTimer::timeout,view,rebuild);
    auto schedule=[refresh] { refresh->start(0); };
    QObject::connect(model,&QAbstractItemModel::modelReset,refresh,schedule);
    QObject::connect(model,&QAbstractItemModel::layoutChanged,refresh,schedule);
    QObject::connect(model,&QAbstractItemModel::rowsInserted,refresh,schedule);
    QObject::connect(model,&QAbstractItemModel::rowsRemoved,refresh,schedule);
    QObject::connect(model,&QAbstractItemModel::dataChanged,refresh,
        [schedule,column](const QModelIndex& a,const QModelIndex& b) {
            if(a.column()<=column && b.column()>=column) schedule();
        });
    rebuild();
}
}

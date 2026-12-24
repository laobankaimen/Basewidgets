#pragma once
#include <QCoreApplication>
#include <QFileSystemModel>
namespace basewidgets {
class PickerFileModel : public QFileSystemModel {
public:
    using QFileSystemModel::QFileSystemModel;
    QVariant headerData(int section,Qt::Orientation orientation,int role) const override {
        if(orientation==Qt::Horizontal && role==Qt::DisplayRole) {
            switch(section) { case 0:return QCoreApplication::translate("QFileSystemModel","名称"); case 1:return QCoreApplication::translate("QFileSystemModel","大小"); case 2:return QCoreApplication::translate("QFileSystemModel","类型"); case 3:return QCoreApplication::translate("QFileSystemModel","修改时间"); }
        }
        return QFileSystemModel::headerData(section,orientation,role);
    }
};

inline QStringList parseNameFilter(const QString& filter)
{
    // Format: "Images (*.png *.jpg)" or "*.txt"
    QString f = filter;
    int l = f.indexOf('(');
    int r = f.indexOf(')');
    if (l >= 0 && r > l) f = f.mid(l + 1, r - l - 1);
    f = f.replace(';', ' ');
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    QStringList tokens = f.split(' ', Qt::SkipEmptyParts);
#else
    QStringList tokens = f.split(' ', QString::SkipEmptyParts);
#endif
    for (QString& t : tokens) t = t.trimmed();
    return tokens;
}

}

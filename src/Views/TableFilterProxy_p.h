#pragma once
#include <QSortFilterProxyModel>
#include <QRegularExpression>
#include <QRegExp>
namespace basewidgets {
// Preserve PCRE semantics on Qt 5.11, before QSortFilterProxyModel gained
// setFilterRegularExpression. Legacy QRegExp callers still use Qt's own path.
class TableFilterProxy : public QSortFilterProxyModel {
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
    void setExpression(const QRegularExpression& expression) {
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
        setFilterRegularExpression(expression);
#else
        m_expression=expression; m_regular=true;
        m_legacySnapshot=QRegExp(expression.pattern(),expression.patternOptions().testFlag(QRegularExpression::CaseInsensitiveOption)?Qt::CaseInsensitive:Qt::CaseSensitive);
        setFilterRegExp(m_legacySnapshot); invalidateFilter();
#endif
    }
    void useLegacyFilter() { m_regular=false; invalidateFilter(); }
protected:
    bool filterAcceptsRow(int row,const QModelIndex& parent) const override {
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
        return QSortFilterProxyModel::filterAcceptsRow(row,parent);
#else
        // Honor clients using the exposed proxy's fixed-string/legacy setter.
        if(!m_regular || filterRegExp()!=m_legacySnapshot)return QSortFilterProxyModel::filterAcceptsRow(row,parent);
        if(m_expression.pattern().isEmpty())return true;
        const int column=filterKeyColumn();
        const int begin=column<0?0:column, end=column<0?sourceModel()->columnCount(parent):column+1;
        for(int c=begin;c<end;++c)
            if(m_expression.match(sourceModel()->index(row,c,parent).data(filterRole()).toString()).hasMatch())return true;
        return false;
#endif
    }
private:
#if QT_VERSION < QT_VERSION_CHECK(5, 12, 0)
    QRegExp m_legacySnapshot;
#endif
    QRegularExpression m_expression;
    bool m_regular=false;
};

}

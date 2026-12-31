// Private UI helpers: checkboxes live in the row header, so business column numbers,
// delegates, sorting, source CheckStateRole and CSV contents remain unchanged.
#pragma once
#include <QCoreApplication>
#include <basewidgets/Views/TableView.h>
#include <basewidgets/Inputs/CheckBox.h>
#include <QHeaderView>
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QStyleOptionHeader>
#include <QStyleOptionButton>
#include <functional>
namespace basewidgets {
class CheckedRowsHeader : public QHeaderView {
public:
    explicit CheckedRowsHeader(QWidget* parent) : QHeaderView(Qt::Vertical,parent)
    {
        setSectionsClickable(true);
        setToolTip(QCoreApplication::translate("QHeaderView","勾选记录；勾选跨页保留。也可聚焦单元格后按 Ctrl+Space。"));
    }
    bool checksVisible=true;
    std::function<bool(int)> isChecked;
    std::function<bool(int)> isCheckable;
    std::function<void(int)> toggle;
    int checkWidth() const { return style()->pixelMetric(QStyle::PM_IndicatorWidth,nullptr,this)+12; }
    QSize sizeHint() const override {
        auto size=QHeaderView::sizeHint(); if(checksVisible)size.rwidth()+=checkWidth(); return size;
    }
protected:
    void paintSection(QPainter* painter,const QRect& rectangle,int row) const override
    {
        if(!checksVisible) { QHeaderView::paintSection(painter,rectangle,row); return; }
        painter->save();
        // Paint the native row label separately, preserving pin arrows and native states.
        QRect label=rectangle;
        if (layoutDirection()==Qt::RightToLeft) label.setRight(label.right()-checkWidth());
        else label.setLeft(label.left()+checkWidth());
        QStyleOptionHeader background; initStyleOption(&background); background.rect=rectangle; background.text.clear();
        painter->save();
        style()->drawControl(QStyle::CE_Header,&background,painter,this);
        painter->restore();
        painter->save();
        QHeaderView::paintSection(painter,label,row);
        painter->restore(); // QHeaderView narrows the clip to its label rectangle.
        QStyleOptionButton option; option.initFrom(this);
        const bool enabled=isEnabled() && isCheckable && isCheckable(row);
        option.state.setFlag(QStyle::State_Enabled,enabled);
        option.state &= ~(QStyle::State_On|QStyle::State_Off|QStyle::State_NoChange|QStyle::State_HasFocus);
        option.state |= isChecked && isChecked(row)?QStyle::State_On:QStyle::State_Off;
        const int w=style()->pixelMetric(QStyle::PM_IndicatorWidth,&option,this);
        const int h=style()->pixelMetric(QStyle::PM_IndicatorHeight,&option,this);
        const QRect indicator(rectangle.left()+6,rectangle.center().y()-h/2,w,h);
        option.rect=QStyle::visualRect(layoutDirection(),rectangle,indicator);
        style()->drawPrimitive(QStyle::PE_IndicatorCheckBox,&option,painter,this);
        painter->restore();
    }
    void mousePressEvent(QMouseEvent* event) override
    {
        const int row=logicalIndexAt(event->pos());
        if(checksVisible && event->button()==Qt::LeftButton && checkArea().contains(event->pos()) && row>=0) {
            m_pressed=row; m_pressedIndex=model()->index(row,0); event->accept(); return;
        }
        QHeaderView::mousePressEvent(event);
    }
    void mouseReleaseEvent(QMouseEvent* event) override
    {
        if(m_pressed>=0) {
            const int pressed=m_pressed; m_pressed=-1;
            const bool sameRecord=m_pressedIndex.isValid() && m_pressedIndex.row()==pressed;
            m_pressedIndex=QPersistentModelIndex();
            if(sameRecord && checksVisible && event->button()==Qt::LeftButton && checkArea().contains(event->pos())
               && logicalIndexAt(event->pos())==pressed && isCheckable && isCheckable(pressed) && toggle)toggle(pressed);
            event->accept(); return;
        }
        QHeaderView::mouseReleaseEvent(event);
    }
private:
    QRect checkArea() const {
        return QStyle::visualRect(layoutDirection(),viewport()->rect(),QRect(0,0,checkWidth(),viewport()->height()));
    }
    int m_pressed=-1;
    QPersistentModelIndex m_pressedIndex;
};
class RowCheckTableView : public TableView {
public:
    explicit RowCheckTableView(QWidget* parent) : TableView(parent)
    {
        rowChecks=new CheckedRowsHeader(this); setVerticalHeader(rowChecks);
        allCheck=new CheckBox(this); allCheck->setObjectName("AdvancedTableCheckAll");
        allCheck->setAccessibleName(basewidgets::TableView::tr("勾选当前页全部记录"));
        allCheck->setToolTip(basewidgets::TableView::tr("全选 / 取消当前页；其他页面的勾选保留"));
        allCheck->setFocusPolicy(Qt::StrongFocus);
        setCornerButtonEnabled(false);
    }
    bool setStretchColumn(int column);
    int stretchColumn() const { return m_stretchColumn; }
    void fitColumns(bool measure=true);
    CheckedRowsHeader* rowChecks=nullptr;
    CheckBox* allCheck=nullptr;
    void setChecksVisible(bool visible) {
        rowChecks->checksVisible=visible; setCornerButtonEnabled(!visible);
        rowChecks->updateGeometry(); rowChecks->viewport()->update(); updateGeometries();
    }
    void refreshChecks() { rowChecks->viewport()->update(); updateGeometries(); }
protected:
    void resizeEvent(QResizeEvent* event) override {
        TableView::resizeEvent(event);
        fitColumns(false);
    }
    void updateGeometries() override {
        TableView::updateGeometries();
        if(!allCheck || !rowChecks)return;
        allCheck->setVisible(rowChecks->checksVisible && !verticalHeader()->isHidden() && !horizontalHeader()->isHidden());
        const QSize size=allCheck->sizeHint();
        const QRect header=verticalHeader()->geometry();
        const int x=layoutDirection()==Qt::RightToLeft ? header.right()-size.width()-5 : header.left()+6;
        allCheck->setGeometry(x,
            horizontalHeader()->geometry().top()+(horizontalHeader()->height()-size.height())/2,size.width(),size.height());
        allCheck->raise();
    }
    void keyPressEvent(QKeyEvent* event) override {
        if(rowChecks->checksVisible && event->key()==Qt::Key_Space && event->modifiers()==Qt::ControlModifier) {
            if(!event->isAutoRepeat() && currentIndex().isValid() && rowChecks->isCheckable
               && rowChecks->isCheckable(currentIndex().row()) && rowChecks->toggle)rowChecks->toggle(currentIndex().row());
            event->accept(); return;
        }
        const bool activate=(event->key()==Qt::Key_Return || event->key()==Qt::Key_Enter)
            && currentIndex().isValid() && (currentIndex().flags() & Qt::ItemIsEnabled);
        TableView::keyPressEvent(event);
        if (activate) event->accept();
    }
private:
    struct ColumnWidth { int measured=0, applied=0; };
    QVector<ColumnWidth> m_widths;
    int m_stretchColumn=-1;
    QHeaderView::ResizeMode m_previousMode=QHeaderView::Interactive;
    bool m_fitting=false;
};
}

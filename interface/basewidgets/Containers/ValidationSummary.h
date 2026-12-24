#pragma once
#include <QWidget>
#include <basewidgets/QtAdvancedUIExport.h>
#include <QPointer>
#include <QVector>
class QVBoxLayout;
namespace basewidgets {
class FormField;
class TextActionButton;
/** 非拥有的字段错误摘要。仅展示 FormField 已有错误，不校验或修改输入。GUI 线程使用。 */
class ACSS_UI_EXPORT ValidationSummary : public QWidget {
    Q_OBJECT
public:
    explicit ValidationSummary(QWidget* parent=nullptr);
    /** 按传入顺序去重，忽略空指针。空错误集合自动收起。 */
    void setFields(const QList<FormField*>& fields);
    int errorCount() const { return m_count; }
signals:
    /** 仅用户激活错误时发出。可在直接连接的槽中切换页面，随后聚焦可见的有效编辑器。 */
    void fieldActivated(basewidgets::FormField* field);
protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
private:
    void refresh();
    struct Entry { QPointer<FormField> field; TextActionButton* button; };
    QVector<Entry> m_entries;
    QVBoxLayout* m_layout;
    int m_count=0;
};
}

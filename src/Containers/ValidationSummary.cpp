#include <basewidgets/Containers/ValidationSummary.h>
#include <basewidgets/Inputs/FormField.h>
#include <basewidgets/Inputs/TextActionButton.h>
#include <QEvent>
#include <QSet>
#include <QVBoxLayout>

namespace basewidgets {
ValidationSummary::ValidationSummary(QWidget* parent) : QWidget(parent),m_layout(new QVBoxLayout(this))
{
    m_layout->setContentsMargins(0,0,0,0);
    m_layout->setSpacing(2);
    hide();
}
void ValidationSummary::setFields(const QList<FormField*>& fields)
{
    QSet<FormField*> seen;
    QVector<Entry> next;
    for (auto* field:fields) {
        if (!field || seen.contains(field)) continue;
        seen.insert(field);
        TextActionButton* button=nullptr;
        for (const auto& entry:m_entries) if (entry.field==field) button=entry.button;
        if (!button) {
            button=new TextActionButton(this);
            field->installEventFilter(this);
            connect(field,&FormField::errorChanged,button,[this]{ refresh(); });
            connect(field,&FormField::labelChanged,button,[this]{ refresh(); });
            connect(field,&QObject::destroyed,button,[this,button] {
                // QWidget can emit destroyed before its QPointer is cleared.
                for (auto& entry:m_entries) if (entry.button==button) entry.field.clear();
                refresh();
            });
            connect(button,&QPushButton::clicked,this,[this,target=QPointer<FormField>(field)] {
                if (!target || !target->hasError() || !target->isEnabled()) return;
                const QPointer<FormField> active=target;
                emit fieldActivated(active);
                if (!active || !active->hasError()) return;
                auto* editor=active->field();
                if (editor && editor->isVisible() && editor->isEnabled()) editor->setFocus(Qt::OtherFocusReason);
            });
        }
        next.append({field,button});
        if (m_layout->indexOf(button)!=next.size()-1)
            m_layout->insertWidget(next.size()-1,button,0,Qt::AlignLeading);
    }
    for (const auto& entry:m_entries) {
        if (entry.field && seen.contains(entry.field)) continue;
        if (entry.field) {
            entry.field->removeEventFilter(this);
            disconnect(entry.field,nullptr,entry.button,nullptr);
        }
        m_layout->removeWidget(entry.button);
        entry.button->hide();
        entry.button->disconnect(this);
        entry.button->deleteLater();
    }
    m_entries=next;
    refresh();
}
bool ValidationSummary::eventFilter(QObject* watched,QEvent* event)
{
    if (event->type()==QEvent::EnabledChange) refresh();
    return QWidget::eventFilter(watched,event);
}
void ValidationSummary::refresh()
{
    m_count=0;
    for (const auto& entry:m_entries) {
        auto* field=entry.field.data();
        const bool active=field && field->hasError();
        entry.button->setVisible(active);
        if (!active) continue;
        entry.button->setEnabled(field->isEnabled());
        ++m_count;
        QString label=field->label();
        // Strip mnemonic markers while retaining literal ampersands.
        QString caption;
        for (int i=0;i<label.size();++i) {
            if (label[i]=='&') {
                if (i+1>=label.size() || label[i+1]!='&') continue;
                ++i;
            }
            caption+=label[i];
        }
        if (!caption.isEmpty()) caption+=QStringLiteral(" · ");
        caption+=field->error();
        entry.button->setAccessibleName(caption);
        entry.button->setToolTip(QStringLiteral("<qt>%1</qt>").arg(caption.toHtmlEscaped()));
        entry.button->setText(caption.simplified().replace("&","&&"));
    }
    if (parentWidget()) setVisible(m_count>0);
    else if (!m_count) hide();
}
}

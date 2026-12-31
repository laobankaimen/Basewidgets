#include <basewidgets/Containers/FilterBar.h>
#include <basewidgets/Containers/ResponsiveGridLayout.h>
#include <basewidgets/Core/UiLayout.h>
#include <QHBoxLayout>
#include <QLabel>

namespace basewidgets {
FilterBar::FilterBar(QWidget* parent) : StyledWidget(parent)
{
    m_fields=new ResponsiveGridLayout(this,{260,12},4);
    m_fields->setContentsMargins(0,0,0,0);
    m_buttons=new QWidget(this);
    m_actions=new QHBoxLayout(m_buttons);
    m_actions->setContentsMargins(0,0,0,0);
    UiLayout::bindSpacing(m_actions,12);
    m_fields->addWidget(m_buttons);
}

void FilterBar::addField(const QString& title,QWidget* editor)
{
    if(!editor || editor==this || editor->isAncestorOf(this) || editor==m_buttons || (editor->parentWidget()!=this && isAncestorOf(editor))) return;
    auto* host=new QWidget(this);
    auto* row=new QHBoxLayout(host);
    row->setContentsMargins(0,0,0,0);
    auto* label=new QLabel(title);
    label->setTextFormat(Qt::PlainText);
    label->setBuddy(editor);
    row->addWidget(label);
    row->addWidget(editor,1);
    if(editor->accessibleName().isEmpty()) editor->setAccessibleName(title);
    m_fields->removeWidget(m_buttons);
    m_fields->addWidget(host);
    m_fields->addWidget(m_buttons);
}
}

#include "CompositePage.h"
#include <basewidgets/Containers/TabWidget.h>
#include <QTabBar>
#include <QVBoxLayout>

namespace widgets_demo {
CompositePage::CompositePage(QWidget* parent) : StyledWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    m_tabs = new basewidgets::TabWidget(this);
    m_tabs->setObjectName("DemoSubTabs");
    m_tabs->setDocumentMode(true);
    m_tabs->setHoverEffectEnabled(false);
    m_tabs->setContentHoverEffectEnabled(false);
    m_tabs->tabBar()->setDrawBase(false);
    m_tabs->tabBar()->setExpanding(false);
    layout->addWidget(m_tabs);
    connect(m_tabs, &QTabWidget::currentChanged, this, &CompositePage::currentPageChanged);
}

void CompositePage::addPage(QWidget* page, const QString& title)
{
    m_tabs->addTab(page, title);
}

int CompositePage::currentIndex() const
{
    return m_tabs->currentIndex();
}

void CompositePage::setCurrentIndex(int index)
{
    m_tabs->setCurrentIndex(index);
}
}

#include "../Core/DashboardColors_p.h"
#include <QPainter>
#include <basewidgets/Views/Pagination.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Inputs/ComboBox.h>
#include <basewidgets/Inputs/ElidedLabel.h>
#include <basewidgets/Inputs/Label.h>
#include <basewidgets/Inputs/PushButton.h>
#include <basewidgets/Inputs/SpinBox.h>
#include <QApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QPalette>
#include <QPointer>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QTextDocument>

namespace basewidgets {
namespace {
class PageButton final : public PushButton {
public:
    using PushButton::PushButton;
    void paintEvent(QPaintEvent* event) override
    {
        if(!property("detailed").toBool()) return PushButton::paintEvent(event);
        QColor fill=dashboardColor("dashboardPage");
        if(!fill.isValid()) return PushButton::paintEvent(event);
        const auto* tokens=ThemeTokens::instance();
        const bool active=property("active").toBool();
        if(active) fill=dashboardColor("dashboardCurrentPage",tokens->primaryButton());
        if(isEnabled() && (underMouse() || isDown())) fill=fill.lighter(isDown()?110:135);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setBrush(fill);
        p.setPen(hasFocus()?tokens->primary():active?tokens->seriesColor(0):tokens->borderLight());
        p.drawRoundedRect(QRectF(rect()).adjusted(.5,.5,-.5,-.5),2,2);
        p.setPen(isEnabled()?tokens->textPrimary():tokens->textDisabled());
        if(text()=="‹" || text()=="›") {
            p.translate(width()/2.,height()/2.);
            const int dx=UiMetrics::dp(this,3)*(text()=="‹"?1:-1);
            const int dy=UiMetrics::dp(this,6);
            p.setPen(QPen(p.pen().color(),1.5));
            p.drawPolyline(QPolygon()<<QPoint(dx,-dy)<<QPoint(-dx,0)<<QPoint(dx,dy));
        } else p.drawText(rect(),Qt::AlignCenter,text());
    }
};
class PageJumpBox final : public SpinBox {
public:
    using SpinBox::SpinBox;
protected:
    void keyPressEvent(QKeyEvent* event) override
    {
        SpinBox::keyPressEvent(event);
        if (event->key()==Qt::Key_Return || event->key()==Qt::Key_Enter) event->accept();
    }
};
}

Pagination::Pagination(QWidget* parent) : StyledWidget(parent)
{
    init();
}

Pagination::~Pagination()
{
    // QWidget 析构时跳页框才可能失焦，此时分页布局成员已经销毁。
    disconnect(m_jump, &QAbstractSpinBox::editingFinished, this, nullptr);
}

void Pagination::init()
{
    setObjectName("Pagination");
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_pageSizeOptions = {10, 20, 50, 100};

    // 宽窗口单行；窄窗口摘要/每页/跳转在上，页码导航在下，避免分页控件撑大表格最小宽度。
    m_root = new QVBoxLayout(this);
    m_root->setContentsMargins(6, 4, 6, 4);
    m_root->setSizeConstraint(QLayout::SetNoConstraint);
    m_root->setSpacing(4);
    for (int i=0;i<4;i++) {
        auto* row=new QHBoxLayout;
        row->setContentsMargins(0,0,0,0);
        row->setSpacing(6);
        m_root->addLayout(row);
        m_rows.append(row);
    }

    m_summary = new ElidedLabel(this);
    m_summary->setObjectName("PaginationSummary");
    m_summary->hide();

    m_pageSizeLabel = new Label(tr("每页"), this);
    m_pageSizeLabel->setObjectName("PaginationPageSizeLabel");
    m_pageSizeCombo = new ComboBox(this);
    m_pageSizeCombo->setObjectName("PaginationPageSize");
    m_pageSizeCombo->setAccessibleName(tr("每页条数"));
    m_pageSizeCombo->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    m_pageSizeCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_pageSizeCombo->setMinimumWidth(84);
    {
        const QSignalBlocker block(m_pageSizeCombo);
        for (int size : m_pageSizeOptions) m_pageSizeCombo->addItem(QString::number(size), size);
        m_pageSizeCombo->setCurrentText(QString::number(m_pageSize));
    }

    m_first = new PageButton(QString::fromUtf8("«"), this);
    m_prev = new PageButton(QString::fromUtf8("‹"), this);
    m_next = new PageButton(QString::fromUtf8("›"), this);
    m_last = new PageButton(QString::fromUtf8("»"), this);
    m_first->setObjectName("FirstPageBtn");
    m_prev->setObjectName("PrevPageBtn");
    m_next->setObjectName("NextPageBtn");
    m_last->setObjectName("LastPageBtn");
    m_first->setToolTip(tr("首页"));
    m_prev->setToolTip(tr("上一页"));
    m_next->setToolTip(tr("下一页"));
    m_last->setToolTip(tr("尾页"));
    for (auto* button : {m_first, m_prev, m_next, m_last}) {
        button->setAccessibleName(button->toolTip());
        button->setAppearance(ButtonAppearance::Subtle);
        button->setProperty("page", true);
        button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    }

    m_pageNumbers = new QWidget(this);
    m_pageNumbers->setObjectName("PaginationPages");
    // 页码区按最大槽位数预留固定宽度：页数、总条数或摘要文字变化时，其余控件不位移。
    m_pageNumbers->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_pageLayout = new QHBoxLayout(m_pageNumbers);
    m_pageLayout->setContentsMargins(0, 0, 0, 0);
    m_pageLayout->setSpacing(3);
    m_pageLayout->setAlignment(Qt::AlignCenter);

    m_sizeSuffix=new Label(tr("条数据"),this);
    m_jumpSuffix=new Label(tr("页"),this);
    m_go=new PageButton(tr("GO"),this);
    m_go->setObjectName("PaginationGo");
    m_go->setAccessibleName(tr("跳转到指定页"));
    m_go->setAppearance(ButtonAppearance::Outline);
    connect(m_go,&PushButton::clicked,this,[this] { setCurrentPage(m_jump->value()-1); });
    m_jumpLabel = new Label(tr("跳转"), this);
    m_jumpLabel->setObjectName("PaginationJumpLabel");
    m_jump = new PageJumpBox(this);
    m_jump->setObjectName("PageJump");
    m_jump->setAccessibleName(tr("跳转到页码"));
    m_jump->setMinimum(1);
    m_jump->setKeyboardTracking(false);
    m_jump->setMinimumWidth(72);
    m_jump->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    m_jump->setAlignment(Qt::AlignCenter);
    m_pageSizeLabel->setBuddy(m_pageSizeCombo);
    m_jumpLabel->setBuddy(m_jump);

    connect(m_first, &PushButton::clicked, this, [this] { setCurrentPage(0); });
    connect(m_prev, &PushButton::clicked, this, [this] { setCurrentPage(m_currentPage - 1); });
    connect(m_next, &PushButton::clicked, this, [this] { setCurrentPage(m_currentPage + 1); });
    connect(m_last, &PushButton::clicked, this, [this] { setCurrentPage(m_pageCount - 1); });
    connect(m_jump, &QAbstractSpinBox::editingFinished, this, [this] { setCurrentPage(m_jump->value() - 1); });
    connect(m_pageSizeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { setPageSize(m_pageSizeCombo->currentData().toInt()); });

    // 摘要和字段标签使用次要文字色，页码与当前页保持主要对比度。
    auto applyMutedText = [this] {
        const QColor normal = ThemeTokens::instance()->textSecondary();
        const QColor disabled = ThemeTokens::instance()->textDisabled();
        for (QWidget* widget : {static_cast<QWidget*>(m_summary),
                                static_cast<QWidget*>(m_pageSizeLabel),
                                static_cast<QWidget*>(m_jumpLabel)}) {
            QPalette palette = widget->palette();
            palette.setColor(QPalette::Active, QPalette::WindowText, normal);
            palette.setColor(QPalette::Inactive, QPalette::WindowText, normal);
            palette.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
            widget->setPalette(palette);
        }
    };
    connect(ThemeTokens::instance(), &ThemeTokens::tokensChanged, this, [applyMutedText, this] {
        applyMutedText();
        updateEllipsisColors();
    });
    applyMutedText();

    updateState();
    rebuild();
}

void Pagination::reflow()
{
    updatePageMetrics();
    const bool detailed=m_config.detailed;
    const auto dp=[this](int n){ return UiMetrics::dp(this,n); };
    const int spacing=detailed?dp(16):6;
    for(auto* row:m_rows) row->setSpacing(detailed?dp(12):spacing);
    m_pageLayout->setSpacing(detailed?dp(16):3);
    const int arrowWidth=dp(detailed?36:32);
    for(auto* b:{m_prev,m_next,m_go}) b->setProperty("detailed",detailed);
    if(detailed) {
        m_go->setFixedWidth(arrowWidth);
        m_pageSizeCombo->setMinimumWidth(dp(52));
        m_jump->setMinimumWidth(dp(64));
    }
    for (auto* button : {m_first,m_prev,m_next,m_last}) button->setFixedWidth(arrowWidth);
    const auto margins=m_root->contentsMargins();
    const int available=m_hasLayoutWidth ? qMax(1,width()-margins.left()-margins.right()) : QWIDGETSIZE_MAX;
    // 大字号长页码放不下时优先保留上一页、当前页和下一页。窗口变宽后恢复首尾按钮。
    const bool showBounds=!detailed && m_firstLastVisible && m_pageCount>1 && available>=4*(arrowWidth+spacing)+m_pageButtonWidth;
    m_first->setVisible(showBounds);
    m_last->setVisible(showBounds);
    auto groupWidth=[spacing](const QList<QWidget*>& widgets) {
        int result=0;
        for (auto* widget:widgets) {
            if (widget->isHidden()) continue;
            if (result) result+=spacing;
            result+=qBound(widget->minimumWidth(),widget->sizeHint().width(),widget->maximumWidth());
        }
        return result;
    };
    const QList<QWidget*> sizes{m_pageSizeLabel,m_pageSizeCombo,m_sizeSuffix};
    const QList<QWidget*> jump{m_jumpLabel,m_jump,m_jumpSuffix,m_go};
    const QList<QWidget*> nav{m_first,m_prev,m_pageNumbers,m_next,m_last};
    const int navFixed=groupWidth({m_first,m_prev,m_next,m_last})+spacing;
    const int sizeWidth=groupWidth(sizes),jumpWidth=groupWidth(jump);
    const int summaryWidth=m_summary->isHidden()?0:qMin(220,m_summary->sizeHint().width());
    const int preferredSlots=qMin(qMax(1,m_pageCount),qBound(3,m_config.windowSize,31)+2);
    const int preferredNav=m_pageNumbers->isHidden()?0:navFixed+preferredSlots*m_pageButtonWidth+(preferredSlots-1)*m_pageLayout->spacing();
    const int singleWidth=summaryWidth+sizeWidth+jumpWidth+preferredNav+3*spacing;
    const bool oneRow=singleWidth<=available;
    const int navAvailable=oneRow?preferredNav:available;
    if (!m_pageNumbers->isHidden()) m_pageButtonWidth=qMin(m_pageButtonWidth,qMax(1,navAvailable-navFixed));
    m_pageSlotCount=visiblePageSlots(navAvailable-navFixed);
    const int slotsWidth=m_pageSlotCount*m_pageButtonWidth+(m_pageSlotCount-1)*m_pageLayout->spacing();
    m_pageNumbers->setFixedWidth(slotsWidth);
    for (auto* row:m_rows) while(auto* item=row->takeAt(0)) delete item;
    int row=0,used=0;
    auto addGroup=[&](const QList<QWidget*>& widgets,int groupSpace,bool stretch=false) {
        if (groupSpace<=0) return;
        if (used && used+spacing+groupSpace>available && row+1<m_rows.size()) { ++row; used=0; }
        for (auto* widget:widgets) if (!widget->isHidden()) m_rows[row]->addWidget(widget,stretch?1:0,Qt::AlignVCenter);
        used+=groupSpace+(used?spacing:0);
    };
    const bool wide=detailed && singleWidth+dp(38)<=available;
    if(detailed) addGroup(sizes,sizeWidth);
    addGroup({m_summary},summaryWidth,true);
    if(!detailed) addGroup(sizes,sizeWidth);
    if (oneRow) {
        if(wide && !m_summary->isHidden()) m_rows[row]->addSpacing(dp(22));
        addGroup(nav,groupWidth(nav));
        if(wide && jumpWidth) m_rows[row]->addSpacing(dp(16));
        addGroup(jump,jumpWidth);
    } else {
        addGroup(jump,jumpWidth);
        if (!m_pageNumbers->isHidden() && used && row+1<m_rows.size()) { ++row; used=0; }
        addGroup(nav,groupWidth(nav));
    }
    // 摘要已占据剩余空间，重复增加弹性间隔会使摘要只能使用一半空白。
    for (auto* layout:m_rows)
        if (layout->count() && layout->indexOf(m_summary)<0) layout->addStretch(1);
    m_root->invalidate();
    updateGeometry();
}

bool Pagination::setPageSizeOptions(const QList<int>& sizes)
{
    QList<int> valid;
    for (int size : sizes) {
        if (size > 0 && !valid.contains(size)) valid.append(size);
    }
    if (valid.isEmpty()) return false;
    if (!valid.contains(m_pageSize)) valid.append(m_pageSize);
    m_pageSizeOptions = valid;

    const QSignalBlocker block(m_pageSizeCombo);
    m_pageSizeCombo->clear();
    for (int size : m_pageSizeOptions) m_pageSizeCombo->addItem(QString::number(size), size);
    const int index = m_pageSizeCombo->findData(m_pageSize);
    if (index >= 0) m_pageSizeCombo->setCurrentIndex(index);
    rebuild();
    return true;
}

QList<int> Pagination::pageSizeOptions() const
{
    return m_pageSizeOptions;
}

void Pagination::setConfig(const Config& config)
{
    m_config.detailed=config.detailed;
    m_pageSizeLabel->setText(config.detailed?tr("每页显示"):tr("每页"));
    m_jumpLabel->setText(config.detailed?tr("前往"):tr("跳转"));
    m_summary->setAlignment(Qt::AlignVCenter|(config.detailed?Qt::AlignRight:Qt::AlignLeft));
    for(auto* b:{m_prev,m_next}) b->setAppearance(config.detailed?ButtonAppearance::Outline:ButtonAppearance::Subtle);
    m_jump->setButtonSymbols(config.detailed?QAbstractSpinBox::NoButtons:QAbstractSpinBox::UpDownArrows);
    if(!config.detailed) {
        m_pageSizeCombo->setMinimumWidth(84);
        m_jump->setMinimumWidth(72);
    }
    updateState();
    m_config.windowSize = qMax(3, config.windowSize);
    m_config.sideCount = qMax(1, config.sideCount);
    rebuild();
}

void Pagination::setSummaryText(const QString& text)
{
    if (m_summaryText == text) return;
    m_summaryText = text;
    m_summary->setAccessibleName(text);
    if (m_summaryToolTip.isEmpty()) setSummaryToolTip(QString());
    updateSummary();
    rebuild();
}

void Pagination::setSummaryToolTip(const QString& tooltip)
{
    m_summaryToolTip = tooltip;
    QString display = tooltip;
    if (display.isEmpty()) {
        display = Qt::mightBeRichText(m_summaryText)
            ? QStringLiteral("<qt>%1</qt>").arg(m_summaryText.toHtmlEscaped()) : m_summaryText;
    }
    m_summary->setToolTip(display);
}

void Pagination::setCompactSummaryText(const QString& text)
{
    if (m_compactSummaryText == text) return;
    m_compactSummaryText = text;
    updateSummary();
    rebuild();
}

void Pagination::updateSummary()
{
    // 窄宽度使用短摘要，避免“200 条 · 固定 0”在行尾被拆开；完整信息仍在 tooltip。
    const bool compact = width() < 560 && !m_compactSummaryText.isEmpty();
    m_summary->setText(compact ? m_compactSummaryText : m_summaryText);
    m_summary->setVisible(m_summaryVisible && !m_summary->text().isEmpty());
}

void Pagination::setSummaryVisible(bool visible)
{
    if (m_summaryVisible == visible) return;
    m_summaryVisible = visible;
    updateState();
    rebuild();
}

bool Pagination::isSummaryVisible() const
{
    return m_summaryVisible;
}

void Pagination::setPageSizeVisible(bool visible)
{
    if (m_pageSizeVisible == visible) return;
    m_pageSizeVisible = visible;
    updateState();
    rebuild();
}

bool Pagination::isPageSizeVisible() const
{
    return m_pageSizeVisible;
}

void Pagination::setJumpVisible(bool visible)
{
    if (m_jumpVisible == visible) return;
    m_jumpVisible = visible;
    updateState();
    rebuild();
}

bool Pagination::isJumpVisible() const
{
    return m_jumpVisible;
}

void Pagination::setFirstLastVisible(bool visible)
{
    if (m_firstLastVisible == visible) return;
    m_firstLastVisible = visible;
    updateState();
    rebuild();
}

bool Pagination::isFirstLastVisible() const
{
    return m_firstLastVisible;
}

void Pagination::setCurrentPage(int page)
{
    const int maximum = qMax(0, m_pageCount - 1);
    const int target = qBound(0, page, maximum);
    if (target == m_currentPage) return;
    m_currentPage = target;
    updateState();
    rebuild();
    emit currentPageChanged(m_currentPage);
}

void Pagination::setPageCount(int count)
{
    count = qMax(0, count);
    if (m_pageCount == count) return;
    m_pageCount = count;
    const int maximum = qMax(0, m_pageCount - 1);
    const int target = qBound(0, m_currentPage, maximum);
    const bool pageChanged = target != m_currentPage;
    m_currentPage = target;
    updateState();
    rebuild();
    QPointer<Pagination> guard(this);
    emit pageCountChanged(m_pageCount);
    // 回调可能销毁控件或设置新页码，后者已经自行通知。
    if (guard && pageChanged && m_currentPage == target) emit currentPageChanged(target);
}

void Pagination::setPageSize(int size)
{
    if (size <= 0 || m_pageSize == size) return;
    m_pageSize = size;
    if (!m_pageSizeOptions.contains(size)) {
        m_pageSizeOptions.append(size);
        const QSignalBlocker block(m_pageSizeCombo);
        m_pageSizeCombo->addItem(QString::number(size), size);
    }
    {
        const QSignalBlocker block(m_pageSizeCombo);
        const int index = m_pageSizeCombo->findData(size);
        if (index >= 0) m_pageSizeCombo->setCurrentIndex(index);
    }
    rebuild();
    emit pageSizeChanged(m_pageSize);
}

QSize Pagination::minimumSizeHint() const
{
    // 最小宽度按两行模式计算；否则父布局会按单行宽度锁死，窗口无法缩到触发折行。
    return QSize(180, QWidget::minimumSizeHint().height());
}

void Pagination::resizeEvent(QResizeEvent* event)
{
    StyledWidget::resizeEvent(event);
    m_hasLayoutWidth=true;
    updateSummary();
    rebuild();
}

void Pagination::changeEvent(QEvent* event)
{
    StyledWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange) {
        rebuild();
    }
    else if (event->type() == QEvent::LanguageChange) {
        m_pageSizeLabel->setText(m_config.detailed?tr("每页显示"):tr("每页"));
        m_sizeSuffix->setText(tr("条数据"));
        m_jumpSuffix->setText(tr("页"));
        m_jumpLabel->setText(m_config.detailed?tr("前往"):tr("跳转"));
        m_pageSizeCombo->setAccessibleName(tr("每页条数"));
        m_jump->setAccessibleName(tr("跳转到页码"));
        m_first->setToolTip(tr("首页"));
        m_prev->setToolTip(tr("上一页"));
        m_next->setToolTip(tr("下一页"));
        m_last->setToolTip(tr("尾页"));
        m_first->setAccessibleName(m_first->toolTip());
        m_prev->setAccessibleName(m_prev->toolTip());
        m_next->setAccessibleName(m_next->toolTip());
        m_last->setAccessibleName(m_last->toolTip());
        rebuild();
    }
}

void Pagination::updateState()
{
    updateSummary();
    m_sizeSuffix->setVisible(m_config.detailed && m_pageSizeVisible);
    m_pageSizeLabel->setVisible(m_pageSizeVisible);
    m_pageSizeCombo->setVisible(m_pageSizeVisible);
    // 只有一页或没有数据时不显示翻页与跳页，避免一排全部禁用的按钮。
    const bool showNavigation = m_pageCount > 1;
    m_jumpLabel->setVisible(m_jumpVisible && showNavigation);
    m_jump->setVisible(m_jumpVisible && showNavigation);
    m_jumpSuffix->setVisible(m_config.detailed && m_jumpVisible && showNavigation);
    m_go->setVisible(m_config.detailed && m_jumpVisible && showNavigation);
    m_pageNumbers->setVisible(showNavigation);

    const int maximum = qMax(1, m_pageCount);
    {
        const QSignalBlocker block(m_jump);
        // 重设相同值也会丢掉尚未按 Enter 提交的数字。
        if (m_jump->maximum() != maximum) m_jump->setMaximum(maximum);
        if (m_jump->value() != m_currentPage + 1) m_jump->setValue(m_currentPage + 1);
    }
    m_jump->setEnabled(m_pageCount > 0);
    m_first->setEnabled(m_pageCount > 0 && m_currentPage > 0);
    m_prev->setEnabled(m_pageCount > 0 && m_currentPage > 0);
    m_next->setEnabled(m_pageCount > 0 && m_currentPage + 1 < m_pageCount);
    m_last->setEnabled(m_pageCount > 0 && m_currentPage + 1 < m_pageCount);
    m_prev->setVisible(showNavigation);
    m_next->setVisible(showNavigation);
}

void Pagination::rebuild()
{
    if (!m_pageLayout || m_rebuilding) return;
    m_rebuilding = true;
    const bool pageHadFocus = m_pageNumbers->isAncestorOf(QApplication::focusWidget());
    const int focusPage=pageHadFocus?QApplication::focusWidget()->property("pageNumber").toInt():0;
    reflow();
    for (auto* button : m_pageButtons) {
        button->hide();
        m_pageButtonPool.append(button);
    }
    m_pageButtons.clear();
    while (auto* item = m_pageLayout->takeAt(0)) {
        if (auto* label = qobject_cast<Label*>(item->widget())) {
            label->hide();
            m_ellipsisPool.append(label);
        }
        delete item;
    }

    const int pageCount = qMax(1, m_pageCount);
    const int current = qBound(1, m_currentPage + 1, pageCount);
    const int window = qMin(m_pageSlotCount,qBound(3,m_config.windowSize,31));

    auto addButton = [this, current](int page, bool active) {
        auto* button = takePageButton();
        button->setProperty("detailed",m_config.detailed);
        button->setText(QString::number(page));
        // 固定宽度按三位数预留：5 页变 50 页时按钮和相邻控件都不再位移。
        button->setFixedWidth(m_pageButtonWidth);
        button->setAccessibleName(active ? tr("第 %1 页，当前页").arg(page) : tr("第 %1 页").arg(page));
        button->setToolTip(active ? tr("第 %1 页，当前页").arg(page) : tr("第 %1 页").arg(page));
        button->setAppearance(active ? ButtonAppearance::Primary : (m_config.detailed?ButtonAppearance::Outline:ButtonAppearance::Subtle));
        button->setEnabled(m_pageCount > 0);
        button->setProperty("pageNumber", page);
        button->setProperty("active", active);
        button->setCheckable(true);
        button->setChecked(active);
        button->setVisible(true);
        m_pageLayout->addWidget(button);
        m_pageButtons.append(button);
    };
    auto addEllipsis = [this] {
        auto* label = takeEllipsis();
        label->setVisible(true);
        m_pageLayout->addWidget(label);
    };

    if (m_pageSlotCount==1) {
        addButton(current,true);
    } else if(m_config.detailed && window>=6 && m_pageSlotCount>=7 && pageCount>window
              && (current<=3 || current>=pageCount-2)) {
        const int startCount=current<=3?4:2;
        for(int i=1;i<=startCount;++i) addButton(i,i==current);
        addEllipsis();
        for(int i=pageCount-(6-startCount)+1;i<=pageCount;++i) addButton(i,i==current);
    } else if (pageCount<=window) {
        for(int page=1;page<=pageCount;++page)addButton(page,page==current);
    } else {
        // Use adjacent pages first. Include the bounds and omitted ranges only
        // when all their slots fit in the measured area.
        const int slotCount=m_pageSlotCount;
        if (slotCount<5) {
            const int start=qBound(1,current-slotCount/2,qMax(1,pageCount-slotCount+1));
            for(int i=0;i<slotCount;++i)addButton(start+i,start+i==current);
        } else {
            const int middle=qMax(1,qMin(window-2,slotCount-4));
            const int start=qBound(2,current-qMin(m_config.sideCount,middle/2),pageCount-middle);
            addButton(1,current==1);
            if(start>2)addEllipsis();
            for(int i=0;i<middle;++i)addButton(start+i,start+i==current);
            if(start+middle<pageCount)addEllipsis();
            addButton(pageCount,current==pageCount);
        }
    }

    if(m_config.detailed) {
        int contentWidth=qMax(0,m_pageLayout->count()-1)*m_pageLayout->spacing();
        for(int i=0;i<m_pageLayout->count();++i)
            contentWidth+=m_pageLayout->itemAt(i)->widget()->minimumWidth();
        m_pageNumbers->setFixedWidth(contentWidth);
        m_root->invalidate();
        m_root->activate();
    }
    m_pageLayout->activate();
    updateEllipsisColors();
    QList<QWidget*> tabWidgets;
    for (auto* row:m_rows) for(int i=0;i<row->count();++i) {
        auto* widget=row->itemAt(i)->widget();
        if (widget==m_pageNumbers) {
            for (auto* page:m_pageButtons)tabWidgets.append(page);
        } else if (widget && widget->focusPolicy()!=Qt::NoFocus) tabWidgets.append(widget);
    }
    for(int i=1;i<tabWidgets.size();++i) QWidget::setTabOrder(tabWidgets[i-1],tabWidgets[i]);
    if (pageHadFocus) {
        PushButton* target=nullptr;
        for (auto* button:m_pageButtons) {
            if (button->isChecked()) target=button;
            if (focusPage==button->property("pageNumber").toInt()) { target=button; break; }
        }
        if (target && !m_pageNumbers->isHidden()) target->setFocus(Qt::OtherFocusReason);
        else if (!m_pageSizeCombo->isHidden()) m_pageSizeCombo->setFocus(Qt::OtherFocusReason);
    }
    m_rebuilding = false;
}

int Pagination::visiblePageSlots(int available) const
{
    const int spacing=m_pageLayout->spacing();
    const int fitted=(available+spacing)/qMax(1,m_pageButtonWidth+spacing);
    return qBound(1,qMin(qMax(1,m_pageCount),fitted<3 ? 1 : fitted),qBound(3,m_config.windowSize,31)+2);
}

void Pagination::updatePageMetrics()
{
    const QString widest=QString::number(qMax(999,m_pageCount));
    if(m_config.detailed) {
        m_pageButtonWidth=qMax(UiMetrics::dp(this,36),fontMetrics().horizontalAdvance(QString::number(m_pageCount))+12);
        return;
    }
    m_pageButtonWidth=qMax(34,QFontMetrics(font()).horizontalAdvance(widest)+20);
}

void Pagination::updateEllipsisColors()
{
    if (!m_pageNumbers) return;
    const QColor color = ThemeTokens::instance()->textSecondary();
    const QColor disabled = ThemeTokens::instance()->textDisabled();
    for (auto* label : m_pageNumbers->findChildren<Label*>()) {
        QPalette palette = label->palette();
        palette.setColor(QPalette::Active, QPalette::WindowText, color);
        palette.setColor(QPalette::Inactive, QPalette::WindowText, color);
        palette.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
        label->setPalette(palette);
    }
}

PushButton* Pagination::takePageButton()
{
    PushButton* button = nullptr;
    while (!m_pageButtonPool.isEmpty() && !button) {
        button = m_pageButtonPool.takeLast();
        if (!button) continue;
        if (button->parentWidget() != m_pageNumbers) button->setParent(m_pageNumbers);
    }
    if (!button) {
        button = new PageButton(QString(), m_pageNumbers);
        button->setProperty("page", true);
        button->setProperty("pageNumber", 0);
        button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        connect(button, &PushButton::clicked, this, [this, button] {
            const int page = button->property("pageNumber").toInt();
            if (page <= 0) return;
            if (m_currentPage == page - 1) button->setChecked(true); // Qt 已因点击切换，当前页保持按下。
            else setCurrentPage(page - 1);
        });
    }
    return button;
}

Label* Pagination::takeEllipsis()
{
    Label* label = nullptr;
    while (!m_ellipsisPool.isEmpty() && !label) {
        label = m_ellipsisPool.takeLast();
        if (!label) continue;
        if (label->parentWidget() != m_pageNumbers) label->setParent(m_pageNumbers);
    }
    if (!label) {
        label = new Label(QStringLiteral("..."), m_pageNumbers);
        label->setObjectName("PaginationEllipsis");
        label->setAlignment(Qt::AlignCenter);
        label->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        label->setTextInteractionFlags(Qt::NoTextInteraction);
    }
    label->setText(QStringLiteral("..."));
    label->setFixedWidth(qMax(16,label->sizeHint().width()));
    return label;
}
} // namespace basewidgets

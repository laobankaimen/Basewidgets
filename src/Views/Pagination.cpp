#include <basewidgets/Views/Pagination.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Inputs/ComboBox.h>
#include <basewidgets/Inputs/Label.h>
#include <basewidgets/Inputs/PushButton.h>
#include <basewidgets/Inputs/SpinBox.h>
#include <QApplication>
#include <QEvent>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QPalette>
#include <QPointer>
#include <QResizeEvent>
#include <QSignalBlocker>

namespace basewidgets {
Pagination::Pagination(QWidget* parent) : StyledWidget(parent)
{
    init();
}

Pagination::~Pagination() = default;

void Pagination::init()
{
    setObjectName("Pagination");
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_pageSizeOptions = {10, 20, 50, 100};

    // 宽窗口单行；窄窗口摘要/每页/跳转在上，页码导航在下，避免分页控件撑大表格最小宽度。
    m_root = new QVBoxLayout(this);
    m_root->setContentsMargins(6, 4, 6, 4);
    m_root->setSpacing(4);
    m_row1 = new QHBoxLayout;
    m_row1->setContentsMargins(0, 0, 0, 0);
    m_row1->setSpacing(6);
    m_row2 = new QHBoxLayout;
    m_row2->setContentsMargins(0, 0, 0, 0);
    m_row2->setSpacing(6);
    m_root->addLayout(m_row1);
    m_root->addLayout(m_row2);

    m_summary = new Label(this);
    m_summary->setObjectName("PaginationSummary");
    m_summary->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    m_summary->setWordWrap(true);
    m_summary->hide();
    m_row1->addWidget(m_summary);

    m_pageSizeLabel = new Label(tr("每页"), this);
    m_pageSizeLabel->setObjectName("PaginationPageSizeLabel");
    m_pageSizeCombo = new ComboBox(this);
    m_pageSizeCombo->setObjectName("PaginationPageSize");
    m_pageSizeCombo->setAccessibleName(tr("每页条数"));
    m_pageSizeCombo->setFixedWidth(84);
    {
        const QSignalBlocker block(m_pageSizeCombo);
        for (int size : m_pageSizeOptions) m_pageSizeCombo->addItem(QString::number(size), size);
        m_pageSizeCombo->setCurrentText(QString::number(m_pageSize));
    }
    m_row1->addWidget(m_pageSizeLabel);
    m_row1->addWidget(m_pageSizeCombo);
    m_row1->addStretch(1);

    m_first = new PushButton(QString::fromUtf8("«"), this);
    m_prev = new PushButton(QString::fromUtf8("‹"), this);
    m_next = new PushButton(QString::fromUtf8("›"), this);
    m_last = new PushButton(QString::fromUtf8("»"), this);
    m_first->setObjectName("FirstPageBtn");
    m_prev->setObjectName("PrevPageBtn");
    m_next->setObjectName("NextPageBtn");
    m_last->setObjectName("LastPageBtn");
    m_first->setToolTip(tr("首页"));
    m_prev->setToolTip(tr("上一页"));
    m_next->setToolTip(tr("下一页"));
    m_last->setToolTip(tr("尾页"));
    for (auto* button : {m_first, m_prev, m_next, m_last}) {
        button->setFixedWidth(32);
        button->setAccessibleName(button->toolTip());
        button->setAppearance(ButtonAppearance::Subtle);
        button->setProperty("page", true);
        button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    }
    m_row1->addWidget(m_first);
    m_row1->addWidget(m_prev);

    m_pageNumbers = new QWidget(this);
    m_pageNumbers->setObjectName("PaginationPages");
    // 页码区按最大槽位数预留固定宽度：页数、总条数或摘要文字变化时，其余控件不位移。
    m_pageNumbers->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_pageLayout = new QHBoxLayout(m_pageNumbers);
    m_pageLayout->setContentsMargins(0, 0, 0, 0);
    m_pageLayout->setSpacing(3);
    m_pageLayout->setAlignment(Qt::AlignCenter);
    m_row1->addWidget(m_pageNumbers, 1);
    m_row1->addWidget(m_next);
    m_row1->addWidget(m_last);

    m_jumpLabel = new Label(tr("跳转"), this);
    m_jumpLabel->setObjectName("PaginationJumpLabel");
    m_jump = new SpinBox(this);
    m_jump->setObjectName("PageJump");
    m_jump->setAccessibleName(tr("跳转到页码"));
    m_jump->setMinimum(1);
    m_jump->setKeyboardTracking(false);
    m_jump->setFixedWidth(72);
    m_jump->setAlignment(Qt::AlignCenter);
    m_pageSizeLabel->setBuddy(m_pageSizeCombo);
    m_jumpLabel->setBuddy(m_jump);
    m_row1->addWidget(m_jumpLabel);
    m_row1->addWidget(m_jump);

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
    reflow();
}

void Pagination::reflow()
{
    // 页码区按最大窗口预留宽度后，单行需要约 900 逻辑像素；不足时改为两行，避免挤压摘要。
    const bool twoRows = width() < 920;
    if (m_twoRows == twoRows) return;
    m_twoRows = twoRows;
    // 取出条目但保留控件本身；间距项随布局条目一起删除。
    for (auto* row : {m_row1, m_row2}) {
        while (auto* item = row->takeAt(0)) delete item;
    }
    auto add = [](QHBoxLayout* row, QWidget* widget, int stretch = 0) {
        row->addWidget(widget, stretch, Qt::AlignVCenter);
    };
    if (!twoRows) {
        // 摘要靠左，所有操作控件作为一组靠右，中间留白。
        add(m_row1, m_summary);
        m_row1->addStretch(1);
        add(m_row1, m_pageSizeLabel);
        add(m_row1, m_pageSizeCombo);
        add(m_row1, m_first);
        add(m_row1, m_prev);
        add(m_row1, m_pageNumbers);
        add(m_row1, m_next);
        add(m_row1, m_last);
        add(m_row1, m_jumpLabel);
        add(m_row1, m_jump);
    } else {
        add(m_row1, m_summary, 1);
        add(m_row1, m_pageSizeLabel);
        add(m_row1, m_pageSizeCombo);
        add(m_row1, m_jumpLabel);
        add(m_row1, m_jump);
        m_row2->addStretch(1);
        add(m_row2, m_first);
        add(m_row2, m_prev);
        add(m_row2, m_pageNumbers);
        add(m_row2, m_next);
        add(m_row2, m_last);
        m_row2->addStretch(1);
    }
    m_row1->activate();
    m_row2->activate();
    m_root->activate();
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
    return true;
}

QList<int> Pagination::pageSizeOptions() const
{
    return m_pageSizeOptions;
}

void Pagination::setConfig(const Config& config)
{
    m_config.windowSize = qMax(3, config.windowSize);
    m_config.sideCount = qMax(1, config.sideCount);
    rebuild();
}

void Pagination::setSummaryText(const QString& text)
{
    if (m_summaryText == text) return;
    m_summaryText = text;
    updateState();
}

void Pagination::setSummaryToolTip(const QString& tooltip)
{
    m_summaryToolTip = tooltip;
    m_summary->setToolTip(tooltip);
}

void Pagination::setCompactSummaryText(const QString& text)
{
    if (m_compactSummaryText == text) return;
    m_compactSummaryText = text;
    updateSummary();
}

void Pagination::updateSummary()
{
    // 窄宽度使用短摘要，避免“200 条 · 固定 0”在行尾被拆开；完整信息仍在 tooltip。
    const bool compact = width() < 560 && !m_compactSummaryText.isEmpty();
    m_summary->setText(compact ? m_compactSummaryText : m_summaryText);
    m_summary->setWordWrap(!compact);
    m_summary->setVisible(m_summaryVisible && !m_summary->text().isEmpty());
}

void Pagination::setSummaryVisible(bool visible)
{
    if (m_summaryVisible == visible) return;
    m_summaryVisible = visible;
    updateState();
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
    reflow();
    updateSummary();
    rebuild();
}

void Pagination::changeEvent(QEvent* event)
{
    StyledWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange) rebuild();
}

void Pagination::updateState()
{
    updateSummary();
    m_pageSizeLabel->setVisible(m_pageSizeVisible);
    m_pageSizeCombo->setVisible(m_pageSizeVisible);
    // 只有一页或没有数据时不显示翻页与跳页，避免一排全部禁用的按钮。
    const bool showNavigation = m_pageCount > 1;
    m_jumpLabel->setVisible(m_jumpVisible && showNavigation);
    m_jump->setVisible(m_jumpVisible && showNavigation);
    m_first->setVisible(m_firstLastVisible && showNavigation);
    m_last->setVisible(m_firstLastVisible && showNavigation);
    m_pageNumbers->setVisible(showNavigation);

    const int maximum = qMax(1, m_pageCount);
    const int visiblePage = m_pageCount > 0 ? m_currentPage + 1 : 0;
    {
        const QSignalBlocker block(m_jump);
        m_jump->setMaximum(maximum);
        m_jump->setValue(visiblePage > 0 ? visiblePage : 1);
    }
    m_jump->setEnabled(m_pageCount > 0);
    m_first->setEnabled(m_pageCount > 0 && m_currentPage > 0);
    m_prev->setEnabled(m_pageCount > 0 && m_currentPage > 0);
    m_next->setEnabled(m_pageCount > 0 && m_currentPage + 1 < m_pageCount);
    m_last->setEnabled(m_pageCount > 0 && m_currentPage + 1 < m_pageCount);
}

void Pagination::rebuild()
{
    if (!m_pageLayout || m_rebuilding) return;
    m_rebuilding = true;
    updatePageMetrics();
    const bool pageHadFocus = m_pageNumbers->isAncestorOf(QApplication::focusWidget());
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
    const int window = qMax(3, m_config.windowSize);

    auto addButton = [this, current](int page, bool active) {
        auto* button = takePageButton();
        button->setText(QString::number(page));
        // 固定宽度按三位数预留：5 页变 50 页时按钮和相邻控件都不再位移。
        button->setFixedWidth(m_pageButtonWidth);
        button->setAccessibleName(active ? tr("第 %1 页，当前页").arg(page) : tr("第 %1 页").arg(page));
        button->setToolTip(active ? tr("第 %1 页，当前页").arg(page) : tr("第 %1 页").arg(page));
        button->setAppearance(active ? ButtonAppearance::Primary : ButtonAppearance::Subtle);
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

    if (width() < 580) {
        // 极窄宽度只保留当前页，页码区同时收敛为一个槽位。
        addButton(current, true);
    } else if (pageCount <= window) {
        for (int page = 1; page <= pageCount; ++page) addButton(page, page == current);
    } else if (current <= window - 1) {
        // 1 2 3 4 5 6 … N
        for (int page = 1; page <= window - 1; ++page) addButton(page, page == current);
        addEllipsis();
        addButton(pageCount, current == pageCount);
    } else if (current >= pageCount - window + 2) {
        // 1 … N-5 N-4 N-3 N-2 N-1 N
        addButton(1, current == 1);
        addEllipsis();
        for (int page = pageCount - window + 2; page <= pageCount; ++page)
            addButton(page, page == current);
    } else {
        // 1 … 当前页附近 … N；中段数量固定为 window-2，窗口不随页数拉伸。
        addButton(1, current == 1);
        addEllipsis();
        const int middle = qMax(1, window - 2);
        const int side = qBound(0, m_config.sideCount, middle / 2);
        int start = current - side;
        int end = start + middle - 1;
        if (end > pageCount - 2) {
            end = pageCount - 2;
            start = end - middle + 1;
        }
        if (start < 2) {
            start = 2;
            end = start + middle - 1;
        }
        for (int page = start; page <= end; ++page) addButton(page, page == current);
        addEllipsis();
        addButton(pageCount, current == pageCount);
    }

    m_pageLayout->activate();
    updateEllipsisColors();
    if (pageHadFocus) {
        for (auto* button : m_pageButtons) {
            if (button->isChecked()) {
                button->setFocus(Qt::OtherFocusReason);
                break;
            }
        }
    }
    m_rebuilding = false;
}

int Pagination::visiblePageSlots() const
{
    if (width() < 580) return 1;
    // 中段最多 window 个页码 + 两个省略号。
    return qMax(3, m_config.windowSize) + 2;
}

void Pagination::updatePageMetrics()
{
    m_pageButtonWidth = qMax(34, QFontMetrics(font()).horizontalAdvance(QStringLiteral("000")) + 14);
    m_pageSlotCount = visiblePageSlots();
    const int spacing = m_pageLayout->spacing();
    const int area = m_pageSlotCount * m_pageButtonWidth
                     + qMax(0, m_pageSlotCount - 1) * spacing;
    m_pageNumbers->setFixedWidth(area);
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
        button = new PushButton(QString(), m_pageNumbers);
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
        label->setFixedWidth(16);
        label->setAlignment(Qt::AlignCenter);
        label->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        label->setTextInteractionFlags(Qt::NoTextInteraction);
    }
    label->setText(QStringLiteral("..."));
    return label;
}
} // namespace basewidgets

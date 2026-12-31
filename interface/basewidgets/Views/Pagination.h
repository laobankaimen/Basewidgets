#pragma once
#include <basewidgets/Core/StyledWidget.h>
#include <basewidgets/QtAdvancedUIExport.h>
#include <QList>

class QHBoxLayout;
class QVBoxLayout;

namespace basewidgets {

class ComboBox;
class ElidedLabel;
class Label;
class PushButton;
class SpinBox;

/** 独立分页控件：首页/上一页/页码窗口/下一页/末页，可选每页条数、跳页和摘要。
 * currentPage 从 0 开始，与 QAbstractItemModel/分页代理一致；用户可见页码从 1 开始。
 * 控件只发出页码/每页条数变化，不访问模型。窄窗口自动分行并收缩页码窗口，
 * 必要时暂时收起首尾按钮，保留上一页和下一页。所有 API 在 GUI 线程调用。
 */
class ACSS_UI_EXPORT Pagination : public StyledWidget {
    Q_OBJECT
    Q_PROPERTY(int currentPage READ currentPage WRITE setCurrentPage NOTIFY currentPageChanged)
    Q_PROPERTY(int pageCount READ pageCount WRITE setPageCount NOTIFY pageCountChanged)
    Q_PROPERTY(int pageSize READ pageSize WRITE setPageSize NOTIFY pageSizeChanged)
public:
    struct Config {
        /** 页码窗口最大数量（含首尾和当前页附近）；小于 3 时按 3 处理。
         * 中段页码数为 windowSize-2，由 sideCount 限制在当前页两侧。 */
        int windowSize = 7;
        int sideCount = 2;  ///< 中段当前页两侧各显示的页码数量。
        bool detailed = false; ///< 分离每页条数与页码组，显示带边框的页码及 GO。
    };

    explicit Pagination(QWidget* parent = nullptr);
    ~Pagination() override;

    int currentPage() const { return m_currentPage; }
    int pageCount() const { return m_pageCount; }
    int pageSize() const { return m_pageSize; }

    /** 空列表或全部非法（<=0）时返回 false 并保留旧选项。 */
    bool setPageSizeOptions(const QList<int>& sizes);
    QList<int> pageSizeOptions() const;

    void setConfig(const Config& config);
    Config config() const { return m_config; }

    /** 左侧单行纯文本摘要。例如“共 200 条 · 1/10 页”，空字符串隐藏。 */
    void setSummaryText(const QString& text);
    QString summaryText() const { return m_summaryText; }
    /** 摘要悬停说明。留空使用完整摘要，不影响页码按钮的提示。 */
    void setSummaryToolTip(const QString& tooltip);
    QString summaryToolTip() const { return m_summaryToolTip; }
    /** 窄宽度下的短摘要，例如“200 条”；空字符串表示沿用完整摘要。 */
    void setCompactSummaryText(const QString& text);
    QString compactSummaryText() const { return m_compactSummaryText; }
    void setSummaryVisible(bool visible);
    bool isSummaryVisible() const;

    void setPageSizeVisible(bool visible);
    bool isPageSizeVisible() const;
    void setJumpVisible(bool visible);
    bool isJumpVisible() const;
    void setFirstLastVisible(bool visible);
    bool isFirstLastVisible() const;

public slots:
    /** 页码超出范围时夹取到 [0, pageCount-1]；pageCount 为 0 时保持 0。 */
    void setCurrentPage(int page);
    void setPageCount(int count);
    /** 每页条数必须为正；非法值保持旧值。 */
    void setPageSize(int size);

signals:
    void currentPageChanged(int page);
    void pageCountChanged(int count);
    void pageSizeChanged(int size);

protected:
    QSize minimumSizeHint() const override;
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void init();
    void reflow();
    void rebuild();
    void updateState();
    void updateSummary();
    void updatePageMetrics();
    void updateEllipsisColors();
    int visiblePageSlots(int available) const;
    PushButton* takePageButton();
    Label* takeEllipsis();

private:
    Config m_config;
    int m_currentPage = 0;
    int m_pageCount = 0;
    int m_pageSize = 20;
    QString m_summaryText;
    QString m_summaryToolTip;
    QString m_compactSummaryText;
    bool m_summaryVisible = true;
    bool m_pageSizeVisible = true;
    bool m_jumpVisible = true;
    bool m_firstLastVisible = true;

    QVBoxLayout* m_root = nullptr;
    QList<QHBoxLayout*> m_rows;
    bool m_rebuilding = false; ///< 子控件显隐会同步触发布局 resize，阻止重入建页。
    bool m_hasLayoutWidth = false; ///< 隐藏页首次布局前按单行估高，避免用默认宽度撑大宿主。
    QWidget* m_pageNumbers = nullptr;
    QHBoxLayout* m_pageLayout = nullptr;
    PushButton* m_first = nullptr;
    PushButton* m_prev = nullptr;
    PushButton* m_next = nullptr;
    PushButton* m_last = nullptr;
    SpinBox* m_jump = nullptr;
    ComboBox* m_pageSizeCombo = nullptr;
    ElidedLabel* m_summary = nullptr;
    Label* m_pageSizeLabel = nullptr;
    Label* m_sizeSuffix = nullptr;
    Label* m_jumpSuffix = nullptr;
    PushButton* m_go = nullptr;
    Label* m_jumpLabel = nullptr;
    QList<PushButton*> m_pageButtons;
    QList<PushButton*> m_pageButtonPool;
    QList<Label*> m_ellipsisPool;
    QList<int> m_pageSizeOptions;
    int m_pageButtonWidth = 34; ///< 固定页码按钮宽度，按三位数预留，避免页数变化抖动。
    int m_pageSlotCount = 1;    ///< 页码区预留的槽位数（含省略号），使翻页控件位置稳定。
};

} // namespace basewidgets

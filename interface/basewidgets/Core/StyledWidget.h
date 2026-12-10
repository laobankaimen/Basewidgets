/*
 * Author: zhoutao@zkhx.com
 * Date: 2025-12-25
 */
#ifndef BASEWIDGETS_STYLEDWIDGET_H
#define BASEWIDGETS_STYLEDWIDGET_H

#include <QWidget>
#include <basewidgets/Styles/QtAdvancedStylesheet.h>
#include <basewidgets/QtAdvancedUIExport.h>

namespace basewidgets {

/** 兼容基类：保留给既有控件继承，不再执行组件级样式应用。
 * 主题由 StyleManagerAdapter/ThemeTokens 在应用级统一分发。新控件应直接继承
 * QWidget（或合适的具体控件）并连接 ThemeTokens::tokensChanged。 */

class ACSS_UI_EXPORT StyledWidget : public QWidget
{
    Q_OBJECT
public:
    explicit StyledWidget(QWidget* parent = nullptr);
    explicit StyledWidget(acss::QtAdvancedStylesheet* manager, QWidget* parent = nullptr);
    ~StyledWidget() override;

    /** 兼容管理器入口；不转移所有权。全应用主题请通过 StyleManagerAdapter 设置。 */
    void setStyleManager(acss::QtAdvancedStylesheet* manager);
    acss::QtAdvancedStylesheet* styleManager() const { return m_manager; }

protected:
    void applyStylesheet();

private:
    void attachToManager();

private slots:
    void onStylesheetChanged();

private:
    acss::QtAdvancedStylesheet* m_manager = nullptr;
};

} // namespace basewidgets

#endif // BASEWIDGETS_STYLEDWIDGET_H


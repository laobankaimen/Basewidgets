#pragma once
#include <QWidget>
#include <basewidgets/QtAdvancedUIExport.h>
namespace basewidgets {
class EmptyState;
class BusyIndicator;
/** 首次加载、无数据、无匹配或失败的占位区域。GUI 线程使用，不持有数据或执行重试。 */
class ACSS_UI_EXPORT ResultState : public QWidget {
    Q_OBJECT
public:
    enum class State { Loading, Empty, NoMatch, Failed };
    Q_ENUM(State)
    explicit ResultState(QWidget* parent=nullptr);
    /** 默认 Empty。切换到不同状态时清除上一状态的说明，不发出用户动作信号。 */
    void setState(State state);
    State state() const { return m_state; }
    void setDescription(const QString& text);
    QString description() const;
signals:
    void retryRequested(); ///< 仅用户激活 Failed 状态的重试按钮时发出。
    void clearFilterRequested(); ///< 仅用户激活 NoMatch 状态的清除筛选按钮时发出。
protected:
    void changeEvent(QEvent* event) override;
private:
    void refresh();
    State m_state=State::Empty;
    EmptyState* m_empty;
    BusyIndicator* m_busy;
};
}

#pragma once
#include <QPointer>
#include <QWidget>
#include <basewidgets/QtAdvancedUIExport.h>

class QLabel;

namespace basewidgets {

/** 表单字段容器：标签、必填标记、帮助文本和字段级错误。
 * 字段控件由本容器接管（重设或销毁时 deleteLater）；标签自动建立 buddy 和可访问名称。
 * 错误文本优先于帮助文本显示，使用危险色；清除错误后恢复帮助文本。
 * 所有 API 在 GUI 线程调用，不执行校验，只展示调用方给出的状态。
 */
class ACSS_UI_EXPORT FormField : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString label READ label WRITE setLabel NOTIFY labelChanged)
    Q_PROPERTY(QString helpText READ helpText WRITE setHelpText NOTIFY helpTextChanged)
    Q_PROPERTY(QString error READ error WRITE setError NOTIFY errorChanged)
    Q_PROPERTY(bool required READ isRequired WRITE setRequired NOTIFY requiredChanged)
public:
    explicit FormField(QWidget* parent = nullptr);
    /** 便捷构造：设置标签并接管 field。 */
    FormField(const QString& label, QWidget* field, QWidget* parent = nullptr);
    ~FormField() override;

    /** 接管字段控件；替换时隐藏并 deleteLater 旧控件，nullptr 表示暂无字段。 */
    void setField(QWidget* field);
    QWidget* field() const;

    void setLabel(const QString& text);
    QString label() const;
    void setLabelVisible(bool visible);
    bool isLabelVisible() const;

    /** 无错误时显示的辅助说明；空字符串隐藏说明行。 */
    void setHelpText(const QString& text);
    QString helpText() const;

    /** 非空时显示错误并设置字段辅助描述；空字符串等同 clearError。 */
    void setError(const QString& message);
    void clearError();
    QString error() const;
    bool hasError() const;

    /** 显示必填标记；不执行校验。 */
    void setRequired(bool required);
    bool isRequired() const;

signals:
    void labelChanged(const QString& label);
    void helpTextChanged(const QString& text);
    void errorChanged(const QString& message);
    void requiredChanged(bool required);

protected:
    void changeEvent(QEvent* event) override;

private:
    void init();
    void updateHint();
    void updateColors();
    void updateAccessibility();

private:
    QLabel* m_label = nullptr;
    QLabel* m_required = nullptr;
    QLabel* m_hint = nullptr;
    QWidget* m_fieldHost = nullptr;
    QPointer<QWidget> m_field;
    QString m_helpText;
    QString m_error;
    QString m_appliedAccessibleName;
    QString m_previousDescription;
    bool m_errorDescriptionActive = false;
};

} // namespace basewidgets

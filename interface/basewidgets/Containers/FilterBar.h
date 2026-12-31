#pragma once
#include <basewidgets/Core/StyledWidget.h>
class QHBoxLayout;
namespace basewidgets {
class ResponsiveGridLayout;
class ACSS_UI_EXPORT FilterBar : public StyledWidget {
    Q_OBJECT
public:
    explicit FilterBar(QWidget* parent=nullptr);
    void addField(const QString& title,QWidget* editor);
    QHBoxLayout* actions() const { return m_actions; }
private:
    ResponsiveGridLayout* m_fields;
    QHBoxLayout* m_actions;
    QWidget* m_buttons;
};
}

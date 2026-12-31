#pragma once
#include <QIcon>
#include <basewidgets/Core/StyledWidget.h>
class QLabel;
class QPushButton;

namespace basewidgets {
class ProgressBar;
class ACSS_UI_EXPORT ShareRow : public StyledWidget {
    Q_OBJECT
public:
    explicit ShareRow(QWidget* parent=nullptr);
    bool setShare(const QString& label, const QString& amount, double percent);
private:
    QLabel *m_name, *m_amount;
    ProgressBar* m_bar;
};

class ACSS_UI_EXPORT ActionSummary : public StyledWidget {
    Q_OBJECT
public:
    explicit ActionSummary(QWidget* parent=nullptr);
    void setSummary(const QString& title, const QString& first, const QString& second,
                    const QString& action, const QIcon& icon);
    QPushButton* button() const { return m_action; }
private:
    QLabel *m_title, *m_first, *m_second, *m_icon;
    QPushButton* m_action;
    QIcon m_symbol;
};
}

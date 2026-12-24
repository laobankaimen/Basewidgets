#include <basewidgets/Containers/LoginWidget.h>
#include "../Inputs/SubmitLineEdit_p.h"
#include <basewidgets/Inputs/ElidedLabel.h>
#include <basewidgets/Inputs/PushButton.h>
#include <basewidgets/Inputs/CheckBox.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Core/StyleMetrics.h>
#include <QVBoxLayout>
#include <QLabel>
#include <QEvent>
namespace basewidgets {
LoginWidget::LoginWidget(QWidget* parent) : QWidget(parent)
{
    setObjectName("LoginWidget");
    auto* layout=new QVBoxLayout(this); layout->setContentsMargins(24,24,24,24); layout->setSpacing(10);
    auto* title = new QLabel(this);
    title->setObjectName("LoginTitle");
    title->setFont(StyleMetrics::font(font(), StyleMetrics::TextRole::Heading));
    layout->addWidget(title);
    auto* hint = new QLabel(this);
    hint->setObjectName("LoginHint");
    hint->setWordWrap(true);
    layout->addWidget(hint);
    auto addField = [this, layout](const QString& name) {
        auto* label = new QLabel(this);
        label->setObjectName(name + "Label");
        auto* edit = new SubmitLineEdit(this);
        edit->setObjectName(name);
        label->setBuddy(edit);
        layout->addWidget(label);
        layout->addWidget(edit);
        return edit;
    };
    m_account = addField("LoginAccount");
    m_password = addField("LoginPassword");
    m_password->setEchoMode(QLineEdit::Password);
    m_reveal = new CheckBox(this);
    m_reveal->setObjectName("LoginReveal");
    layout->addWidget(m_reveal);
    m_error = new ElidedLabel(this);
    m_error->setObjectName("LoginError");
    auto policy = m_error->sizePolicy();
    policy.setRetainSizeWhenHidden(true);
    m_error->setSizePolicy(policy);
    m_error->setFixedHeight(m_error->fontMetrics().lineSpacing() + 2);
    m_error->hide();
    layout->addWidget(m_error);
    auto recolor=[this] { auto p=m_error->palette(); p.setColor(QPalette::WindowText,ThemeTokens::instance()->danger()); m_error->setPalette(p); };
    connect(ThemeTokens::instance(),&ThemeTokens::tokensChanged,this,recolor); recolor();
    auto* submit=new PushButton(this); submit->setObjectName("LoginSubmit"); submit->setAppearance(ButtonAppearance::Primary); m_submit=submit; layout->addWidget(submit); layout->addStretch();
    connect(m_reveal,&QCheckBox::toggled,this,[this](bool show) { m_password->setEchoMode(show?QLineEdit::Normal:QLineEdit::Password); });
    connect(m_account,&QLineEdit::returnPressed,this,[this] { m_password->setFocus(); });
    connect(m_password,&QLineEdit::returnPressed,this,&LoginWidget::submit);
    connect(m_submit,&QPushButton::clicked,this,&LoginWidget::submit);
    setFocusProxy(m_account);
    retranslateUi();
}

void LoginWidget::retranslateUi()
{
    findChild<QLabel*>("LoginTitle")->setText(tr("登录工作区"));
    findChild<QLabel*>("LoginHint")->setText(tr("使用工作区账号登录。"));
    findChild<QLabel*>("LoginAccountLabel")->setText(tr("账号(&A)"));
    findChild<QLabel*>("LoginPasswordLabel")->setText(tr("密码(&P)"));
    m_account->setAccessibleName(tr("账号"));
    m_password->setAccessibleName(tr("密码"));
    m_reveal->setText(tr("显示密码"));
    m_submit->setText(m_busy ? tr("正在登录…") : tr("登录"));
}

void LoginWidget::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) retranslateUi();
    if (event->type() == QEvent::FontChange) {
        findChild<QLabel*>("LoginTitle")->setFont(StyleMetrics::font(font(), StyleMetrics::TextRole::Heading));
        m_error->setFixedHeight(m_error->fontMetrics().lineSpacing() + 2);
    }
}
void LoginWidget::setAccount(const QString& account) { m_account->setText(account); }
QString LoginWidget::account() const { return m_account->text().trimmed(); }
void LoginWidget::setBusy(bool busy)
{
    m_busy=busy; m_account->setEnabled(!busy); m_password->setEnabled(!busy); m_reveal->setEnabled(!busy); m_submit->setEnabled(!busy); m_submit->setText(busy?tr("正在登录…"):tr("登录"));
    if(busy)m_reveal->setChecked(false);
}
void LoginWidget::setError(const QString& message) { showError(message,m_password); }
void LoginWidget::showError(const QString& message,QLineEdit* field)
{
    setBusy(false);
    m_error->setText(message);
    m_error->setToolTip(message.isEmpty() ? QString() : QStringLiteral("<qt>%1</qt>")
        .arg(message.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br/>"))));
    m_error->setVisible(!message.isEmpty());
    m_account->setAccessibleDescription(QString());
    m_password->setAccessibleDescription(QString());
    if(!message.isEmpty()) { field->setAccessibleDescription(message); field->setFocus(); field->selectAll(); }
}
void LoginWidget::clearPassword() { m_reveal->setChecked(false); m_password->clear(); }
void LoginWidget::submit()
{
    if(m_busy)return;
    if(account().isEmpty()) { showError(tr("请输入账号。"),m_account); return; }
    if(m_password->text().isEmpty()) { setError(tr("请输入密码。")); return; }
    setError(QString()); setBusy(true);
    emit authenticationRequested(account(),m_password->text());
}
}

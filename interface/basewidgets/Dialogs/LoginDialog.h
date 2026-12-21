#pragma once
#include <QMetaType>
#include <QPixmap>
#include <QString>
#include <basewidgets/Core/FramelessDialog.h>
#include <basewidgets/QtAdvancedUIExport.h>

class QCheckBox;
class QLabel;
class QResizeEvent;
class QShowEvent;
class QVBoxLayout;

namespace basewidgets {

class LineEdit;
class PushButton;

/** 可复用登录弹框：左侧品牌区 + 右侧账号/密码表单，不包含任何网络请求。
 * 业务接入方式与 Qt 习惯对应：
 * - 配置项：setProductName()/setLogo()/setBannerPixmap()/setCaptchaVisible() 等 setter；
 * - 事件：loginRequested()、passwordChangeRequested()、captchaRefreshRequested()；
 * - 回调：业务完成后调用 setBusy(false)/setError() 或 loginSucceeded()。
 * 显隐沿用 QDialog：show()/hide()/open()/exec()/setVisible()，本控件不另设可见属性。
 * 离线内网适配：不加载任何在线资源，不使用第三方人机校验或 OAuth；品牌图与验证码图
 * 由调用方从本地文件或本地生成后传入，接口地址与认证逻辑完全属于应用。
 * 控件只做必填校验，不验证账号、不保存密码、不记录日志；所有 API 在 GUI 线程调用。
 */
class ACSS_UI_EXPORT LoginDialog : public FramelessDialog {
    Q_OBJECT
public:
    /** 一次登录请求。password/captcha 原样传递，account 去除两端空白。 */
    struct Credentials {
        QString account;
        QString password;
        QString captcha;
        bool remember = false;
    };

    /** 业务错误关联的输入字段；隐藏的验证码字段回退到密码框。 */
    enum class Field { Account, Password, Captcha };

    explicit LoginDialog(QWidget* parent = nullptr);
    ~LoginDialog() override;

    /** 品牌区文字；空字符串隐藏对应标签。 */
    void setProductName(const QString& name);
    QString productName() const;
    void setTagline(const QString& text);
    QString tagline() const;
    /** 表单底部说明，默认提示认证由本地服务处理。 */
    void setFooterText(const QString& text);
    QString footerText() const;
    /** 本地 Logo；空 QPixmap 使用产品名首字绘制默认图形。 */
    void setLogo(const QPixmap& logo);
    QPixmap logo() const;
    /** 本地横幅图片；空 QPixmap 使用主题渐变色绘制。 */
    void setBannerPixmap(const QPixmap& pixmap);
    QPixmap bannerPixmap() const;
    /** 请求显示品牌区；窗口窄于 700 逻辑像素时自动隐藏，不改变此设置。 */
    void setBannerVisible(bool visible);
    bool isBannerVisible() const;
    bool isBannerRequested() const { return m_bannerRequested; }

    void setAccount(const QString& account);
    QString account() const;
    /** 清空密码并恢复隐藏显示；不影响账号与记住选项。 */
    void clearPassword();
    void setRememberVisible(bool visible);
    bool isRememberVisible() const;
    void setRemembered(bool remember);
    bool isRemembered() const;
    /** “修改密码”入口，默认显示；点击只发 passwordChangeRequested()。 */
    void setChangePasswordVisible(bool visible);
    bool isChangePasswordVisible() const;
    /** 本地验证码行，默认关闭。首次开启请求图片；重复配置及隐藏保留输入与图片。 */
    void setCaptchaVisible(bool visible);
    bool isCaptchaVisible() const;
    /** 设置本地生成的验证码图片；空图片显示占位文字并保持可点击刷新。 */
    void setCaptchaPixmap(const QPixmap& image);

    /** 等待认证结果：禁用输入并显示“正在登录…”，不关闭弹窗。 */
    void setBusy(bool busy);
    bool isBusy() const { return m_busy; }
    /** 显示业务错误，结束 busy 并把焦点移到关联字段；空字符串只清除错误。 */
    void setError(const QString& message, Field field = Field::Password);
    QString error() const { return m_errorText; }
    /** 清空账号、密码、验证码、错误与 busy；记住选项恢复未勾选。 */
    void reset();

public:
    /** Escape、标题栏 × 和 close() 正常结束对话框（FramelessDialog 的子类约定）。 */
    void reject() override;

public slots:
    /** 显式清空验证码输入并发出 captchaRefreshRequested()；不改变 busy。 */
    void refreshCaptcha();
    /** 认证成功：清除错误与敏感输入、结束 busy 并 accept()。 */
    void loginSucceeded();

signals:
    /** 必填校验通过后发出；调用方应在完成认证后调用 setBusy(false)/setError()/loginSucceeded()。 */
    void loginRequested(const basewidgets::LoginDialog::Credentials& credentials);
    /** 点击“修改密码”；由应用打开自己的改密流程。 */
    void passwordChangeRequested();
    /** 验证码需要本地生成或刷新；调用方随后调用 setCaptchaPixmap()。 */
    void captchaRefreshRequested();

protected:
    void showEvent(QShowEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void initUI();
    void submit();
    void applyState();
    void updateBannerVisibility();
    void updateBrand();
    void updateColors();
    LineEdit* fieldWidget(Field field) const;

private:
    QWidget* m_banner = nullptr;
    QLabel* m_bannerLogo = nullptr;
    QLabel* m_bannerTitle = nullptr;
    QLabel* m_bannerTagline = nullptr;
    QLabel* m_bannerFooter = nullptr;

    QWidget* m_formPanel = nullptr;
    QVBoxLayout* m_formLayout = nullptr;
    QLabel* m_formTitle = nullptr;
    QLabel* m_formSubtitle = nullptr;
    LineEdit* m_account = nullptr;
    LineEdit* m_password = nullptr;
    QCheckBox* m_remember = nullptr;
    QCheckBox* m_reveal = nullptr;
    QWidget* m_captchaHost = nullptr;
    LineEdit* m_captcha = nullptr;
    PushButton* m_captchaImage = nullptr;
    QLabel* m_error = nullptr;
    PushButton* m_submit = nullptr;
    PushButton* m_changePassword = nullptr;
    QLabel* m_footer = nullptr;

    QString m_productName;
    QString m_tagline;
    QString m_footerText;
    QString m_errorText;
    QPixmap m_logo;
    QPixmap m_bannerPixmap;
    bool m_bannerRequested = true;
    bool m_busy = false;
};

} // namespace basewidgets

Q_DECLARE_METATYPE(basewidgets::LoginDialog::Credentials)

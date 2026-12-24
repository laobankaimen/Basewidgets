#pragma once
#include <QDialog>
#include <QMetaType>
#include <QPoint>
#include <QPixmap>
#include <QString>
#include <basewidgets/QtAdvancedUIExport.h>

class QCheckBox;
class QLabel;
class QMouseEvent;
class QPushButton;
class QResizeEvent;
class QShowEvent;
class QScrollArea;
class QToolButton;
class QVBoxLayout;

namespace basewidgets {

class LineEdit;
class PushButton;

/** 可复用登录弹框：以本地全幅背景承载品牌和账号/密码表单，不包含任何网络请求。
 * 业务接入方式与 Qt 习惯对应：
 * - 配置项：setProductName()/setLogo()/setBannerPixmap() 以及各文本 setter；
 *   可直接替换项目名、Logo、背景、输入提示和操作文字，适配其他应用；
 * - 事件：loginRequested()、passwordChangeRequested()、captchaRefreshRequested()；
 * - 回调：业务完成后调用 setBusy(false)/setError() 或 loginSucceeded()。
 * 独立无标题栏 QDialog；空白及展示区域可拖动，无边缘缩放或最大化操作。
 * 显隐与模态沿用 QDialog：show()/hide()/open()/exec()/setWindowModality()。
 * 离线内网适配：不加载任何在线资源，不使用第三方人机校验或 OAuth；品牌图与验证码图
 * 由调用方从本地文件或本地生成后传入，接口地址与认证逻辑完全属于应用。
 * 控件只做必填校验，不验证账号、不保存密码、不记录日志；所有 API 在 GUI 线程调用。
 */
class ACSS_UI_EXPORT LoginDialog : public QDialog {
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
    /** 登录主标题；空字符串隐藏标题。 */
    void setLoginTitle(const QString& text);
    QString loginTitle() const;
    /** 输入框提示文字；不改变 accessibleName 和校验逻辑。 */
    void setAccountPlaceholder(const QString& text);
    QString accountPlaceholder() const;
    void setPasswordPlaceholder(const QString& text);
    QString passwordPlaceholder() const;
    void setCaptchaPlaceholder(const QString& text);
    QString captchaPlaceholder() const;
    /** 选项、验证码刷新、提交和改密入口文字。 */
    void setRememberText(const QString& text);
    QString rememberText() const;
    void setRevealText(const QString& text);
    QString revealText() const;
    void setCaptchaButtonText(const QString& text);
    QString captchaButtonText() const;
    void setSubmitText(const QString& text);
    QString submitText() const;
    void setBusyText(const QString& text);
    QString busyText() const;
    void setChangePasswordText(const QString& text);
    QString changePasswordText() const;
    /** 表单底部说明，默认提示认证由本地服务处理。 */
    void setFooterText(const QString& text);
    QString footerText() const;
    /** 本地品牌 Logo；空 QPixmap 使用 BaseWidgets 程序标识，业务应用可传入自己的图标。 */
    void setLogo(const QPixmap& logo);
    QPixmap logo() const;
    /** 登录背景图片；空 QPixmap 恢复随库提供的默认背景。 */
    void setBannerPixmap(const QPixmap& pixmap);
    QPixmap bannerPixmap() const;
    /** 显示登录背景图；隐藏时使用主题渐变背景，表单位置保持不变。 */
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
    /** “修改密码”默认显示。点击、聚焦后按空格或回车仅发 passwordChangeRequested()，不改变默认登录动作。 */
    void setChangePasswordVisible(bool visible);
    bool isChangePasswordVisible() const;
    /** 本地验证码行，默认关闭。首次开启请求图片；重复配置及隐藏保留输入与图片。 */
    void setCaptchaVisible(bool visible);
    bool isCaptchaVisible() const;
    /** 无边框、无悬浮底色的可点击图片；空图片显示占位文字，支持 Tab/Space 刷新。 */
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
    /** Escape、右上角 × 和 close() 取消并清理密码、验证码输入、错误和等待状态，保留账号及记住选项。 */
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
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    bool event(QEvent* event) override;

private:
    void initUI();
    void retranslateUi();
    void submit();
    void applyState();
    void updateBannerVisibility();
    void updateBrand();
    void updateColors();
    void updateTypography();
    LineEdit* fieldWidget(Field field) const;

private:
    QToolButton* m_closeButton = nullptr;
    QWidget* m_banner = nullptr;
    QLabel* m_bannerLogo = nullptr;
    QLabel* m_bannerTitle = nullptr;
    QLabel* m_accountLabel = nullptr;
    QLabel* m_passwordLabel = nullptr;

    QScrollArea* m_formScroll = nullptr;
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
    QPushButton* m_captchaImage = nullptr;
    QLabel* m_error = nullptr;
    PushButton* m_submit = nullptr;
    PushButton* m_changePassword = nullptr;
    QLabel* m_footer = nullptr;

    QString m_productName;
    QString m_tagline;
    QString m_loginTitle;
    QString m_accountPlaceholder;
    QString m_passwordPlaceholder;
    QString m_captchaPlaceholder;
    QString m_rememberText;
    QString m_revealText;
    QString m_captchaButtonText;
    QString m_submitText;
    QString m_busyText;
    QString m_changePasswordText;
    QString m_footerText;
    QString m_errorText;
    QPixmap m_logo;
    QPixmap m_bannerPixmap;
    bool m_bannerRequested = true;
    bool m_busy = false;
    bool m_autoSizing = false;
    bool m_centeredOnce = false;
    bool m_dragging = false;
    QPoint m_dragOffset;
};

} // namespace basewidgets

Q_DECLARE_METATYPE(basewidgets::LoginDialog::Credentials)

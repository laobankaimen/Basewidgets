#include <basewidgets/Dialogs/LoginDialog.h>
#include <basewidgets/Core/CustomTitleBar.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Inputs/LineEdit.h>
#include <basewidgets/Inputs/PushButton.h>
#include <basewidgets/Inputs/CheckBox.h>

#include <QCheckBox>
#include <QFontMetrics>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLinearGradient>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPixmap>
#include <QRadialGradient>
#include <QResizeEvent>
#include <QShowEvent>
#include <QToolButton>
#include <QVBoxLayout>

namespace basewidgets {
namespace {

/** 品牌区自绘背景：本地图片或主题渐变，不加载网络资源。 */
class LoginBanner final : public QWidget {
public:
    explicit LoginBanner(QWidget* parent = nullptr) : QWidget(parent) {}

    void setArtworkVisible(bool visible)
    {
        if (m_artworkVisible == visible) return;
        m_artworkVisible = visible;
        update();
    }

    void setBannerPixmap(const QPixmap& pixmap)
    {
        m_pixmap = pixmap;
        update();
    }
    QPixmap bannerPixmap() const { return m_pixmap; }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QColor base = ThemeTokens::instance()->primary().darker(130);
        QLinearGradient gradient(rect().topLeft(), rect().bottomRight());
        gradient.setColorAt(0.0, base.darker(150));
        gradient.setColorAt(0.55, base.darker(115));
        gradient.setColorAt(1.0, base.darker(200));
        painter.fillRect(rect(), gradient);

        const QPixmap source = !m_artworkVisible ? QPixmap()
            : (m_pixmap.isNull() ? QPixmap(QStringLiteral(":/basewidgets/login-background.png")) : m_pixmap);
        if (!source.isNull()) {
            const QPixmap scaled = source.scaled(size(), Qt::KeepAspectRatioByExpanding,
                                                    Qt::SmoothTransformation);
            painter.drawPixmap((width() - scaled.width()) / 2,
                               (height() - scaled.height()) / 2, scaled);
            return;
        }

        // 未提供图片时的默认背景：深色渐变 + 声呐环 + 弱波纹。
        QRadialGradient glow(QPointF(width() * 0.20, height() * 0.74), width() * 0.95);
        glow.setColorAt(0.0, QColor(base.red(), base.green(), base.blue(), 95));
        glow.setColorAt(1.0, Qt::transparent);
        painter.fillRect(rect(), glow);

        painter.setBrush(Qt::NoBrush);
        const QPointF center(width() * 0.18, height() * 0.76);
        for (int i = 1; i <= 5; ++i) {
            const qreal radius = width() * (0.14 + i * 0.16);
            painter.setPen(QPen(QColor(255, 255, 255, qMax(8, 32 - i * 5)), 1));
            painter.drawEllipse(center, radius, radius);
        }
        painter.setPen(QPen(QColor(255, 255, 255, 16), 1));
        for (int i = 0; i < 5; ++i) {
            const qreal y = height() * (0.56 + i * 0.08);
            QPainterPath path;
            path.moveTo(0, y);
            path.cubicTo(width() * 0.30, y - 18, width() * 0.62, y + 18, width(), y - 8);
            painter.drawPath(path);
        }
    }

private:
    QPixmap m_pixmap;
    bool m_artworkVisible = true;
};

QFont enlargedFont(const QFont& base, int deltaPoints)
{
    QFont font = base;
    if (font.pointSizeF() > 0) {
        font.setPointSizeF(font.pointSizeF() + deltaPoints);
    } else if (font.pixelSize() > 0) {
        font.setPixelSize(font.pixelSize() + qMax(1, deltaPoints * 4 / 3));
    }
    return font;
}

void applyTextColor(QWidget* widget, const QColor& color)
{
    QPalette palette = widget->palette();
    palette.setColor(QPalette::WindowText, color);
    palette.setColor(QPalette::ButtonText, color);
    widget->setPalette(palette);
}

void applyCheckBoxColors(QCheckBox* checkbox)
{
    if (!checkbox) return;
    QPalette palette = checkbox->palette();
    const QColor text(220, 230, 244);
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::Base, QColor(12, 24, 40));
    checkbox->setPalette(palette);
}

/** 无自定义 Logo 时用产品名首字画一个圆角标记，完全离线。 */
QPixmap defaultLogo(const QString& name, int size)
{
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(255, 255, 255, 90), 1));
    painter.setBrush(QColor(255, 255, 255, 40));
    painter.drawRoundedRect(QRectF(0.5, 0.5, size - 1, size - 1), size * 0.26, size * 0.26);
    QFont font = painter.font();
    font.setBold(true);
    font.setPointSizeF(qMax(10.0, size * 0.40));
    painter.setFont(font);
    painter.setPen(Qt::white);
    painter.drawText(QRect(0, 0, size, size), Qt::AlignCenter,
                     name.isEmpty() ? QStringLiteral("•") : name.left(1));
    return pixmap;
}

} // namespace

LoginDialog::LoginDialog(QWidget* parent)
    : FramelessDialog(false, parent)
{
    qRegisterMetaType<LoginDialog::Credentials>("basewidgets::LoginDialog::Credentials");
    setObjectName("LoginDialog");
    setTitle(tr("登录"));
    setMinimumSize(800, 472);
    initUI();
    resize(846, 499);
    setTitleBarOverlay(true);
    if (auto* bar = titleBar()) {
        bar->setTitleVisible(false);
        bar->setIconVisible(false);
        bar->setBackgroundVisible(false);
        bar->setButtonsVisible(false, false, true);
        if (auto* closeButton = bar->findChild<QToolButton*>(QStringLiteral("TitleBarCloseButton"))) {
            QPalette palette = closeButton->palette();
            palette.setColor(QPalette::ButtonText, QColor(242, 246, 252));
            palette.setColor(QPalette::BrightText, Qt::white);
            closeButton->setPalette(palette);
        }
    }
    connect(ThemeTokens::instance(), &ThemeTokens::tokensChanged, this, [this] {
        updateColors();
        if (m_banner) m_banner->update();
    });
    updateColors();
    applyState();
}

LoginDialog::~LoginDialog() = default;

void LoginDialog::initUI()
{
    auto* content = new QWidget;
    auto* root = new QGridLayout(content);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // The bundled artwork contains both the illustration and the dark form surface.
    auto* banner = new LoginBanner(content);
    m_banner = banner;
    m_banner->setObjectName("LoginDialogBanner");
    m_banner->setMinimumWidth(0);
    m_banner->setMaximumWidth(QWIDGETSIZE_MAX);
    m_banner->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    // 右侧表单：只做本地必填校验，认证请求通过 loginRequested 交给业务。
    m_formPanel = new QWidget(content);
    m_formPanel->setObjectName("LoginDialogForm");
    m_formPanel->setAutoFillBackground(false);
    m_formLayout = new QVBoxLayout(m_formPanel);
    m_formLayout->setContentsMargins(20, 17, 20, 15);
    m_formLayout->setSpacing(5);
    m_formLayout->addStretch(1);

    auto* brandRow = new QHBoxLayout;
    brandRow->setContentsMargins(0, 0, 0, 2);
    brandRow->setSpacing(10);
    m_bannerLogo = new QLabel(m_formPanel);
    m_bannerLogo->setObjectName("LoginDialogLogo");
    m_bannerLogo->setFixedSize(40, 40);
    brandRow->addWidget(m_bannerLogo, 0, Qt::AlignVCenter);
    m_bannerTitle = new QLabel(m_formPanel);
    m_bannerTitle->setTextFormat(Qt::PlainText);
    m_bannerTitle->setObjectName("LoginDialogProduct");
    m_bannerTitle->setWordWrap(true);
    QFont brandFont = m_bannerTitle->font();
    brandFont.setBold(true);
    m_bannerTitle->setFont(brandFont);
    brandRow->addWidget(m_bannerTitle, 1);
    m_formLayout->addLayout(brandRow);

    m_formTitle = new QLabel(tr("欢迎登录"), m_formPanel);
    m_formTitle->setObjectName("LoginDialogTitle");
    QFont formTitleFont = enlargedFont(m_formTitle->font(), 6);
    formTitleFont.setBold(true);
    m_formTitle->setFont(formTitleFont);
    m_formLayout->addWidget(m_formTitle);
    m_formSubtitle = new QLabel(tr("使用内网账号访问数据工作区"), m_formPanel);
    m_formSubtitle->setObjectName("LoginDialogSubtitle");
    m_formSubtitle->setWordWrap(true);
    m_formLayout->addWidget(m_formSubtitle);
    m_formLayout->addSpacing(3);

    m_accountLabel = new QLabel(tr("账号"), m_formPanel);
    m_accountLabel->setObjectName("LoginDialogAccountLabel");
    m_accountLabel->hide();
    m_formLayout->addWidget(m_accountLabel);

    m_account = new LineEdit(m_formPanel);
    m_account->setObjectName("LoginDialogAccount");
    m_account->setAccessibleName(tr("账号"));
    m_account->setPlaceholderText(tr("账号"));
    m_account->setClearButtonEnabled(true);
    m_account->setMinimumHeight(36);
    m_accountLabel->setBuddy(m_account);
    m_formLayout->addWidget(m_account);

    m_passwordLabel = new QLabel(tr("密码"), m_formPanel);
    m_passwordLabel->setObjectName("LoginDialogPasswordLabel");
    m_passwordLabel->hide();
    m_formLayout->addWidget(m_passwordLabel);

    m_password = new LineEdit(m_formPanel);
    m_password->setObjectName("LoginDialogPassword");
    m_password->setAccessibleName(tr("密码"));
    m_password->setPlaceholderText(tr("密码"));
    m_password->setEchoMode(QLineEdit::Password);
    m_password->setMinimumHeight(36);
    m_passwordLabel->setBuddy(m_password);
    m_formLayout->addWidget(m_password);

    auto* options = new QHBoxLayout;
    options->setContentsMargins(0, 0, 0, 0);
    options->setSpacing(8);
    m_remember = new CheckBox(tr("记住账号"), m_formPanel);
    m_remember->setObjectName("LoginDialogRemember");
    m_reveal = new CheckBox(tr("显示密码"), m_formPanel);
    m_reveal->setObjectName("LoginDialogReveal");
    options->addWidget(m_remember);
    options->addStretch(1);
    options->addWidget(m_reveal);
    m_formLayout->addLayout(options);

    // 本地验证码行：图片和校验值都由应用生成，控件不联网。
    m_captchaHost = new QWidget(m_formPanel);
    m_captchaHost->setObjectName("LoginDialogCaptchaRow");
    auto* captchaLayout = new QHBoxLayout(m_captchaHost);
    captchaLayout->setContentsMargins(0, 0, 0, 0);
    captchaLayout->setSpacing(8);
    m_captcha = new LineEdit(m_captchaHost);
    m_captcha->setObjectName("LoginDialogCaptcha");
    m_captcha->setAccessibleName(tr("验证码"));
    m_captcha->setPlaceholderText(tr("验证码"));
    m_captcha->setMaxLength(8);
    m_captcha->setMinimumHeight(36);
    m_captchaImage = new PushButton(m_captchaHost);
    m_captchaImage->setObjectName("LoginDialogCaptchaImage");
    m_captchaImage->setAccessibleName(tr("验证码图片，点击刷新"));
    m_captchaImage->setToolTip(tr("点击刷新本地验证码"));
    m_captchaImage->setAppearance(ButtonAppearance::Subtle);
    m_captchaImage->setFixedSize(100, 34);
    m_captchaImage->setText(tr("验证码"));
    captchaLayout->addWidget(m_captcha, 1);
    captchaLayout->addWidget(m_captchaImage);
    m_captchaHost->hide();
    m_formLayout->addWidget(m_captchaHost);

    m_error = new QLabel(m_formPanel);
    m_error->setObjectName("LoginDialogError");
    m_error->setTextFormat(Qt::PlainText);
    m_error->setWordWrap(true);
    m_error->setMinimumHeight(QFontMetrics(m_error->font()).height() + 2);
    m_formLayout->addWidget(m_error);

    m_submit = new PushButton(tr("登 录"), m_formPanel);
    m_submit->setObjectName("LoginDialogSubmit");
    m_submit->setAppearance(ButtonAppearance::Primary);
    m_submit->setMinimumHeight(40);
    m_submit->setDefault(true);
    m_formLayout->addWidget(m_submit);

    m_changePassword = new PushButton(tr("修改密码"), m_formPanel);
    m_changePassword->setObjectName("LoginDialogChangePassword");
    m_changePassword->setAppearance(ButtonAppearance::Subtle);
    m_formLayout->addWidget(m_changePassword, 0, Qt::AlignHCenter);

    m_footer = new QLabel(tr("离线内网环境 · 认证由本地服务处理"), m_formPanel);
    m_footer->setTextFormat(Qt::PlainText);
    m_footer->setObjectName("LoginDialogFooter");
    m_footer->setWordWrap(true);
    m_footer->setAlignment(Qt::AlignHCenter);
    m_formLayout->addWidget(m_footer);
    m_formLayout->addStretch(1);

    // Keep the source image intact as a full-window surface and place a readable,
    // bounded form over its dark right column.
    root->addWidget(m_banner, 0, 0);
    m_formPanel->raise();
    setContentWidget(content);

    connect(m_account, &QLineEdit::returnPressed, this, [this] { m_password->setFocus(); });
    connect(m_password, &QLineEdit::returnPressed, this, &LoginDialog::submit);
    connect(m_captcha, &QLineEdit::returnPressed, this, &LoginDialog::submit);
    connect(m_submit, &QPushButton::clicked, this, &LoginDialog::submit);
    connect(m_reveal, &QCheckBox::toggled, this, [this](bool visible) {
        m_password->setEchoMode(visible ? QLineEdit::Normal : QLineEdit::Password);
    });
    connect(m_changePassword, &QPushButton::clicked, this, &LoginDialog::passwordChangeRequested);
    connect(m_captchaImage, &QPushButton::clicked, this, &LoginDialog::refreshCaptcha);

    setTabOrder(m_account, m_password);
    setTabOrder(m_password, m_remember);
    setTabOrder(m_remember, m_reveal);
    setTabOrder(m_reveal, m_captcha);
    setTabOrder(m_captcha, m_captchaImage);
    setTabOrder(m_captchaImage, m_submit);
    setTabOrder(m_submit, m_changePassword);

    setProductName(tr("数据工作区"));
    setTagline(QString());
    setFooterText(QString());
    updateBannerVisibility();
}

void LoginDialog::setProductName(const QString& name)
{
    m_productName = name;
    updateBrand();
    updateBannerVisibility();
}

QString LoginDialog::productName() const { return m_productName; }

void LoginDialog::setTagline(const QString& text)
{
    m_tagline = text;
    updateBrand();
    updateBannerVisibility();
}

QString LoginDialog::tagline() const { return m_tagline; }

void LoginDialog::setFooterText(const QString& text)
{
    m_footerText = text;
    if (m_footer) {
        m_footer->setText(text);
        m_footer->setVisible(!text.isEmpty());
    }
    updateBannerVisibility();
}

QString LoginDialog::footerText() const { return m_footerText; }

void LoginDialog::setLogo(const QPixmap& logo)
{
    m_logo = logo;
    updateBrand();
}

QPixmap LoginDialog::logo() const { return m_logo; }

void LoginDialog::setBannerPixmap(const QPixmap& pixmap)
{
    m_bannerPixmap = pixmap;
    if (auto* banner = static_cast<LoginBanner*>(m_banner)) banner->setBannerPixmap(pixmap);
}

QPixmap LoginDialog::bannerPixmap() const { return m_bannerPixmap; }

void LoginDialog::setBannerVisible(bool visible)
{
    m_bannerRequested = visible;
    updateBannerVisibility();
}

bool LoginDialog::isBannerVisible() const
{
    return m_banner && m_banner->isVisible() && m_bannerRequested;
}

void LoginDialog::updateBannerVisibility()
{
    if (!m_banner || !m_formLayout) return;
    m_banner->setVisible(true);
    if (auto* banner = static_cast<LoginBanner*>(m_banner))
        banner->setArtworkVisible(m_bannerRequested);
    const int surfaceWidth = m_banner->width();
    const int surfaceHeight = m_banner->height();
    const int panelWidth = qBound(340, qMin(360, surfaceWidth / 2 - 50), 360);
    const int topInset = titleBar() ? titleBar()->height() + 8 : 24;
    const int availableHeight = qMax(1, surfaceHeight - topInset - 12);
    const int panelHeight = qMin(m_formLayout->sizeHint().height(), availableHeight);
    m_formPanel->resize(panelWidth, panelHeight);
    const int panelY = topInset + qMax(0, (availableHeight - panelHeight) / 2);
    // The bundled artwork's clear form area begins at x=450 of its 846px width.
    // Account for KeepAspectRatioByExpanding so the content stays centered in
    // that area if the window's aspect ratio changes.
    const QSize artworkSize = m_bannerPixmap.isNull() ? QSize(846, 499) : m_bannerPixmap.size();
    const qreal scale = qMax(surfaceWidth / qreal(artworkSize.width()),
                             surfaceHeight / qreal(artworkSize.height()));
    const qreal artworkLeft = (surfaceWidth - artworkSize.width() * scale) / 2.0;
    const int formAreaLeft = qBound(0, qRound(artworkLeft + artworkSize.width() * (450.0 / 846.0) * scale),
                                    surfaceWidth);
    const int panelX = formAreaLeft + (surfaceWidth - formAreaLeft - panelWidth) / 2;
    m_formPanel->move(qMax(0, panelX), panelY);
    m_formPanel->raise();
}

void LoginDialog::updateBrand()
{
    if (m_bannerTitle) {
        m_bannerTitle->setText(m_productName);
        m_bannerTitle->setVisible(!m_productName.isEmpty());
    }
    if (m_formSubtitle) {
        m_formSubtitle->setText(m_tagline);
        m_formSubtitle->setVisible(!m_tagline.isEmpty());
    }
    if (m_bannerLogo) {
        const qreal dpr = m_bannerLogo->devicePixelRatioF();
        const int side = qRound(m_bannerLogo->width() * dpr);
        const QPixmap source = m_logo.isNull() ? defaultLogo(m_productName, side) : m_logo;
        QPixmap scaled = source.scaled(QSize(side, side), Qt::KeepAspectRatio,
                                       Qt::SmoothTransformation);
        scaled.setDevicePixelRatio(dpr);
        m_bannerLogo->setPixmap(scaled);
    }
}

void LoginDialog::updateColors()
{
    const ThemeTokens* tokens = ThemeTokens::instance();
    if (m_bannerTitle) applyTextColor(m_bannerTitle, QColor(230, 238, 250));
    if (m_formTitle) applyTextColor(m_formTitle, QColor(248, 250, 255));
    if (m_formSubtitle) applyTextColor(m_formSubtitle, QColor(190, 202, 220));
    if (m_accountLabel) applyTextColor(m_accountLabel, QColor(220, 230, 244));
    if (m_passwordLabel) applyTextColor(m_passwordLabel, QColor(220, 230, 244));
    applyCheckBoxColors(m_remember);
    applyCheckBoxColors(m_reveal);
    if (m_footer) applyTextColor(m_footer, QColor(160, 176, 198));
    if (m_changePassword) applyTextColor(m_changePassword, QColor(190, 202, 220));
    if (m_error) applyTextColor(m_error, tokens->danger());
}

void LoginDialog::setAccount(const QString& account)
{
    if (m_account) m_account->setText(account);
}

QString LoginDialog::account() const
{
    return m_account ? m_account->text().trimmed() : QString();
}

void LoginDialog::clearPassword()
{
    if (!m_password) return;
    if (m_reveal) m_reveal->setChecked(false);
    m_password->clear();
    m_password->setEchoMode(QLineEdit::Password);
}

void LoginDialog::setRememberVisible(bool visible)
{
    if (!m_remember) return;
    m_remember->setVisible(visible);
}

bool LoginDialog::isRememberVisible() const
{
    return m_remember && !m_remember->isHidden();
}

void LoginDialog::setRemembered(bool remember)
{
    if (m_remember) m_remember->setChecked(remember);
}

bool LoginDialog::isRemembered() const
{
    return m_remember && m_remember->isChecked();
}

void LoginDialog::setChangePasswordVisible(bool visible)
{
    if (!m_changePassword) return;
    m_changePassword->setVisible(visible);
    updateBannerVisibility();
}

bool LoginDialog::isChangePasswordVisible() const
{
    return m_changePassword && !m_changePassword->isHidden();
}

void LoginDialog::setCaptchaVisible(bool visible)
{
    if (!m_captchaHost || isCaptchaVisible() == visible) return;
    m_captchaHost->setVisible(visible);
    updateBannerVisibility();
    // 仅首次启用请求图片；后续显隐保留图片和输入。显式刷新使用 refreshCaptcha。
    if (visible && !m_captchaHost->property("captchaRequested").toBool()) refreshCaptcha();
}

void LoginDialog::refreshCaptcha()
{
    m_captchaHost->setProperty("captchaRequested", true);
    m_captcha->clear();
    emit captchaRefreshRequested();
}

bool LoginDialog::isCaptchaVisible() const
{
    return m_captchaHost && !m_captchaHost->isHidden();
}

void LoginDialog::setCaptchaPixmap(const QPixmap& image)
{
    if (!m_captchaImage) return;
    if (image.isNull()) {
        m_captchaImage->setIcon(QIcon());
        m_captchaImage->setText(tr("验证码"));
    } else {
        m_captchaImage->setText(QString());
        m_captchaImage->setIcon(QIcon(image));
        m_captchaImage->setIconSize(QSize(88, 28));
    }
    m_captchaImage->setToolTip(tr("点击刷新本地验证码"));
}

void LoginDialog::setBusy(bool busy)
{
    m_busy = busy;
    applyState();
}

void LoginDialog::applyState()
{
    const bool enabled = !m_busy;
    for (QWidget* widget : {static_cast<QWidget*>(m_account),
                            static_cast<QWidget*>(m_password),
                            static_cast<QWidget*>(m_remember),
                            static_cast<QWidget*>(m_reveal),
                            static_cast<QWidget*>(m_captcha),
                            static_cast<QWidget*>(m_captchaImage),
                            static_cast<QWidget*>(m_submit),
                            static_cast<QWidget*>(m_changePassword)}) {
        if (widget) widget->setEnabled(enabled);
    }
    if (m_submit) m_submit->setText(m_busy ? tr("正在登录…") : tr("登 录"));
    if (m_busy && m_reveal) m_reveal->setChecked(false);
}

void LoginDialog::setError(const QString& message, Field field)
{
    m_errorText = message;
    if (m_error) {
        m_error->setText(message);
        m_error->setVisible(true);
    }
    updateBannerVisibility();
    for (LineEdit* edit : {m_account, m_password, m_captcha}) {
        if (edit) edit->setAccessibleDescription(QString());
    }
    if (message.isEmpty()) return;
    setBusy(false);
    if (auto* edit = fieldWidget(field)) {
        edit->setAccessibleDescription(message);
        edit->setFocus(Qt::OtherFocusReason);
        edit->selectAll();
    }
}

LineEdit* LoginDialog::fieldWidget(Field field) const
{
    switch (field) {
    case Field::Account: return m_account;
    case Field::Captcha: return isCaptchaVisible() ? m_captcha : m_password;
    case Field::Password:
    default: return m_password;
    }
}

void LoginDialog::reset()
{
    if (m_account) m_account->clear();
    if (m_captcha) m_captcha->clear();
    clearPassword();
    if (m_remember) m_remember->setChecked(false);
    setBusy(false);
    setError(QString());
}

void LoginDialog::submit()
{
    if (m_busy) return;
    const QString account = this->account();
    const QString password = m_password ? m_password->text() : QString();
    const QString captcha = isCaptchaVisible() && m_captcha ? m_captcha->text() : QString();
    if (account.isEmpty()) {
        setError(tr("请输入账号。"), Field::Account);
        return;
    }
    if (password.isEmpty()) {
        setError(tr("请输入密码。"), Field::Password);
        return;
    }
    if (isCaptchaVisible() && captcha.isEmpty()) {
        setError(tr("请输入验证码。"), Field::Captcha);
        return;
    }
    setError(QString());
    setBusy(true);
    Credentials credentials;
    credentials.account = account;
    credentials.password = password;
    credentials.captcha = captcha;
    credentials.remember = isRemembered();
    emit loginRequested(credentials);
}

void LoginDialog::reject()
{
    // FramelessDialog(false) 默认只发出 onDialogClosing()，不会结束窗口；
    // 登录框没有待提交编辑，标题栏 ×、Esc 和 close() 都应正常关闭。
    QDialog::reject();
}

void LoginDialog::loginSucceeded()
{
    setError(QString());
    setBusy(false);
    clearPassword();
    if (m_captcha) m_captcha->clear();
    accept();
}

void LoginDialog::showEvent(QShowEvent* event)
{
    FramelessDialog::showEvent(event);
    updateBannerVisibility();
    updateBrand();
    if (!m_account) return;
    if (m_account->text().isEmpty()) m_account->setFocus(Qt::OtherFocusReason);
    else if (m_password) m_password->setFocus(Qt::OtherFocusReason);
}

void LoginDialog::resizeEvent(QResizeEvent* event)
{
    FramelessDialog::resizeEvent(event);
    updateBannerVisibility();
}

void LoginDialog::changeEvent(QEvent* event)
{
    FramelessDialog::changeEvent(event);
    if (event->type() == QEvent::FontChange) {
        updateColors();
        if (m_error) m_error->setMinimumHeight(QFontMetrics(m_error->font()).height() + 2);
        updateBannerVisibility();
    }
}

} // namespace basewidgets

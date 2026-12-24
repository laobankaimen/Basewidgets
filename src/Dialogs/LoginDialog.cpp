#include <basewidgets/Dialogs/LoginDialog.h>
#include <basewidgets/Core/WindowPlacement.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Inputs/ElidedLabel.h>
#include <basewidgets/Inputs/LineEdit.h>
#include <basewidgets/Inputs/PushButton.h>
#include <basewidgets/Inputs/CheckBox.h>
#include <basewidgets/Inputs/ToolButton.h>

#include <QCheckBox>
#include <QAbstractButton>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPixmap>
#include <QRadialGradient>
#include <QResizeEvent>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QApplication>
#include <QShowEvent>
#include <QStyle>
#include <QToolButton>
#include <QTextDocument>
#include <QVBoxLayout>
#include <QWindow>
#include <qdrawutil.h>

#include "LoginControls_p.h"
#include "DialogTextLabel_p.h"
#include "../Core/ColorUtils_p.h"

namespace basewidgets {
namespace {

constexpr int brandWidth = 450;

Qt::WindowFlags loginWindowFlags()
{
    // X11 窗口管理器可能把模态 Dialog 固定在父窗口上，每次移动后又将它移回。
    // 普通顶层窗口仍由 QDialog::open() 管理模态和父子关系。
    const auto type = QGuiApplication::platformName() == QStringLiteral("xcb") ? Qt::Window : Qt::Dialog;
    return type | Qt::FramelessWindowHint | Qt::MSWindowsFixedSizeDialogHint;
}

// 未配置的文字随 LanguageChange 更新。调用方传入空 QString 时也应保留隐藏意图。
QString customText(const QString& value)
{
    return value.isNull() ? QStringLiteral("") : value;
}

QString plainToolTip(const QString& text)
{
    return Qt::mightBeRichText(text) ? QStringLiteral("<qt>%1</qt>").arg(text.toHtmlEscaped()) : text;
}

void applyTextColor(QWidget* widget, const QColor& color)
{
    QPalette palette = widget->palette();
    palette.setColor(QPalette::WindowText, color);
    palette.setColor(QPalette::ButtonText, color);
    widget->setPalette(palette);
}

void applyCheckBoxColors(QCheckBox* checkbox, const ThemeTokens* tokens)
{
    if (!checkbox || !tokens) return;
    QPalette palette = checkbox->palette();
    const QColor text = tokens->textPrimary();
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::Base, tokens->bgCtrl());
    checkbox->setPalette(palette);
}

} // namespace

LoginDialog::LoginDialog(QWidget* parent)
    : QDialog(parent, loginWindowFlags())
{
    qRegisterMetaType<LoginDialog::Credentials>("basewidgets::LoginDialog::Credentials");
    setObjectName("LoginDialog");
    setSizeGripEnabled(false);
    setMinimumSize(280, 240);
    initUI();
    resize(artworkWidth, artworkHeight);
    WindowPlacement::watch(this);
    connect(ThemeTokens::instance(), &ThemeTokens::tokensChanged, this, [this] {
        updateBrand();
        updateColors();
    });
    updateColors();
    applyState();
}

LoginDialog::~LoginDialog() = default;

void LoginDialog::initUI()
{
    // 以应用的常规字号为基准。像素字体的 pointSizeF() 为 -1。
    const QFont appFont = QApplication::font();
    setProperty("_bwBasePointSize", appFont.pixelSize() > 0 ? 12.0 : qMin(12.0, appFont.pointSizeF()));
    m_banner = new LoginBanner(this);
    m_banner->setObjectName("LoginDialogBanner");
    m_banner->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto* brandLayout = new QVBoxLayout(m_banner);
    auto* brandRow = new QHBoxLayout;
    brandRow->setSpacing(12);
    m_bannerLogo = new QLabel(m_banner);
    m_bannerLogo->setObjectName("LoginDialogLogo");
    m_bannerLogo->setFixedSize(40, 40);
    m_bannerLogo->setAlignment(Qt::AlignCenter);
    brandRow->addWidget(m_bannerLogo, 0, Qt::AlignVCenter);
    m_bannerTitle = new ElidedLabel(m_banner);
    m_bannerTitle->setObjectName("LoginDialogProduct");
    brandRow->addWidget(m_bannerTitle, 1);
    brandLayout->addLayout(brandRow);
    brandLayout->addStretch();

    m_formScroll = new QScrollArea(this);
    m_formScroll->setFrameShape(QFrame::NoFrame);
    m_formScroll->setAutoFillBackground(false);
    m_formScroll->setWidgetResizable(true);
    m_formScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_formScroll->viewport()->setAutoFillBackground(false);
    m_formPanel = new QWidget;
    m_formScroll->setWidget(m_formPanel);
    m_formPanel->setAutoFillBackground(false);
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget*, QWidget* now) {
        if (now && m_formPanel->isAncestorOf(now)) m_formScroll->ensureWidgetVisible(now, 0, 8);
    });
    m_formPanel->setObjectName("LoginDialogForm");
    m_formLayout = new QVBoxLayout(m_formPanel);
    m_formLayout->setContentsMargins(24, 6, 24, 6);

    auto* heading = new QVBoxLayout;
    heading->setSpacing(4);
    m_formTitle = new DialogTextLabel(QString(), m_formPanel);
    m_formTitle->setObjectName("LoginDialogTitle");
    heading->addWidget(m_formTitle);
    m_formSubtitle = new DialogTextLabel(QString(), m_formPanel);
    m_formSubtitle->setObjectName("LoginDialogSubtitle");
    heading->addWidget(m_formSubtitle);
    m_formLayout->addLayout(heading);
    m_formLayout->addSpacing(12);

    m_accountLabel = new QLabel(m_formPanel);
    m_accountLabel->setObjectName("LoginDialogAccountLabel");
    m_accountLabel->hide();
    m_formLayout->addWidget(m_accountLabel);

    m_account = new LoginField(Field::Account, m_formPanel);
    m_account->setObjectName("LoginDialogAccount");
    m_account->setClearButtonEnabled(true);
    m_accountLabel->setBuddy(m_account);
    m_formLayout->addWidget(m_account);

    m_passwordLabel = new QLabel(m_formPanel);
    m_passwordLabel->setObjectName("LoginDialogPasswordLabel");
    m_passwordLabel->hide();
    m_formLayout->addWidget(m_passwordLabel);

    m_password = new LoginField(Field::Password, m_formPanel);
    m_password->setObjectName("LoginDialogPassword");
    m_password->setEchoMode(QLineEdit::Password);
    m_passwordLabel->setBuddy(m_password);
    m_formLayout->addWidget(m_password);

    // 本地验证码行：图片和校验值都由应用生成，控件不联网。
    m_captchaHost = new QWidget(m_formPanel);
    m_captchaHost->setObjectName("LoginDialogCaptchaRow");
    auto* captchaLayout = new QHBoxLayout(m_captchaHost);
    captchaLayout->setContentsMargins(0, 0, 0, 0);
    captchaLayout->setSpacing(8);
    m_captcha = new LoginField(Field::Captcha, m_captchaHost);
    m_captcha->setObjectName("LoginDialogCaptcha");
    m_captcha->setMaxLength(8);
    m_captchaImage = new CaptchaImageButton(m_captchaHost);
    m_captchaImage->setObjectName("LoginDialogCaptchaImage");
    m_captchaImage->setFixedSize(100, 44);
    captchaLayout->addWidget(m_captcha, 1);
    captchaLayout->addWidget(m_captchaImage);
    m_captchaHost->hide();
    m_formLayout->addWidget(m_captchaHost);

    auto* options = new QHBoxLayout;
    options->setObjectName("LoginDialogOptions");
    options->setContentsMargins(0, 0, 0, 0);
    options->setSpacing(8);
    m_remember = new CheckBox(m_formPanel);
    m_remember->setObjectName("LoginDialogRemember");
    m_reveal = new CheckBox(m_formPanel);
    m_reveal->setObjectName("LoginDialogReveal");
    options->addWidget(m_remember,0,Qt::AlignLeading);
    options->addWidget(m_reveal,0,Qt::AlignLeading);
    m_formLayout->addLayout(options);

    auto* errorSlot=new QWidget(m_formPanel);
    errorSlot->setObjectName("LoginErrorSlot");
    auto* errorLayout=new QVBoxLayout(errorSlot);
    errorLayout->setContentsMargins(0,0,0,0);
    m_error = new ElidedLabel(errorSlot);
    m_error->setObjectName("LoginDialogError");
    m_error->setTextFormat(Qt::PlainText);
    // 隐藏时仍保留同一行高度，避免校验或异步认证结果推动输入和按钮。
    QSizePolicy errorPolicy = m_error->sizePolicy();
    errorPolicy.setRetainSizeWhenHidden(true);
    m_error->setSizePolicy(errorPolicy);
    m_error->setFixedHeight(QFontMetrics(m_error->font()).lineSpacing() + 2);
    m_error->hide();
    errorSlot->setFixedHeight(m_error->height());
    errorLayout->addWidget(m_error);
    m_formLayout->addWidget(errorSlot);

    m_submit = new PushButton(m_formPanel);
    m_submit->setObjectName("LoginDialogSubmit");
    m_submit->setAppearance(ButtonAppearance::Primary);
    m_submit->setMinimumHeight(44);
    m_submit->setDefault(true);
    m_formLayout->addSpacing(4);
    m_formLayout->addWidget(m_submit);

    m_changePassword = new TextActionButton(m_formPanel);
    m_changePassword->setObjectName("LoginDialogChangePassword");
    m_formLayout->addWidget(m_changePassword, 0, Qt::AlignHCenter);

    m_footer = new DialogTextLabel(QString(), m_formPanel);
    m_footer->setObjectName("LoginDialogFooter");
    m_footer->setAlignment(Qt::AlignHCenter);
    m_formLayout->addWidget(m_footer);

    updateTypography();

    // 展示文字与表单留白的鼠标事件交给弹窗，输入框和按钮自行处理。
    for (QLabel* label : findChildren<QLabel*>())
        label->setAttribute(Qt::WA_TransparentForMouseEvents);

    auto* closeButton = new ToolButton(this);
    m_closeButton = closeButton;
    closeButton->setObjectName("LoginDialogCloseButton");
    closeButton->setProperty("bwWindowControl", "close");
    closeButton->setAppearance(ButtonAppearance::Danger);
    closeButton->setAutoRaise(true);
    closeButton->setIconSize(QSize(20, 20));
    closeButton->setFixedSize(36, 36);
    closeButton->setFocusPolicy(Qt::StrongFocus);
    connect(closeButton, &QToolButton::clicked, this, &LoginDialog::reject);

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
    setTabOrder(m_password, m_captcha);
    setTabOrder(m_captcha, m_captchaImage);
    setTabOrder(m_captchaImage, m_remember);
    setTabOrder(m_remember, m_reveal);
    setTabOrder(m_reveal, m_submit);
    setTabOrder(m_submit, m_changePassword);

    retranslateUi();
}

void LoginDialog::retranslateUi()
{
    const QString title = tr("登录");
    if (windowTitle() == property("_bwDefaultTitle").toString()) setWindowTitle(title);
    setProperty("_bwDefaultTitle", title);
    m_accountLabel->setText(tr("账号"));
    m_passwordLabel->setText(tr("密码"));
    m_account->setAccessibleName(m_accountLabel->text());
    m_password->setAccessibleName(m_passwordLabel->text());
    m_captcha->setAccessibleName(tr("验证码"));
    m_account->setPlaceholderText(accountPlaceholder());
    m_password->setPlaceholderText(passwordPlaceholder());
    m_captcha->setPlaceholderText(captchaPlaceholder());
    m_captchaImage->setAccessibleName(tr("验证码图片，点击刷新"));
    if (m_captchaImage->icon().isNull()) m_captchaImage->setText(captchaButtonText());
    m_closeButton->setAccessibleName(tr("关闭"));
    m_closeButton->setToolTip(tr("关闭"));
    m_formTitle->setText(loginTitle());
    m_formTitle->setVisible(!loginTitle().isEmpty());
    m_footer->setText(footerText());
    m_footer->setVisible(!footerText().isEmpty());
    updateBrand();
    updateBannerVisibility();
}

void LoginDialog::setProductName(const QString& name)
{
    m_productName = customText(name);
    updateBrand();
    updateBannerVisibility();
}

QString LoginDialog::productName() const { return m_productName.isNull() ? tr("数据工作区") : m_productName; }

void LoginDialog::setTagline(const QString& text)
{
    m_tagline = customText(text);
    updateBrand();
    updateBannerVisibility();
}

QString LoginDialog::tagline() const { return m_tagline.isNull() ? tr("请使用您的工作区账号") : m_tagline; }

void LoginDialog::setLoginTitle(const QString& text)
{
    m_loginTitle = customText(text);
    if (m_formTitle) {
        m_formTitle->setText(text);
        m_formTitle->setVisible(!text.isEmpty());
    }
    updateBannerVisibility();
}

QString LoginDialog::loginTitle() const { return m_loginTitle.isNull() ? tr("欢迎登录") : m_loginTitle; }

void LoginDialog::setAccountPlaceholder(const QString& text)
{
    m_accountPlaceholder = customText(text);
    if (m_account) m_account->setPlaceholderText(text);
}

QString LoginDialog::accountPlaceholder() const { return m_accountPlaceholder.isNull() ? tr("请输入账号") : m_accountPlaceholder; }

void LoginDialog::setPasswordPlaceholder(const QString& text)
{
    m_passwordPlaceholder = customText(text);
    if (m_password) m_password->setPlaceholderText(text);
}

QString LoginDialog::passwordPlaceholder() const { return m_passwordPlaceholder.isNull() ? tr("请输入密码") : m_passwordPlaceholder; }

void LoginDialog::setCaptchaPlaceholder(const QString& text)
{
    m_captchaPlaceholder = customText(text);
    if (m_captcha) m_captcha->setPlaceholderText(text);
}

QString LoginDialog::captchaPlaceholder() const { return m_captchaPlaceholder.isNull() ? tr("验证码") : m_captchaPlaceholder; }

void LoginDialog::setRememberText(const QString& text)
{
    m_rememberText = customText(text);
    updateBannerVisibility();
}

QString LoginDialog::rememberText() const { return m_rememberText.isNull() ? tr("记住账号") : m_rememberText; }

void LoginDialog::setRevealText(const QString& text)
{
    m_revealText = customText(text);
    updateBannerVisibility();
}

QString LoginDialog::revealText() const { return m_revealText.isNull() ? tr("显示密码") : m_revealText; }

void LoginDialog::setCaptchaButtonText(const QString& text)
{
    m_captchaButtonText = customText(text);
    if (m_captchaImage && m_captchaImage->icon().isNull()) m_captchaImage->setText(text);
    updateBannerVisibility();
}

QString LoginDialog::captchaButtonText() const { return m_captchaButtonText.isNull() ? tr("点击刷新") : m_captchaButtonText; }

void LoginDialog::setSubmitText(const QString& text)
{
    m_submitText = customText(text);
    updateBannerVisibility();
}

QString LoginDialog::submitText() const { return m_submitText.isNull() ? tr("登 录") : m_submitText; }

void LoginDialog::setBusyText(const QString& text)
{
    m_busyText = customText(text);
    updateBannerVisibility();
}

QString LoginDialog::busyText() const { return m_busyText.isNull() ? tr("正在登录…") : m_busyText; }

void LoginDialog::setChangePasswordText(const QString& text)
{
    m_changePasswordText = customText(text);
    updateBannerVisibility();
}

QString LoginDialog::changePasswordText() const { return m_changePasswordText.isNull() ? tr("修改密码") : m_changePasswordText; }

void LoginDialog::setFooterText(const QString& text)
{
    m_footerText = customText(text);
    if (m_footer) {
        m_footer->setText(text);
        m_footer->setVisible(!text.isEmpty());
    }
    updateBannerVisibility();
}

QString LoginDialog::footerText() const { return m_footerText.isNull() ? tr("认证由本地服务处理") : m_footerText; }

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
    return m_banner && m_banner->isVisible() && m_bannerRequested && width()>=820;
}

void LoginDialog::updateBannerVisibility()
{
    if (!m_banner || !m_closeButton) return;
    const auto* screen = WindowPlacement::screenFor(parentWidget() && !isVisible() ? parentWidget() : this);
    const QRect available = screen ? screen->availableGeometry() : QRect(QPoint(), QSize(artworkWidth, artworkHeight));
    if (!m_autoSizing && (width()>available.width() || height()>available.height())) {
        m_autoSizing = true;
        resize(size().boundedTo(available.size()));
        m_autoSizing = false;
    }
    m_banner->setGeometry(rect());
    m_banner->show();
    const bool showBrand = m_bannerRequested && width() >= 820;
    static_cast<LoginBanner*>(m_banner)->setArtworkVisible(showBrand);
    m_bannerLogo->setVisible(showBrand);
    m_bannerTitle->setVisible(showBrand && !productName().isEmpty());
    const int formAreaLeft = showBrand ? qRound(width()*qreal(brandWidth)/artworkWidth) : 0;
    const int formAreaWidth = width() - formAreaLeft;
    m_banner->layout()->setContentsMargins(32,28,showBrand ? formAreaWidth+32 : 0,0);
    const int panelWidth = qMax(1,qMin(formAreaWidth-28,showBrand?560:760));
    const int contentWidth = qMax(1,panelWidth-48-style()->pixelMetric(QStyle::PM_ScrollBarExtent));
    // 先为输入区留出空间，再按本地化文字分配验证码刷新区域。
    const QFontMetrics captchaMetrics = m_captchaImage->fontMetrics();
    const int maxRefreshWidth = qMax(100, contentWidth - qMax(144, m_captcha->minimumSizeHint().width()) - 8);
    const int refreshWidth = qBound(100, captchaMetrics.horizontalAdvance(captchaButtonText()) + 12, maxRefreshWidth);
    m_captchaImage->setFixedSize(refreshWidth, qMax(44, captchaMetrics.height() + 8));
    m_captchaImage->setToolTip(m_captchaImage->icon().isNull() && !captchaButtonText().isEmpty()
                               ? plainToolTip(captchaButtonText()) : tr("刷新验证码"));
    auto* options = m_formPanel->findChild<QHBoxLayout*>("LoginDialogOptions");
    if (options) {
        const QFontMetrics fm(m_remember->font());
        const int optionNeed = fm.horizontalAdvance(rememberText())+fm.horizontalAdvance(revealText())+64;
        options->setDirection(optionNeed>contentWidth ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    }
    auto fitText = [contentWidth](QAbstractButton* button,const QString& text,int padding) {
        button->setMinimumWidth(0);
        button->setMaximumWidth(QWIDGETSIZE_MAX);
        button->setText(button->fontMetrics().elidedText(text,Qt::ElideMiddle,qMax(1,contentWidth-padding)));
        button->setToolTip(plainToolTip(text));
        button->setAccessibleName(text);
        if (qobject_cast<QCheckBox*>(button)) button->setMaximumWidth(button->sizeHint().width());
    };
    fitText(m_remember,rememberText(),32);
    fitText(m_reveal,revealText(),32);
    fitText(m_submit,m_busy?busyText():submitText(),32);
    fitText(m_changePassword,changePasswordText(),32);
    for (auto* label : {m_formTitle,m_formSubtitle,m_footer}) {
        label->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        label->setFixedHeight(qMax(label->fontMetrics().height(),label->heightForWidth(contentWidth)));
    }
    m_formLayout->setSpacing(8);
    m_formLayout->invalidate();
    const int contentHeight = m_formLayout->hasHeightForWidth()
        ? m_formLayout->heightForWidth(qMax(1,panelWidth-style()->pixelMetric(QStyle::PM_ScrollBarExtent)))
        : m_formLayout->sizeHint().height();
    m_formPanel->setMinimumHeight(contentHeight);
    const int topInset = m_closeButton->height()+14;
    const int targetHeight = qMin(available.height(),topInset+contentHeight+12);
    if (isVisible() && !m_autoSizing && height()<targetHeight) {
        m_autoSizing=true;
        resize(width(),targetHeight);
        m_autoSizing=false;
        m_banner->setGeometry(rect());
    }
    const int availableHeight = qMax(1,height()-topInset-12);
    const int panelHeight = qMin(contentHeight,availableHeight);
    m_formScroll->setGeometry(formAreaLeft+(formAreaWidth-panelWidth)/2,
                              topInset+(availableHeight-panelHeight)/2,panelWidth,panelHeight);
    m_closeButton->move(width()-m_closeButton->width()-10,10);
    if (isVisible() && !m_dragging && !available.contains(frameGeometry())) WindowPlacement::ensureVisible(this);
}

void LoginDialog::updateBrand()
{
    if (m_bannerTitle) {
        m_bannerTitle->setText(productName());
        m_bannerTitle->setVisible(m_bannerRequested && width()>=820 && !productName().isEmpty());
    }
    if (m_formSubtitle) {
        m_formSubtitle->setText(tagline());
        m_formSubtitle->setVisible(!tagline().isEmpty());
    }
    if (m_bannerLogo) {
        const qreal dpr = m_bannerLogo->devicePixelRatioF();
        const int side = qRound(m_bannerLogo->width() * dpr);
        QPixmap source = m_logo;
        if (source.isNull()) {
            const QIcon icon = StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(
                QStringLiteral(":/styles/themes/logo/logo.svg"));
            source = icon.pixmap(QSize(side, side));
            source.setDevicePixelRatio(1.0);
        }
        QPixmap scaled = source.scaled(QSize(side, side), Qt::KeepAspectRatio,
                                       Qt::SmoothTransformation);
        scaled.setDevicePixelRatio(dpr);
        m_bannerLogo->setPixmap(scaled);
    }
}

void LoginDialog::updateColors()
{
    const ThemeTokens* tokens = ThemeTokens::instance();
    if (m_bannerTitle) applyTextColor(m_bannerTitle, tokens->textPrimary());
    if (m_formTitle) applyTextColor(m_formTitle, tokens->textPrimary());
    if (m_formSubtitle) applyTextColor(m_formSubtitle, tokens->textSecondary());
    if (m_accountLabel) applyTextColor(m_accountLabel, tokens->textPrimary());
    if (m_passwordLabel) applyTextColor(m_passwordLabel, tokens->textPrimary());
    applyCheckBoxColors(m_remember, tokens);
    applyCheckBoxColors(m_reveal, tokens);
    if (m_footer) applyTextColor(m_footer, tokens->textSecondary());
    if (m_changePassword) {
        QColor ink = tokens->primary();
        for (int step = 1; step <= 10 && colorUtils::contrastRatio(ink, tokens->bg1()) < 4.5; ++step)
            ink = colorUtils::blend(tokens->primary(), tokens->textPrimary(), step / 10.0);
        applyTextColor(m_changePassword, ink);
    }
    if (m_error) applyTextColor(m_error, tokens->danger());
    if (m_closeButton) {
        QPalette palette = m_closeButton->palette();
        palette.setColor(QPalette::ButtonText, tokens->textPrimary());
        palette.setColor(QPalette::BrightText, tokens->textPrimary());
        m_closeButton->setPalette(palette);
    }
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
    updateBannerVisibility();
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
    m_captchaImage->setToolTip(image.isNull() && !captchaButtonText().isEmpty()
                               ? plainToolTip(captchaButtonText()) : tr("刷新验证码"));
    if (image.isNull()) {
        m_captchaImage->setIcon(QIcon());
        m_captchaImage->setText(captchaButtonText());
    } else {
        m_captchaImage->setText(QString());
        m_captchaImage->setIcon(QIcon(image));
        m_captchaImage->setIconSize(QSize(88, 28));
    }
}

void LoginDialog::setBusy(bool busy)
{
    if (m_busy==busy) return;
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
    if (m_submit) {
        const QString full=m_busy?busyText():submitText();
        m_submit->setText(m_submit->fontMetrics().elidedText(full,Qt::ElideMiddle,qMax(1,m_submit->width()-32)));
        m_submit->setToolTip(plainToolTip(full));
        m_submit->setAccessibleName(full);
    }
    if (m_busy && m_reveal) m_reveal->setChecked(false);
}

void LoginDialog::setError(const QString& message, Field field)
{
    m_errorText = message;
    if (m_error) {
        m_error->setText(message);
        // Tooltip 使用转义后的富文本容器，错误中的 HTML 形状字符串仍按原文展示。
        m_error->setToolTip(message.isEmpty() ? QString() : QStringLiteral("<qt>%1</qt>")
            .arg(message.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br/>"))));
        // 展示标签将鼠标事件透传给占位容器，悬停提示也挂在实际命中的容器上。
        m_error->parentWidget()->setToolTip(m_error->toolTip());
        m_error->setVisible(!message.isEmpty());
    }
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
    // 取消后同一实例可能被重新打开。单纯 hide() 仍保留正在编辑的表单。
    clearPassword();
    m_captcha->clear();
    setBusy(false);
    setError(QString());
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
    QDialog::showEvent(event);
    updateTypography();
    if (m_formLayout) m_formLayout->activate();
    updateBannerVisibility();
    updateBrand();
    updateBannerVisibility();
    if (!m_centeredOnce) {
        m_centeredOnce = true;
        WindowPlacement::centerOnParent(this);
    }
    if (!m_account) return;
    if (m_account->text().isEmpty()) m_account->setFocus(Qt::OtherFocusReason);
    else if (m_password) m_password->setFocus(Qt::OtherFocusReason);
}

void LoginDialog::resizeEvent(QResizeEvent* event)
{
    QDialog::resizeEvent(event);
    updateTypography();
    updateBannerVisibility();
}

void LoginDialog::changeEvent(QEvent* event)
{
    QDialog::changeEvent(event);
    if (event->type() == QEvent::FontChange) {
        updateTypography();
        updateColors();
        if (m_error) {
            const int h=QFontMetrics(m_error->font()).lineSpacing()+2;
            m_error->setFixedHeight(h);
            m_error->parentWidget()->setFixedHeight(h);
        }
        updateBannerVisibility();
    } else if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    } else if (event->type() == QEvent::ScreenChangeInternal) {
        updateBrand();
        updateBannerVisibility();
        if (m_banner) m_banner->update();
    }
}

void LoginDialog::updateTypography()
{
    if (!m_formTitle || !m_account) return;
    const qreal basePointSize = property("_bwBasePointSize").toReal();
    const QFont dialogFont = font();
    const auto scaled = [dialogFont, basePointSize](qreal points, QFont::Weight weight) {
        QFont result = dialogFont;
        if (dialogFont.pixelSize() > 0)
            result.setPixelSize(qMax(1, qRound(dialogFont.pixelSize() * points / 12.0)));
        else
            result.setPointSizeF(points * qBound<qreal>(0.75, dialogFont.pointSizeF() / basePointSize, 2.5));
        result.setWeight(weight);
        return result;
    };
    m_bannerTitle->setFont(scaled(14, QFont::DemiBold));
    m_formTitle->setFont(scaled(19, QFont::DemiBold));
    m_formSubtitle->setFont(scaled(10.5, QFont::Normal));
    m_account->setFont(scaled(10.5, QFont::Normal));
    m_password->setFont(scaled(10.5, QFont::Normal));
    m_captcha->setFont(scaled(10.5, QFont::Normal));
    m_remember->setFont(scaled(9.5, QFont::Normal));
    m_reveal->setFont(scaled(9.5, QFont::Normal));
    m_submit->setFont(scaled(11, QFont::DemiBold));
    m_changePassword->setFont(scaled(9.5, QFont::Medium));
    m_footer->setFont(scaled(9, QFont::Normal));
}

void LoginDialog::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        QDialog::mousePressEvent(event);
        return;
    }

    QWidget* child = childAt(event->pos());
    for (QWidget* current = child; current && current != this; current = current->parentWidget()) {
        if (qobject_cast<QLineEdit*>(current) || qobject_cast<QAbstractButton*>(current)) {
            QDialog::mousePressEvent(event);
            return;
        }
    }

    if (!isActiveWindow()) {
        raise();
        activateWindow();
    }
    const bool wayland = QGuiApplication::platformName().startsWith(QStringLiteral("wayland"));
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    if (wayland && windowHandle() && windowHandle()->startSystemMove()) {
        event->accept();
        return;
    }
#endif
    if (wayland) {
        // Wayland does not permit a client-side fallback move. Leave the press
        // untouched if the compositor declined the system handoff.
        QDialog::mousePressEvent(event);
        return;
    }
    // Qt keeps routing mouse events to the press receiver until release.
    // An explicit grab here can divert subsequent clicks from the form.
    m_dragging = true;
    m_dragOffset = event->globalPos() - frameGeometry().topLeft();
    event->accept();
}

void LoginDialog::mouseMoveEvent(QMouseEvent* event)
{
    if (m_dragging && (event->buttons() & Qt::LeftButton)) {
        move(event->globalPos() - m_dragOffset);
        event->accept();
        return;
    }
    m_dragging = false;
    QDialog::mouseMoveEvent(event);
}

void LoginDialog::mouseReleaseEvent(QMouseEvent* event)
{
    if (m_dragging && event->button() == Qt::LeftButton) {
        m_dragging = false;
        event->accept();
        return;
    }
    QDialog::mouseReleaseEvent(event);
}

bool LoginDialog::event(QEvent* event)
{
    if (event->type() == QEvent::UngrabMouse || event->type() == QEvent::WindowDeactivate ||
        event->type() == QEvent::Hide || event->type() == QEvent::Close)
        m_dragging = false;
    return QDialog::event(event);
}

} // namespace basewidgets

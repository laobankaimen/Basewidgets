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
#include <QShowEvent>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>
#include <qdrawutil.h>

namespace basewidgets {
namespace {

constexpr int artworkWidth = 846;
constexpr int artworkHeight = 499;
constexpr int brandWidth = 450;

Qt::WindowFlags loginWindowFlags()
{
    // X11 窗口管理器可能把模态 Dialog 固定在父窗口上，每次移动后又将它移回。
    // 普通顶层窗口仍由 QDialog::open() 管理模态和父子关系。
    const auto type = QGuiApplication::platformName() == QStringLiteral("xcb") ? Qt::Window : Qt::Dialog;
    return type | Qt::FramelessWindowHint | Qt::MSWindowsFixedSizeDialogHint;
}

// 图标只参与绘制，整个输入区域仍由 LineEdit 处理选区、清空和焦点。
class LoginField final : public LineEdit {
public:
    explicit LoginField(LoginDialog::Field field, QWidget* parent) : LineEdit(parent), m_field(field)
    {
        setMinimumHeight(44);
        updateMargins();
    }

protected:
    void changeEvent(QEvent* event) override
    {
        LineEdit::changeEvent(event);
        if (event->type() == QEvent::LayoutDirectionChange) updateMargins();
    }

    void paintEvent(QPaintEvent* event) override
    {
        LineEdit::paintEvent(event);
        const auto* tokens = ThemeTokens::instance();
        const QColor ink = !isEnabled() ? tokens->textDisabled()
                           : hasFocus() ? tokens->primary() : tokens->textSecondary();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(ink, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const QRect icon = QStyle::visualRect(layoutDirection(), rect(), QRect(12, (height() - 20) / 2, 20, 20));
        p.translate(icon.topLeft());
        switch (m_field) {
        case LoginDialog::Field::Account:
            p.drawEllipse(QPointF(10, 6), 3.5, 3.5);
            p.drawArc(QRectF(3.5, 12, 13, 11), 0, 180 * 16);
            break;
        case LoginDialog::Field::Password:
            p.drawRoundedRect(QRectF(3.5, 8.5, 13, 9), 2, 2);
            p.drawArc(QRectF(6, 2, 8, 10), 0, 180 * 16);
            p.drawLine(6, 7, 6, 8);
            p.drawLine(14, 7, 14, 8);
            p.drawLine(10, 12, 10, 14);
            break;
        case LoginDialog::Field::Captcha: {
            QPainterPath shield;
            shield.moveTo(10, 2);
            shield.lineTo(17, 5);
            shield.cubicTo(17, 12, 16, 15, 10, 18);
            shield.cubicTo(4, 15, 3, 12, 3, 5);
            shield.closeSubpath();
            p.drawPath(shield);
            p.drawPolyline(QPolygonF() << QPointF(7, 10) << QPointF(9, 12) << QPointF(13, 8));
            break;
        }
        }
    }

private:
    void updateMargins()
    {
        setTextMargins(isRightToLeft() ? 8 : 38, 0, isRightToLeft() ? 38 : 8, 0);
    }

    const LoginDialog::Field m_field;
};

// Keep native button input/accessibility, but paint only the supplied image.
// In particular, neither NativeStyle nor the platform style paints a button frame.
class CaptchaImageButton final : public QPushButton {
public:
    explicit CaptchaImageButton(QWidget* parent) : QPushButton(parent)
    {
        setAutoDefault(false);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::StrongFocus);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        if (!isEnabled()) painter.setOpacity(0.45);
        if (icon().isNull()) {
            painter.setPen(palette().color(QPalette::ButtonText));
            painter.drawText(rect(), Qt::AlignCenter, text());
        } else {
            const QSize imageSize = iconSize().boundedTo(size());
            const QRect target(QPoint((width() - imageSize.width()) / 2,
                                      (height() - imageSize.height()) / 2), imageSize);
            icon().paint(&painter, target, Qt::AlignCenter, QIcon::Normal);
        }
        // Keep keyboard focus discoverable without making hover/pressed states
        // look like a bordered web button.
        if (hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange)) {
            painter.setPen(ThemeTokens::instance()->borderLight());
            painter.drawLine(4, height() - 1, width() - 5, height() - 1);
        }
    }
};

/** 品牌区自绘背景：本地图片或主题渐变，不加载网络资源。 */
class LoginBanner final : public QWidget {
public:
    explicit LoginBanner(QWidget* parent = nullptr) : QWidget(parent)
    {
        setAttribute(Qt::WA_OpaquePaintEvent, true);
        connect(ThemeTokens::instance(), &ThemeTokens::tokensChanged, this, [this] {
            m_artwork = QPixmap();
            update();
        });
    }

    void setArtworkVisible(bool visible)
    {
        if (m_artworkVisible == visible) return;
        m_artworkVisible = visible;
        update();
    }

    void setBannerPixmap(const QPixmap& pixmap)
    {
        m_pixmap = squareCornerArtwork(pixmap);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const ThemeTokens* tokens = ThemeTokens::instance();
        const bool darkTheme = StyleManagerAdapter::instance()->isCurrentThemeDark();
        painter.fillRect(rect(), tokens->bg1());

        if (m_artworkVisible) {
            painter.setRenderHint(QPainter::SmoothPixmapTransform);
            if (!m_pixmap.isNull()) {
                const QSize scaled = m_pixmap.size().scaled(size(), Qt::KeepAspectRatioByExpanding);
                QRect target(QPoint(), scaled);
                target.moveCenter(rect().center());
                painter.drawPixmap(target, m_pixmap, m_pixmap.rect());
                return;
            }
            if (drawArtwork(painter, darkTheme)) return;
        }

        QLinearGradient gradient(rect().topLeft(), rect().bottomRight());
        gradient.setColorAt(0.0, tokens->bg1());
        gradient.setColorAt(0.55, tokens->bg0());
        gradient.setColorAt(1.0, tokens->bg2());
        painter.fillRect(rect(), gradient);

        // 无图时将强调色集中在品牌一侧，保留表单与主题底色的对比度。
        const QPointF center(width() * 0.18, height() * 0.76);
        QRadialGradient glow(center, width() * 0.58);
        QColor accent = tokens->primary();
        accent.setAlpha(darkTheme ? 52 : 26);
        glow.setColorAt(0.0, accent);
        glow.setColorAt(1.0, Qt::transparent);
        painter.fillRect(rect(), glow);

        for (int i = 1; i <= 5; ++i) {
            const qreal radius = width() * (0.14 + i * 0.16);
            accent.setAlpha((darkTheme ? 36 : 24) - 4 * i);
            painter.setPen(QPen(accent, 1));
            painter.drawEllipse(center, radius, radius);
        }
        accent.setAlpha(darkTheme ? 18 : 10);
        painter.setPen(QPen(accent, 1));
        for (int i = 0; i < 5; ++i) {
            const qreal y = height() * (0.56 + i * 0.08);
            QPainterPath path;
            path.moveTo(0, y);
            path.cubicTo(width() * 0.30, y - 18, width() * 0.62, y + 18, width(), y - 8);
            painter.drawPath(path);
        }
    }

private:
    bool drawArtwork(QPainter& painter, bool darkTheme)
    {
        // 只在尺寸、DPI 或主题变化时栅格化，避免拖动重绘时反复解析整幅 SVG。
        const qreal scale = qreal(width()) / artworkWidth;
        const qreal pixels = scale * painter.device()->devicePixelRatioF();
        const QSize size(qRound(artworkWidth * pixels), qRound(artworkHeight * pixels));
        if (m_artwork.size() != size) {
            const QIcon artwork = StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(darkTheme
                ? QStringLiteral(":/styles/themes/common/login/background-dark.svg")
                : QStringLiteral(":/styles/themes/common/login/background-light.svg"));
            if (artwork.isNull()) return false;
            m_artwork = QPixmap(size);
            m_artwork.fill(Qt::transparent);
            QPainter render(&m_artwork);
            artwork.paint(&render, m_artwork.rect());
        }

        // 两套插画的主要图形位于 y=110..419。验证码或多行提示增加高度时，
        // 只拉伸上方留白和底部背景，保持图形比例和左右分区位置。
        constexpr int top = 110;
        constexpr int bottom = 80;
        const int space = qMax(120, height() - qRound((artworkHeight - top - bottom) * scale));
        const int header = space * top / (top + bottom);
        qDrawBorderPixmap(&painter, rect(), QMargins(0, header, 0, space - header),
                          m_artwork, m_artwork.rect(), QMargins(0, qRound(top * pixels), 0, qRound(bottom * pixels)));
        return true;
    }

    static QPixmap squareCornerArtwork(const QPixmap& source)
    {
        if (source.isNull() || !source.hasAlphaChannel()) return source;

        const QImage original = source.toImage().convertToFormat(QImage::Format_ARGB32);
        QImage square = original.copy();
        const int cornerExtent = qBound(8, qMin(original.width(), original.height()) / 80, 16);
        const int searchExtent = cornerExtent;
        const int width = original.width();
        const int height = original.height();
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (original.pixelColor(x, y).alpha() == 255) continue;
                const bool inCorner = (x < cornerExtent && y < cornerExtent) ||
                    (x >= width - cornerExtent && y < cornerExtent) ||
                    (x < cornerExtent && y >= height - cornerExtent) ||
                    (x >= width - cornerExtent && y >= height - cornerExtent);
                if (!inCorner) continue;

                int bestDistance = searchExtent * searchExtent + 1;
                QColor nearest;
                for (int dy = -searchExtent; dy <= searchExtent; ++dy) {
                    for (int dx = -searchExtent; dx <= searchExtent; ++dx) {
                        const int sampleX = x + dx;
                        const int sampleY = y + dy;
                        if (sampleX < 0 || sampleY < 0 || sampleX >= width || sampleY >= height ||
                            original.pixelColor(sampleX, sampleY).alpha() != 255) continue;
                        const int distance = dx * dx + dy * dy;
                        if (distance < bestDistance) {
                            bestDistance = distance;
                            nearest = original.pixelColor(sampleX, sampleY);
                        }
                    }
                }
                if (nearest.isValid()) square.setPixelColor(x, y, nearest);
            }
        }

        QPixmap result = QPixmap::fromImage(square);
        result.setDevicePixelRatio(source.devicePixelRatio());
        return result;
    }

    QPixmap m_pixmap;
    QPixmap m_artwork;
    bool m_artworkVisible = true;
};

QFont fontAtSize(const QFont& base, qreal pointSize, QFont::Weight weight)
{
    QFont font = base;
    font.setPointSizeF(pointSize);
    font.setWeight(weight);
    return font;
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
    setWindowTitle(tr("登录"));
    setSizeGripEnabled(false);
    setMinimumSize(800, 472);
    m_loginTitle = tr("欢迎登录");
    m_accountPlaceholder = tr("请输入账号");
    m_passwordPlaceholder = tr("请输入密码");
    m_captchaPlaceholder = tr("验证码");
    m_rememberText = tr("记住账号");
    m_revealText = tr("显示密码");
    m_captchaButtonText = tr("点击刷新");
    m_submitText = tr("登 录");
    m_busyText = tr("正在登录…");
    m_changePasswordText = tr("修改密码");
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
    m_bannerTitle->setFont(fontAtSize(m_bannerTitle->font(), 14, QFont::DemiBold));
    brandRow->addWidget(m_bannerTitle, 1);
    brandLayout->addLayout(brandRow);
    brandLayout->addStretch();

    m_formPanel = new QWidget(this);
    m_formPanel->setObjectName("LoginDialogForm");
    m_formLayout = new QVBoxLayout(m_formPanel);
    m_formLayout->setContentsMargins(24, 6, 24, 6);

    auto* heading = new QVBoxLayout;
    heading->setSpacing(4);
    m_formTitle = new QLabel(m_loginTitle, m_formPanel);
    m_formTitle->setObjectName("LoginDialogTitle");
    m_formTitle->setTextFormat(Qt::PlainText);
    m_formTitle->setWordWrap(true);
    m_formTitle->setFont(fontAtSize(m_formTitle->font(), 19, QFont::DemiBold));
    heading->addWidget(m_formTitle);
    m_formSubtitle = new QLabel(m_formPanel);
    m_formSubtitle->setObjectName("LoginDialogSubtitle");
    m_formSubtitle->setTextFormat(Qt::PlainText);
    m_formSubtitle->setWordWrap(true);
    m_formSubtitle->setFont(fontAtSize(m_formSubtitle->font(), 10.5, QFont::Normal));
    heading->addWidget(m_formSubtitle);
    m_formLayout->addLayout(heading);
    m_formLayout->addSpacing(12);

    m_accountLabel = new QLabel(tr("账号"), m_formPanel);
    m_accountLabel->setObjectName("LoginDialogAccountLabel");
    m_accountLabel->hide();
    m_formLayout->addWidget(m_accountLabel);

    m_account = new LoginField(Field::Account, m_formPanel);
    m_account->setObjectName("LoginDialogAccount");
    m_account->setAccessibleName(tr("账号"));
    m_account->setPlaceholderText(m_accountPlaceholder);
    m_account->setClearButtonEnabled(true);
    m_account->setFont(fontAtSize(m_account->font(), 10.5, QFont::Normal));
    m_accountLabel->setBuddy(m_account);
    m_formLayout->addWidget(m_account);

    m_passwordLabel = new QLabel(tr("密码"), m_formPanel);
    m_passwordLabel->setObjectName("LoginDialogPasswordLabel");
    m_passwordLabel->hide();
    m_formLayout->addWidget(m_passwordLabel);

    m_password = new LoginField(Field::Password, m_formPanel);
    m_password->setObjectName("LoginDialogPassword");
    m_password->setAccessibleName(tr("密码"));
    m_password->setPlaceholderText(m_passwordPlaceholder);
    m_password->setEchoMode(QLineEdit::Password);
    m_password->setFont(fontAtSize(m_password->font(), 10.5, QFont::Normal));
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
    m_captcha->setAccessibleName(tr("验证码"));
    m_captcha->setPlaceholderText(m_captchaPlaceholder);
    m_captcha->setMaxLength(8);
    m_captcha->setFont(fontAtSize(m_captcha->font(), 10.5, QFont::Normal));
    m_captchaImage = new CaptchaImageButton(m_captchaHost);
    m_captchaImage->setObjectName("LoginDialogCaptchaImage");
    m_captchaImage->setAccessibleName(tr("验证码图片，点击刷新"));
    m_captchaImage->setToolTip(tr("刷新验证码"));
    m_captchaImage->setFixedSize(100, 44);
    m_captchaImage->setText(m_captchaButtonText);
    captchaLayout->addWidget(m_captcha, 1);
    captchaLayout->addWidget(m_captchaImage);
    m_captchaHost->hide();
    m_formLayout->addWidget(m_captchaHost);

    auto* options = new QHBoxLayout;
    options->setContentsMargins(0, 0, 0, 0);
    options->setSpacing(8);
    m_remember = new CheckBox(m_rememberText, m_formPanel);
    m_remember->setObjectName("LoginDialogRemember");
    m_reveal = new CheckBox(m_revealText, m_formPanel);
    m_reveal->setObjectName("LoginDialogReveal");
    m_remember->setFont(fontAtSize(m_remember->font(), 9.5, QFont::Normal));
    m_reveal->setFont(fontAtSize(m_reveal->font(), 9.5, QFont::Normal));
    options->addWidget(m_remember);
    options->addStretch(1);
    options->addWidget(m_reveal);
    m_formLayout->addLayout(options);

    m_error = new QLabel(m_formPanel);
    m_error->setObjectName("LoginDialogError");
    m_error->setTextFormat(Qt::PlainText);
    m_error->setWordWrap(true);
    m_error->setMinimumHeight(QFontMetrics(m_error->font()).height() + 2);
    m_error->hide();
    m_formLayout->addWidget(m_error);

    m_submit = new PushButton(m_submitText, m_formPanel);
    m_submit->setObjectName("LoginDialogSubmit");
    m_submit->setAppearance(ButtonAppearance::Primary);
    m_submit->setFont(fontAtSize(m_submit->font(), 11, QFont::DemiBold));
    m_submit->setMinimumHeight(44);
    m_submit->setDefault(true);
    m_formLayout->addSpacing(4);
    m_formLayout->addWidget(m_submit);

    m_changePassword = new PushButton(m_changePasswordText, m_formPanel);
    m_changePassword->setObjectName("LoginDialogChangePassword");
    m_changePassword->setAppearance(ButtonAppearance::Subtle);
    m_changePassword->setFont(fontAtSize(m_changePassword->font(), 9.5, QFont::Medium));
    m_formLayout->addWidget(m_changePassword, 0, Qt::AlignHCenter);

    m_footer = new QLabel(m_formPanel);
    m_footer->setTextFormat(Qt::PlainText);
    m_footer->setObjectName("LoginDialogFooter");
    m_footer->setWordWrap(true);
    m_footer->setAlignment(Qt::AlignHCenter);
    m_footer->setFont(fontAtSize(m_footer->font(), 9, QFont::Normal));
    m_formLayout->addWidget(m_footer);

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
    closeButton->setAccessibleName(tr("关闭"));
    closeButton->setToolTip(tr("关闭"));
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

    setProductName(tr("数据工作区"));
    setTagline(tr("请使用您的工作区账号"));
    setFooterText(tr("认证由本地服务处理"));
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

void LoginDialog::setLoginTitle(const QString& text)
{
    m_loginTitle = text;
    if (m_formTitle) {
        m_formTitle->setText(text);
        m_formTitle->setVisible(!text.isEmpty());
    }
    updateBannerVisibility();
}

QString LoginDialog::loginTitle() const { return m_loginTitle; }

void LoginDialog::setAccountPlaceholder(const QString& text)
{
    m_accountPlaceholder = text;
    if (m_account) m_account->setPlaceholderText(text);
}

QString LoginDialog::accountPlaceholder() const { return m_accountPlaceholder; }

void LoginDialog::setPasswordPlaceholder(const QString& text)
{
    m_passwordPlaceholder = text;
    if (m_password) m_password->setPlaceholderText(text);
}

QString LoginDialog::passwordPlaceholder() const { return m_passwordPlaceholder; }

void LoginDialog::setCaptchaPlaceholder(const QString& text)
{
    m_captchaPlaceholder = text;
    if (m_captcha) m_captcha->setPlaceholderText(text);
}

QString LoginDialog::captchaPlaceholder() const { return m_captchaPlaceholder; }

void LoginDialog::setRememberText(const QString& text)
{
    m_rememberText = text;
    if (m_remember) m_remember->setText(text);
    updateBannerVisibility();
}

QString LoginDialog::rememberText() const { return m_rememberText; }

void LoginDialog::setRevealText(const QString& text)
{
    m_revealText = text;
    if (m_reveal) m_reveal->setText(text);
    updateBannerVisibility();
}

QString LoginDialog::revealText() const { return m_revealText; }

void LoginDialog::setCaptchaButtonText(const QString& text)
{
    m_captchaButtonText = text;
    if (m_captchaImage && m_captchaImage->icon().isNull()) m_captchaImage->setText(text);
    updateBannerVisibility();
}

QString LoginDialog::captchaButtonText() const { return m_captchaButtonText; }

void LoginDialog::setSubmitText(const QString& text)
{
    m_submitText = text;
    if (m_submit && !m_busy) m_submit->setText(text);
    updateBannerVisibility();
}

QString LoginDialog::submitText() const { return m_submitText; }

void LoginDialog::setBusyText(const QString& text)
{
    m_busyText = text;
    if (m_submit && m_busy) m_submit->setText(text);
    updateBannerVisibility();
}

QString LoginDialog::busyText() const { return m_busyText; }

void LoginDialog::setChangePasswordText(const QString& text)
{
    m_changePasswordText = text;
    if (m_changePassword) m_changePassword->setText(text);
    updateBannerVisibility();
}

QString LoginDialog::changePasswordText() const { return m_changePasswordText; }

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
    if (!m_banner || !m_closeButton) return;
    m_banner->setGeometry(rect());
    m_banner->setVisible(true);
    if (auto* banner = static_cast<LoginBanner*>(m_banner))
        banner->setArtworkVisible(m_bannerRequested);
    const int surfaceWidth = m_banner->width();
    const int surfaceHeight = m_banner->height();
    const int formAreaLeft = qRound(surfaceWidth * qreal(brandWidth) / artworkWidth);
    const int formAreaWidth = surfaceWidth - formAreaLeft;
    m_banner->layout()->setContentsMargins(32, 28, formAreaWidth + 32, 0);
    const int panelWidth = qBound(340, formAreaWidth - 28, 360);
    const int topInset = m_closeButton->height() + 14;
    int bottomInset = 28;
    const auto formHeight = [this, panelWidth] {
        return m_formLayout->hasHeightForWidth()
            ? m_formLayout->heightForWidth(panelWidth) : m_formLayout->sizeHint().height();
    };
    m_formLayout->setSpacing(12);
    // 标题或副标题在显示后改变时，先刷新嵌套布局的换行度量。
    m_formLayout->activate();
    int contentHeight = formHeight();
    const int requiredHeight = topInset + contentHeight + bottomInset;
    if (isVisible() && !m_autoSizing && surfaceHeight < requiredHeight) {
        QScreen* screen = windowHandle() ? windowHandle()->screen() : QGuiApplication::primaryScreen();
        const int screenHeight = screen ? screen->availableGeometry().height() - 8 : requiredHeight;
        const int targetHeight = qMin(requiredHeight, qMax(height(), screenHeight));
        if (targetHeight > height()) {
            m_autoSizing = true;
            resize(width(), targetHeight);
            m_autoSizing = false;
            return;
        }
    }
    // 缩放后工作区不够高时，先收紧留白，避免裁掉标题或验证码输入框。
    if (surfaceHeight < requiredHeight) {
        bottomInset = 8;
        m_formLayout->setSpacing(4);
        contentHeight = formHeight();
    }
    const int availableHeight = qMax(1, surfaceHeight - topInset - bottomInset);
    const int panelHeight = qMin(contentHeight, availableHeight);
    const int panelY = topInset + (availableHeight - panelHeight) / 2;
    const int panelX = formAreaLeft + (formAreaWidth - panelWidth) / 2;
    m_formPanel->setGeometry(panelX, panelY, panelWidth, panelHeight);
    m_closeButton->move(width() - m_closeButton->width() - 10, 10);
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
    if (m_changePassword) applyTextColor(m_changePassword, tokens->primary());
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
        m_captchaImage->setText(m_captchaButtonText);
    } else {
        m_captchaImage->setText(QString());
        m_captchaImage->setIcon(QIcon(image));
        m_captchaImage->setIconSize(QSize(88, 28));
    }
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
    if (m_submit) m_submit->setText(m_busy ? m_busyText : m_submitText);
    if (m_busy && m_reveal) m_reveal->setChecked(false);
}

void LoginDialog::setError(const QString& message, Field field)
{
    m_errorText = message;
    if (m_error) {
        m_error->setText(message);
        m_error->setVisible(!message.isEmpty());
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
    updateBannerVisibility();
    updateBrand();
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
    updateBannerVisibility();
}

void LoginDialog::changeEvent(QEvent* event)
{
    QDialog::changeEvent(event);
    if (event->type() == QEvent::FontChange) {
        updateColors();
        if (m_error) m_error->setMinimumHeight(QFontMetrics(m_error->font()).height() + 2);
        updateBannerVisibility();
    } else if (event->type() == QEvent::ScreenChangeInternal) {
        updateBrand();
        updateBannerVisibility();
        if (m_banner) m_banner->update();
    }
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

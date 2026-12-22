#pragma once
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
#include <QShowEvent>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>
#include <qdrawutil.h>

namespace basewidgets { namespace {
constexpr int artworkWidth=846;
constexpr int artworkHeight=499;
// 图标只参与绘制，整个输入区域仍由 LineEdit 处理选区、清空和焦点。
class LoginField final : public LineEdit {
public:
    explicit LoginField(LoginDialog::Field field, QWidget* parent) : LineEdit(parent), m_field(field)
    {
        setMinimumHeight(44);
        updateMargins();
    }

protected:
    void keyPressEvent(QKeyEvent* event) override
    {
        // returnPressed 已处理跳转或提交，不再让 QDialog 激活默认按钮。
        LineEdit::keyPressEvent(event);
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
            event->accept();
    }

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

}}

/*
 * Author: zhoutao@zkhx.com
 * Date: 2025-12-25
 */
#include <basewidgets/Core/FramelessDialog.h>
#include <basewidgets/Core/WindowPlacement.h>
#include <basewidgets/Core/CustomTitleBar.h>
#include <basewidgets/Inputs/ToolButton.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Core/ThemeTokens.h>

#include <QCursor>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHoverEvent>
#include <QMouseEvent>
#include <QApplication>
#include <QHideEvent>
#include <QDialogButtonBox>
#include <QStyle>
#include <QPainter>
#include <QPaintEvent>
#include <QGraphicsDropShadowEffect>
#include <QRegion>
#include <QResizeEvent>
#include <QPushButton>
#include <QShowEvent>
#include <QTimer>
#include <QWindow>
#include <QScreen>
#include <QGuiApplication>
#include <QPointer>

#include "basewidgets/Containers/Frame.h"

#ifdef Q_OS_WIN
#include "FramelessChrome_p.h"
#include <windows.h>
#include <winuser.h>
#include <windowsx.h>
#include <dwmapi.h>

#pragma comment (lib,"Dwmapi.lib")
#pragma comment (lib,"user32.lib")
#endif

using namespace acss;
namespace basewidgets {

FramelessDialog::FramelessDialog(bool popDialog, QWidget* parent)
    : QDialog(parent),isPopDialog(popDialog)
{
    // Frameless and styled
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::Dialog);
    setAttribute(Qt::WA_StyledBackground, true);
    setAutoFillBackground(true);
    // Modal dialogs need normal activation on Wayland as well as X11/Windows.
    // Do not suppress normal activation when the compositor returns from a native drag.
    initUI();
    WindowPlacement::watch(this);
    updateSurfacePalette();
    connect(ThemeTokens::instance(),&ThemeTokens::tokensChanged,this,&FramelessDialog::updateSurfacePalette);
}

FramelessDialog::FramelessDialog(QWidget* parent)
    : FramelessDialog(true, parent)
{
}

FramelessDialog::~FramelessDialog()
{
    installResizeFilter(false);
}

void FramelessDialog::updateSurfacePalette()
{
    // Window role is inherited by the title/content/footer. This keeps one continuous
    // dialog surface while Base remains available for input fields and item views.
    QPalette surface=ThemeTokens::instance()->palette();
    surface.setColor(QPalette::Window,ThemeTokens::instance()->bg1());
    setPalette(surface);
    update();
}

void FramelessDialog::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.fillRect(rect(),palette().window());
    // Draw inside a reserved logical-pixel inset; child backgrounds cannot cover the border.
    painter.setPen(QPen(ThemeTokens::instance()->border(),1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(rect()).adjusted(.5,.5,-.5,-.5));
    if (btnBox && btnBox->parentWidget()->isVisible()) {
        const int y=btnBox->parentWidget()->mapTo(this,QPoint()).y();
        painter.setPen(ThemeTokens::instance()->borderLight());
        painter.drawLine(16,y,width()-17,y);
    }
}

void FramelessDialog::changeEvent(QEvent* event)
{
    QDialog::changeEvent(event);
    if (event->type()==QEvent::WindowStateChange)
        if (auto* title=qobject_cast<CustomTitleBar*>(m_titleBar)) title->updateForWindowState();
}

void FramelessDialog::showEvent(QShowEvent* event)
{
    if (!m_centeredOnce) {
        m_centeredOnce=true;
        if(layout())layout()->activate();
        WindowPlacement::centerOnParent(this);
    }
    installResizeFilter(m_resizeable);
    if (isTitleBarOverlay()) {
        m_titleBar->setGeometry(0, 0, width(), m_titleBar->height());
        m_titleBar->raise();
    }
    QDialog::showEvent(event);
}

void FramelessDialog::resizeEvent(QResizeEvent* event)
{
    QDialog::resizeEvent(event);
    if (isTitleBarOverlay() && m_titleBar) {
        m_titleBar->setGeometry(0, 0, width(), m_titleBar->height());
        m_titleBar->raise();
    }
}

void FramelessDialog::hideEvent(QHideEvent* event)
{
    installResizeFilter(false);
    QDialog::hideEvent(event);
}

void FramelessDialog::initUI()
{
    // 自定义标题栏（包含最小化/最大化/关闭、拖动/停靠）
    auto* customTitleBar = new CustomTitleBar(this);
    customTitleBar->attachToWindow(this);
    customTitleBar->setProfile(CustomTitleBar::Profile::Dialog);
    // 对话框：仅显示关闭按钮，禁用双击放大
    customTitleBar->setButtonsVisible(false, false, true);
    customTitleBar->setDoubleClickToToggleEnabled(false);

    // 设置标题栏
    m_titleBar = customTitleBar;

    // Content host
    m_contentHost = new QWidget(this);
    m_contentHost->setProperty("bwMsgContainer", QVariant(true));
    m_contentHost->setProperty("msgContainer", QVariant(true));

    // Main layout
    mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(1, 1, 1, 1);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(m_titleBar);
    mainLayout->addWidget(m_contentHost, 1);
    //dialog buttons
    if(isPopDialog) {
        auto btnWidget = new QFrame(this);
        btnWidget->setProperty("bwDialogFooter", QVariant(true));
        btnBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel,this);
        btnBox->setObjectName("dialogBtnBox");
        btnBox->setContentsMargins(0,0,0,0);
        // Explicitly clear standard icons too: a platform theme may have initialized
        // them before style polishing. Caller-created icon buttons are untouched.
        for (auto* button : btnBox->buttons()) button->setIcon(QIcon());
        if (auto* okBtn = btnBox->button(QDialogButtonBox::Ok)) {
            okBtn->setText(QObject::tr("确定"));
            okBtn->setProperty("bwPrimary", QVariant(true));
            okBtn->setProperty("primary", QVariant(true));
        }
        if (auto* cancelBtn = btnBox->button(QDialogButtonBox::Cancel)) cancelBtn->setText(QObject::tr("取消"));
        QObject::connect(btnBox, &QDialogButtonBox::accepted, this, &FramelessDialog::okButtonClicked);
        QObject::connect(btnBox, &QDialogButtonBox::rejected, this, &FramelessDialog::cancelButtonClicked);
        auto* btnLayout = new QVBoxLayout(btnWidget);
        btnLayout->setContentsMargins(12, 8, 12, 8);
        btnLayout->addWidget(btnBox);
        mainLayout->addWidget(btnWidget);
    }

    // Default sizing to avoid too small dialogs
    setMinimumSize(380, 240);
}

CustomTitleBar* FramelessDialog::titleBar() const { return qobject_cast<CustomTitleBar*>(m_titleBar); }

void FramelessDialog::setTitleBarOverlay(bool enabled)
{
    if (!mainLayout || !m_titleBar || !m_contentHost || isTitleBarOverlay() == enabled) return;
    setProperty("titleBarOverlay", enabled);
    if (enabled) {
        mainLayout->removeWidget(m_titleBar);
        if (auto* contentLayout = m_contentHost->layout()) contentLayout->setContentsMargins(0, 0, 0, 0);
        m_titleBar->setGeometry(0, 0, width(), m_titleBar->height());
        m_titleBar->show();
        m_titleBar->raise();
    } else {
        mainLayout->insertWidget(0, m_titleBar);
        if (auto* contentLayout = m_contentHost->layout()) contentLayout->setContentsMargins(12, 12, 12, 0);
        m_titleBar->show();
    }
    if (layout()) layout()->activate();
}

bool FramelessDialog::isTitleBarOverlay() const
{
    return property("titleBarOverlay").toBool();
}

void FramelessDialog::setTitle(const QString& title)
{
    setWindowTitle(title);
}

void FramelessDialog::setDialogModality(Modality modality)
{
    if (modality == Modality::ApplicationModal) setWindowModality(Qt::ApplicationModal);
    else if (modality == Modality::WindowModal) setWindowModality(Qt::WindowModal);
    else setWindowModality(Qt::NonModal);
}

FramelessDialog::Modality FramelessDialog::dialogModality() const
{
    switch (windowModality()) {
    case Qt::ApplicationModal: return Modality::ApplicationModal;
    case Qt::WindowModal: return Modality::WindowModal;
    default: return Modality::NonModal;
    }
}

void FramelessDialog::showWithModality(Modality modality)
{
    // show() 本身不阻塞，按当前 windowModality 生效；exec() 才是阻塞入口。
    setDialogModality(modality);
    show();
}

void FramelessDialog::setContentWidget(QWidget* widget)
{
    if (!m_contentHost || widget == m_contentWidget) return;
    auto* layout = m_contentHost->layout();
    if (!layout) {
        layout = new QVBoxLayout(m_contentHost);
        layout->setContentsMargins(isTitleBarOverlay() ? 0 : 12,
                                   isTitleBarOverlay() ? 0 : 12,
                                   isTitleBarOverlay() ? 0 : 12, 0);
    }
    if (m_contentWidget) {
        layout->removeWidget(m_contentWidget);
        m_contentWidget->hide();
        m_contentWidget->deleteLater();
    }
    m_contentWidget = widget;
    if (widget) {
        layout->addWidget(widget);
        widget->show();
    }
}

void FramelessDialog::setResizeable(bool canResize) {
    m_resizeable = canResize;
    if (auto* customTitleBar = qobject_cast<CustomTitleBar*>(m_titleBar)) {
        customTitleBar->setButtonsVisible(canResize, canResize, true);
        customTitleBar->setDoubleClickToToggleEnabled(canResize);
    }
    setSizeGripEnabled(canResize);
#ifdef Q_OS_WIN
    // 需要 WS_THICKFRAME，系统才会在 HTLEFT/HTBOTTOMRIGHT 后执行缩放。
    HWND hwnd = reinterpret_cast<HWND>(winId());
    LONG style = GetWindowLong(hwnd, GWL_STYLE);
    style = canResize ? (style | WS_THICKFRAME) : (style & ~WS_THICKFRAME);
    SetWindowLong(hwnd, GWL_STYLE, style);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
#endif
    installResizeFilter(canResize && isVisible());
    if (!canResize) updateResizeCursor(EdgeNone);
}

void FramelessDialog::installResizeFilter(bool active)
{
#ifdef Q_OS_WIN
    // Windows 由 WM_NCHITTEST 返回 HTLEFT/HTBOTTOMRIGHT 等交给系统缩放。
    Q_UNUSED(active);
#else
    if (active == m_resizeFilterInstalled) return;
    m_resizeFilterInstalled = active;
    if (active) {
        // 子控件需要 WA_Hover 才能收到 HoverMove；新建控件在 Polish 时补上。
        setMouseTracking(true);
        for (auto* child : findChildren<QWidget*>())
            if (child->window()==this) child->setAttribute(Qt::WA_Hover);
        if (qApp) qApp->installEventFilter(this);
    } else {
        if (qApp) qApp->removeEventFilter(this);
        finishResize();
    }
#endif
}

FramelessDialog::ResizeEdge FramelessDialog::resizeEdgeAt(const QPoint& position) const
{
    if (!rect().contains(position) || !m_resizeable || isMaximized() || isFullScreen()) return EdgeNone;
    const bool horizontal = minimumWidth() < maximumWidth();
    const bool vertical = minimumHeight() < maximumHeight();
    int edge = EdgeNone;
    if (horizontal && position.x() < m_borderWidth) edge |= EdgeLeft;
    if (horizontal && position.x() >= width() - m_borderWidth) edge |= EdgeRight;
    if (vertical && position.y() < m_borderWidth) edge |= EdgeTop;
    if (vertical && position.y() >= height() - m_borderWidth) edge |= EdgeBottom;
    return ResizeEdge(edge);
}

void FramelessDialog::updateResizeCursor(ResizeEdge edge)
{
    const bool left = edge & EdgeLeft, right = edge & EdgeRight;
    const bool top = edge & EdgeTop, bottom = edge & EdgeBottom;
    if ((top && left) || (bottom && right)) setCursor(Qt::SizeFDiagCursor);
    else if ((top && right) || (bottom && left)) setCursor(Qt::SizeBDiagCursor);
    else if (left || right) setCursor(Qt::SizeHorCursor);
    else if (top || bottom) setCursor(Qt::SizeVerCursor);
    else unsetCursor();
}

bool FramelessDialog::handleResizePress(const QPoint& globalPos)
{
    const ResizeEdge edge = resizeEdgeAt(mapFromGlobal(globalPos));
    if (edge == EdgeNone) return false;
    m_resizeEdge = edge;
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    if (windowHandle()) {
        Qt::Edges edges;
        if (edge & EdgeLeft) edges |= Qt::LeftEdge;
        if (edge & EdgeRight) edges |= Qt::RightEdge;
        if (edge & EdgeTop) edges |= Qt::TopEdge;
        if (edge & EdgeBottom) edges |= Qt::BottomEdge;
        if (windowHandle()->startSystemResize(edges)) return true;
    }
#endif
    if (QGuiApplication::platformName().startsWith("wayland")) return false;
    // 不支持系统缩放的 X11 环境：自行记录起点，拖动时改几何。
    m_resizing = true;
    m_resizeStartPos = globalPos;
    m_resizeStartGeometry = geometry();
    grabMouse();
    return true;
}

void FramelessDialog::finishResize()
{
    const bool grabbed=m_resizing && QWidget::mouseGrabber()==this;
    m_resizing=false;
    m_resizeEdge=EdgeNone;
    if (grabbed) releaseMouse();
    updateResizeCursor(EdgeNone);
}

bool FramelessDialog::eventFilter(QObject* watched, QEvent* event)
{
    auto* widget = qobject_cast<QWidget*>(watched);
    if (!widget || widget->window()!=this) return QDialog::eventFilter(watched,event);
    const auto type=event->type();
    if (m_resizing && ((widget==this && (type==QEvent::UngrabMouse || type==QEvent::Hide
        || type==QEvent::WindowDeactivate || type==QEvent::WindowStateChange))
        || (type==QEvent::MouseMove && !(static_cast<QMouseEvent*>(event)->buttons() & Qt::LeftButton)))) {
        finishResize();
        return false;
    }
    if (type==QEvent::Polish) widget->setAttribute(Qt::WA_Hover);
    if (!m_resizeable || isMaximized() || isFullScreen()) return QDialog::eventFilter(watched,event);
    switch (event->type()) {
    case QEvent::HoverMove: {
        if (m_resizing) break;
        const auto* hover = static_cast<QHoverEvent*>(event);
        // Qt5 的 QHoverEvent 没有 globalPos，用控件局部坐标换算。
        updateResizeCursor(resizeEdgeAt(mapFromGlobal(widget->mapToGlobal(hover->pos()))));
        break;
    }
    case QEvent::Leave:
        if (!m_resizing && widget == this) {
            const QPoint global = QCursor::pos();
            if (!rect().contains(mapFromGlobal(global))) updateResizeCursor(EdgeNone);
        }
        break;
    case QEvent::MouseButtonPress: {
        auto* mouse = static_cast<QMouseEvent*>(event);
        if (mouse->button() == Qt::LeftButton && handleResizePress(mouse->globalPos())) return true;
        break;
    }
    case QEvent::MouseMove: {
        auto* mouse = static_cast<QMouseEvent*>(event);
        if (m_resizing) {
            const QPoint delta = mouse->globalPos() - m_resizeStartPos;
            QRect geometry = m_resizeStartGeometry;
            const QSize min = minimumSize().expandedTo(minimumSizeHint());
            if (m_resizeEdge & EdgeLeft)
                geometry.setLeft(m_resizeStartGeometry.right() - qBound(min.width(), m_resizeStartGeometry.width()-delta.x(), maximumWidth()) + 1);
            if (m_resizeEdge & EdgeRight)
                geometry.setWidth(qBound(min.width(), m_resizeStartGeometry.width()+delta.x(), maximumWidth()));
            if (m_resizeEdge & EdgeTop)
                geometry.setTop(m_resizeStartGeometry.bottom() - qBound(min.height(), m_resizeStartGeometry.height()-delta.y(), maximumHeight()) + 1);
            if (m_resizeEdge & EdgeBottom)
                geometry.setHeight(qBound(min.height(), m_resizeStartGeometry.height()+delta.y(), maximumHeight()));
            setGeometry(geometry);
            return true;
        }
        updateResizeCursor(resizeEdgeAt(mapFromGlobal(mouse->globalPos())));
        break;
    }
    case QEvent::MouseButtonRelease:
        if (m_resizing && static_cast<QMouseEvent*>(event)->button()==Qt::LeftButton) {
            finishResize();
            return true;
        }
        break;
    default:
        break;
    }
    return QDialog::eventFilter(watched, event);
}

void FramelessDialog::setCustomDialogBtn(bool showOK, bool showCancel, bool okHighLight) {
    if(!isPopDialog) return;
    QPushButton* okBtn = btnBox->button(QDialogButtonBox::Ok);
    if(okBtn) {
        okBtn->setVisible(showOK);
        okBtn->setDefault(showOK);
        okBtn->setAutoDefault(showOK);
        okBtn->setProperty("bwPrimary", okHighLight);
        okBtn->setProperty("primary", okHighLight);
    }
    QPushButton* cancelBtn = btnBox->button(QDialogButtonBox::Cancel);
    if(cancelBtn)  cancelBtn->setVisible(showCancel);
}

void FramelessDialog::setFramelessWindowState(FramelessWindowState state)
{
    // Use the same Qt path for every platform; avoid hand-written X11 state messages.
    switch (state) {
    case Maximized: showMaximized(); break;
    case Minimized: showMinimized(); break;
    case FullScreen: showFullScreen(); break;
    case Normal: showNormal(); break;
    }
}

#ifdef Q_OS_WIN
bool FramelessDialog::nativeEvent(const QByteArray &eventType, void *message, NativeEventResult *result) {
    MSG* msg = framelessChrome::message(message);

    switch (msg->message)
    {
    case WM_NCCALCSIZE:
        return framelessChrome::handleNcCalcSize(msg, isFullScreen(), result);
    case WM_NCLBUTTONDBLCLK:
        if (framelessChrome::handleCaptionDoubleClick(msg, titleBar(), result)) return true;
        return QDialog::nativeEvent(eventType,message,result);
    case WM_NCHITTEST:
        if (framelessChrome::handleDialogResizeHitTest(msg, msg->hwnd, this, m_resizeable, m_borderWidth, result))
            return true;
        return framelessChrome::handleTitleBarHitTest(msg, msg->hwnd, this, titleBar(), true, result);
    default:
        return QDialog::nativeEvent(eventType, message, result);
    }
}

#endif
    void FramelessDialog::reject() {
        if (isPopDialog)
            QDialog::reject();
        else
            Q_EMIT onDialogClosing();
    }
} // namespace basewidgets

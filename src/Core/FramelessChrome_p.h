// Private Win32 helpers shared by FramelessWidgetWindow and FramelessDialog.
#ifndef BASEWIDGETS_FRAMELESSCHROME_P_H
#define BASEWIDGETS_FRAMELESSCHROME_P_H

#ifdef Q_OS_WIN

#include <basewidgets/Core/BaseWidgetInterface.h>
#include <basewidgets/Core/CustomTitleBar.h>
#include <QWidget>
#include <windows.h>
#include <windowsx.h>

namespace basewidgets {
namespace framelessChrome {

/** Qt 5.11.1 passes a MSG**; other Qt 5 versions pass MSG*. */
inline MSG* message(void* message)
{
#if (QT_VERSION == QT_VERSION_CHECK(5, 11, 1))
    return *reinterpret_cast<MSG**>(message);
#else
    return reinterpret_cast<MSG*>(message);
#endif
}

/** Keep the maximized client area inside the target monitor's work area. */
inline bool handleNcCalcSize(MSG* msg, bool fullScreen, NativeEventResult* result)
{
    // wParam==FALSE supplies RECT, not NCCALCSIZE_PARAMS.
    RECT* client = msg->wParam
        ? &reinterpret_cast<NCCALCSIZE_PARAMS*>(msg->lParam)->rgrc[0]
        : reinterpret_cast<RECT*>(msg->lParam);
    if (IsZoomed(msg->hwnd) && !fullScreen) {
        MONITORINFO monitor = {};
        monitor.cbSize = sizeof(monitor);
        if (GetMonitorInfo(MonitorFromWindow(msg->hwnd, MONITOR_DEFAULTTONEAREST), &monitor))
            *client = monitor.rcWork;
    }
    *result = 0;
    return true;
}

/** Suppress the system double-click caption command when the custom title bar owns it. */
inline bool handleCaptionDoubleClick(MSG* msg, CustomTitleBar* titleBar, NativeEventResult* result)
{
    if (msg->wParam == HTCAPTION && titleBar && !titleBar->doubleClickToToggleEnabled()) {
        *result = 0;
        return true;
    }
    return false;
}

/** 对话框四边/四角缩放命中；返回 true 表示已设置 HTLEFT/HTBOTTOMRIGHT 等结果。 */
inline bool handleDialogResizeHitTest(MSG* msg, HWND hwnd, QWidget* window,
                                      bool resizeable, int borderWidth, NativeEventResult* result)
{
    if (!resizeable || IsZoomed(hwnd) || IsIconic(hwnd)) return false;
    POINT clientPoint{GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam)};
    ScreenToClient(hwnd, &clientPoint);
    RECT client = {};
    if (!GetClientRect(hwnd, &client)) return false;
    const int border = qMax(1, qRound(borderWidth * window->devicePixelRatioF()));
    const bool left = clientPoint.x < border;
    const bool right = clientPoint.x >= client.right - border;
    const bool top = clientPoint.y < border;
    const bool bottom = clientPoint.y >= client.bottom - border;
    if (top && left) *result = HTTOPLEFT;
    else if (top && right) *result = HTTOPRIGHT;
    else if (bottom && left) *result = HTBOTTOMLEFT;
    else if (bottom && right) *result = HTBOTTOMRIGHT;
    else if (left) *result = HTLEFT;
    else if (right) *result = HTRIGHT;
    else if (top) *result = HTTOP;
    else if (bottom) *result = HTBOTTOM;
    else return false;
    return true;
}

/** Map the title bar area to HTCAPTION. clientWhenMiss keeps dialogs fully client-only. */
inline bool handleTitleBarHitTest(MSG* msg, HWND hwnd, QWidget* window, CustomTitleBar* titleBar,
                                  bool clientWhenMiss, NativeEventResult* result)
{
    if (titleBar) {
        // Convert native global -> native client -> Qt local. Dividing a global
        // desktop origin by DPR breaks on negative/mixed-scale secondary screens.
        POINT clientPoint{GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam)};
        ScreenToClient(hwnd, &clientPoint);
        const qreal dpr = window->devicePixelRatioF();
        const QPoint titlePos = titleBar->mapFrom(window, QPoint(qRound(clientPoint.x / dpr),
                                                                 qRound(clientPoint.y / dpr)));
        if (!titleBar->isDraggableAt(titlePos)) {
            *result = HTCLIENT;
            return true;
        }
        if (titleBar->rect().contains(titlePos)) {
            *result = HTCAPTION;
            return true;
        }
    }
    if (clientWhenMiss) {
        *result = HTCLIENT;
        return true;
    }
    return false;
}

} // namespace framelessChrome
} // namespace basewidgets

#endif // Q_OS_WIN
#endif // BASEWIDGETS_FRAMELESSCHROME_P_H

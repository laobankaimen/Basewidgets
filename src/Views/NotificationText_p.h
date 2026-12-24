#pragma once
#include <basewidgets/Views/NotificationModel.h>
#include <QLocale>
#include <QCoreApplication>
namespace basewidgets {
inline QString notificationSummary(const NotificationMessage& message, const QLocale& locale)
{
    const char* severity=QT_TRANSLATE_NOOP("NotificationMessage", "通知");
    switch(message.tone) {
    case FeedbackTone::Success: severity=QT_TRANSLATE_NOOP("NotificationMessage", "成功"); break;
    case FeedbackTone::Warning: severity=QT_TRANSLATE_NOOP("NotificationMessage", "警告"); break;
    case FeedbackTone::Danger: severity=QT_TRANSLATE_NOOP("NotificationMessage", "错误"); break;
    default: break;
    }
    QString summary=QCoreApplication::translate("NotificationMessage",severity);
    if(message.timestamp.isValid())summary+=" · "+locale.toString(message.timestamp.toLocalTime(),QLocale::ShortFormat);
    return summary;
}
}

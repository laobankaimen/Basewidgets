/*
 * Author: zhoutao@zkhx.com
 * Date: 2025-12-25
 */

#include <basewidgets/Dialogs/DialogUtils.h>
#include <basewidgets/Core/FramelessDialog.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Core/UiScaleManager.h>

#include <QColor>
#include <QPointer>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
#include <QVariant>
#include <QWidget>
#include <QScrollArea>
#include <QScrollBar>
#include "DialogTextLabel_p.h"

namespace basewidgets {

namespace {

QPixmap makeBadgeIcon(const QString& shape, int size)
{
    if (shape == "check") {
        return StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(":/styles/themes/common/icons/circle_check.svg").pixmap(size, size);
    }
    if (shape == "cross") {
        return StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(":/styles/themes/common/icons/circle_xmark.svg").pixmap(size, size);
    }
    if (shape == "info") {
        return StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(":/styles/themes/common/icons/circle_info.svg").pixmap(size, size);
    }
    if (shape == "question") {
        return StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(":/styles/themes/common/icons/circle_question.svg").pixmap(size, size);
    }
    if (shape == "warning") {
        return StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(":/styles/themes/common/icons/circle_exclamation.svg").pixmap(size, size);
    }
    return QPixmap();
}

QWidget* createMessageBody(QWidget* parent, const QString& text, const QString& shape)
{
    auto* body = new QWidget;
    body->setProperty("bwMsgContent", QVariant(true));
    body->setProperty("msgContent", QVariant(true));

    // 滚动条出现后按实际可用宽度重新折行，避免嵌套布局保留较宽时的文字高度。
    auto* layout = new QHBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    auto* iconLabel = new QLabel(body);

    auto* textLabel = new DialogTextLabel(text, body);
    textLabel->setTextFormat(Qt::PlainText); // User messages are text, not implicit HTML.
    textLabel->setWordWrap(true);
    textLabel->setObjectName("DialogTextLabel");
    textLabel->setAlignment(Qt::AlignLeading | Qt::AlignVCenter);
    iconLabel->setObjectName("DialogMessageIcon");

    layout->addWidget(iconLabel,0,Qt::AlignVCenter);
    layout->addWidget(textLabel, 1);

    auto* scroll = new DialogPromptScrollArea(parent);
    scroll->setProperty("bwMsgContent", QVariant(true));
    scroll->setProperty("msgContent", QVariant(true));
    scroll->setObjectName("DialogMessageScroll");
    scroll->setFocusPolicy(Qt::StrongFocus);
    scroll->setAccessibleName(text);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidgetResizable(true);
    QObject::connect(scroll->verticalScrollBar(),&QScrollBar::rangeChanged,iconLabel,
                     [layout,iconLabel](int minimum,int maximum) {
        layout->setAlignment(iconLabel,maximum>minimum ? Qt::AlignTop : Qt::AlignVCenter);
    });
    scroll->setWidget(body);
    UiScaleManager::instance()->bind(scroll,[scroll,iconLabel,shape] {
        const int size=UiMetrics::dp(scroll,32);
        iconLabel->setPixmap(makeBadgeIcon(shape,size));
        scroll->setMinimumHeight(size);
        scroll->setMaximumHeight(UiMetrics::dp(scroll,320));
    });
    return scroll;
}

} // namespace

void DialogUtils::messageInfo(QWidget* parent, const QString& title, const QString& text)
{
    FramelessDialog dlg(true, parent);
    dlg.setTitle(title);
    dlg.setContentWidget(createMessageBody(&dlg, text, "info"));
    dlg.setCustomDialogBtn(true, false);
    QObject::connect(&dlg, &FramelessDialog::okButtonClicked, &dlg, &QDialog::accept);
    dlg.exec();
}

void DialogUtils::messageWarning(QWidget* parent, const QString& title, const QString& text)
{
    FramelessDialog dlg(true, parent);
    dlg.setTitle(title);
    dlg.setContentWidget(createMessageBody(&dlg, text, "warning"));
    dlg.setCustomDialogBtn(true, false);
    QObject::connect(&dlg, &FramelessDialog::okButtonClicked, &dlg, &QDialog::accept);
    dlg.exec();
}

void DialogUtils::messageError(QWidget* parent, const QString& title, const QString& text)
{
    FramelessDialog dlg(true, parent);
    dlg.setTitle(title);
    dlg.setContentWidget(createMessageBody(&dlg, text, "cross"));
    dlg.setCustomDialogBtn(true, false);
    QObject::connect(&dlg, &FramelessDialog::okButtonClicked, &dlg, &QDialog::accept);
    dlg.exec();
}

void DialogUtils::messageSuccess(QWidget* parent, const QString& title, const QString& text)
{
    FramelessDialog dlg(true, parent);
    dlg.setTitle(title);
    dlg.setContentWidget(createMessageBody(&dlg, text, "check"));
    dlg.setCustomDialogBtn(true, false);
    QObject::connect(&dlg, &FramelessDialog::okButtonClicked, &dlg, &QDialog::accept);
    dlg.exec();
}

bool DialogUtils::askQuestion(QWidget* parent, const QString& title, const QString& text)
{
    QPointer<FramelessDialog> dlg=new FramelessDialog(true,parent);
    dlg->setTitle(title);
    dlg->setContentWidget(createMessageBody(dlg, text, "question"));
    dlg->setCustomDialogBtn(true, true);
    QObject::connect(dlg, &FramelessDialog::okButtonClicked, dlg, &QDialog::accept);
    QObject::connect(dlg, &FramelessDialog::cancelButtonClicked, dlg, &QDialog::reject);
    const bool accepted=dlg->exec()==QDialog::Accepted && dlg;
    delete dlg.data();
    return accepted;
}

} // namespace basewidgets

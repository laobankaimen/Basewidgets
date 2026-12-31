/*
 * Author: zhoutao@zkhx.com
 * Date: 2025-12-25
 */

#include <basewidgets/Dialogs/DialogUtils.h>
#include <QPointer>
#include <basewidgets/Core/FramelessDialog.h>

#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QVariant>
#include <QVBoxLayout>
#include <QWidget>
#include <QScrollArea>
#include <QFrame>
#include "DialogTextLabel_p.h"

namespace basewidgets {

namespace {

QWidget* createInputBody(QWidget* parent)
{
    auto* body = new QWidget(parent);
    body->setProperty("bwMsgContent", QVariant(true));
    body->setProperty("msgContent", QVariant(true));
    return body;
}

QLabel* createInputLabel(const QString& text, QWidget* input, QWidget* parent)
{
    auto* label = new DialogTextLabel(text, parent);
    label->setObjectName("DialogInputLabel");
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    label->setAlignment(Qt::AlignLeading | Qt::AlignVCenter);
    label->setBuddy(input);
    input->setAccessibleName(text);
    return label;
}

QScrollArea* wrapInputLabel(QLabel* label, QWidget* parent)
{
    auto* scroll = new DialogPromptScrollArea(parent);
    scroll->setObjectName("DialogInputScroll");
    scroll->setFocusPolicy(Qt::StrongFocus);
    scroll->setAccessibleName(label->text());
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidgetResizable(true);
    scroll->setWidget(label);
    scroll->setMinimumHeight(label->fontMetrics().height());
    scroll->setMaximumHeight(180);
    return scroll;
}

} // namespace

QString DialogUtils::inputText(QWidget* parent, const QString& title, const QString& label, const QString& text)
{
    return inputText(parent, title, label, text, nullptr);
}

QString DialogUtils::inputText(QWidget* parent, const QString& title, const QString& label, const QString& text, bool* accepted)
{
    if (accepted) *accepted = false;
    QPointer<FramelessDialog> dlg=new FramelessDialog(true,parent);
    dlg->setTitle(title);

    auto* body = createInputBody(dlg);
    auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto* edit = new QLineEdit(text, body);
    auto* lbl = createInputLabel(label, edit, body);
    layout->addWidget(wrapInputLabel(lbl, body));
    layout->addWidget(edit);

    dlg->setContentWidget(body);
    dlg->setCustomDialogBtn(true, true);
    QObject::connect(dlg, &FramelessDialog::okButtonClicked, dlg, &QDialog::accept);
    QObject::connect(dlg, &FramelessDialog::cancelButtonClicked, dlg, &QDialog::reject);
    edit->setFocus(Qt::OtherFocusReason);
    edit->selectAll();
    const bool submitted = dlg->exec() == QDialog::Accepted && dlg;
    if (accepted) *accepted = submitted;
    const auto result = submitted ? edit->text() : QString();
    delete dlg.data();
    return result;
}

int DialogUtils::inputInt(QWidget* parent, const QString& title, const QString& label, int value, int min, int max, int step)
{
    return inputInt(parent, title, label, value, min, max, step, nullptr);
}

int DialogUtils::inputInt(QWidget* parent, const QString& title, const QString& label, int value, int min, int max, int step, bool* accepted)
{
    if (accepted) *accepted = false;
    QPointer<FramelessDialog> dlg=new FramelessDialog(true,parent);
    dlg->setTitle(title);

    auto* body = createInputBody(dlg);
    auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto* spin = new QSpinBox(body);
    auto* lbl = createInputLabel(label, spin, body);
    spin->setRange(min, max);
    spin->setSingleStep(step);
    spin->setValue(value);
    layout->addWidget(wrapInputLabel(lbl, body));
    layout->addWidget(spin);

    dlg->setContentWidget(body);
    dlg->setCustomDialogBtn(true, true);
    QObject::connect(dlg, &FramelessDialog::okButtonClicked, dlg, &QDialog::accept);
    QObject::connect(dlg, &FramelessDialog::cancelButtonClicked, dlg, &QDialog::reject);
    spin->setFocus(Qt::OtherFocusReason);
    spin->selectAll();
    const bool submitted = dlg->exec() == QDialog::Accepted && dlg;
    if (accepted) *accepted = submitted;
    const auto result = submitted ? spin->value() : value;
    delete dlg.data();
    return result;
}

double DialogUtils::inputDouble(QWidget* parent, const QString& title, const QString& label, double value, double min, double max, int decimals)
{
    return inputDouble(parent, title, label, value, min, max, decimals, nullptr);
}

double DialogUtils::inputDouble(QWidget* parent, const QString& title, const QString& label, double value, double min, double max, int decimals, bool* accepted)
{
    if (accepted) *accepted = false;
    QPointer<FramelessDialog> dlg=new FramelessDialog(true,parent);
    dlg->setTitle(title);

    auto* body = createInputBody(dlg);
    auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto* spin = new QDoubleSpinBox(body);
    auto* lbl = createInputLabel(label, spin, body);
    spin->setRange(min, max);
    spin->setDecimals(decimals);
    spin->setValue(value);
    layout->addWidget(wrapInputLabel(lbl, body));
    layout->addWidget(spin);

    dlg->setContentWidget(body);
    dlg->setCustomDialogBtn(true, true);
    QObject::connect(dlg, &FramelessDialog::okButtonClicked, dlg, &QDialog::accept);
    QObject::connect(dlg, &FramelessDialog::cancelButtonClicked, dlg, &QDialog::reject);
    spin->setFocus(Qt::OtherFocusReason);
    spin->selectAll();
    const bool submitted = dlg->exec() == QDialog::Accepted && dlg;
    if (accepted) *accepted = submitted;
    const auto result = submitted ? spin->value() : value;
    delete dlg.data();
    return result;
}

} // namespace basewidgets

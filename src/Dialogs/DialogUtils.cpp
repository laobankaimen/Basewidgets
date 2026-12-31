/*
 * Author: zhoutao@zkhx.com
 * Date: 2025-12-25
 */

#include <basewidgets/Dialogs/DialogUtils.h>
#include <basewidgets/Core/FramelessDialog.h>

#include "ColorPicker.h"
#include "FilePicker.h"

#include <QVariant>
#include <QPointer>
#include <QFileInfo>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QScreen>
#include <basewidgets/Core/WindowPlacement.h>

namespace basewidgets {

static QColor s_lastPickedColor = QColor("#26A69A");

QColor DialogUtils::getLastPickedColor()
{
    return s_lastPickedColor;
}

static QStringList chooseFiles(QWidget* parent, const QString& title, const QString& initialDir,
                               const QString& filter, FilePickerWidget::Mode mode, const QString& suffix={})
{
    // 宿主可在选择或嵌套的覆盖确认中销毁。只提交已校验、已确认的那份路径。
    QPointer<FramelessDialog> dialog=new FramelessDialog(true,parent);
    dialog->setTitle(title);
    auto* picker=new FilePickerWidget(dialog,initialDir,filter,mode);
    picker->setRequiredSuffix(suffix);
    picker->setProperty("bwMsgContent",true);
    picker->setProperty("msgContent",true);
    dialog->setContentWidget(picker);
    dialog->setCustomDialogBtn(true,true,true);
    dialog->setSizeGripEnabled(true);
    QSize target(980,680);
    if (auto* screen=WindowPlacement::screenFor(dialog))
        target=target.boundedTo(screen->availableGeometry().size()-QSize(24,24));
    dialog->resize(target);
    const bool save=mode==FilePickerWidget::SaveFile;
    if (auto* buttons=dialog->findChild<QDialogButtonBox*>())
        if (auto* ok=buttons->button(QDialogButtonBox::Ok)) ok->setText(save ? QObject::tr("保存") : QObject::tr("选择"));
    QStringList selected;
    auto accept=[dialog,picker,mode,save,&selected] {
        if (!picker->validateSelection()) return;
        const auto paths=mode==FilePickerWidget::OpenFiles ? picker->selectedPaths() : QStringList{picker->selectedPath()};
        if (save && QFileInfo::exists(paths.first()) && !DialogUtils::askQuestion(dialog,QObject::tr("替换文件"),
                QObject::tr("文件已存在，是否替换？\n%1").arg(paths.first()))) return;
        if (!dialog) return;
        selected=paths;
        dialog->accept();
    };
    QObject::connect(dialog,&FramelessDialog::okButtonClicked,dialog,accept);
    QObject::connect(picker,&FilePickerWidget::fileActivated,dialog,accept);
    QObject::connect(dialog,&FramelessDialog::cancelButtonClicked,dialog,&QDialog::reject);
    if (dialog->exec()!=QDialog::Accepted || !dialog) selected.clear();
    delete dialog.data();
    return selected;
}

QString DialogUtils::openFile(QWidget* parent, const QString& title, const QString& initialDir, const QString& filter)
{
    return chooseFiles(parent,title.isEmpty() ? QObject::tr("打开文件") : title,initialDir,filter,FilePickerWidget::OpenFile).value(0);
}

QStringList DialogUtils::openFiles(QWidget* parent, const QString& title, const QString& initialDir, const QString& filter)
{
    return chooseFiles(parent,title.isEmpty() ? QObject::tr("选择文件") : title,initialDir,filter,FilePickerWidget::OpenFiles);
}

QString DialogUtils::saveFile(QWidget* parent,const QString& title,const QString& initialDir,const QString& filter)
{
    return chooseFiles(parent,title.isEmpty() ? QObject::tr("保存文件") : title,initialDir,filter,FilePickerWidget::SaveFile).value(0);
}

QString DialogUtils::saveFileWithSuffix(QWidget* parent,const QString& title,const QString& initialDir,
                                        const QString& filter,const QString& suffix)
{
    if (suffix.isEmpty()) return {};
    for (const auto c:suffix) if (!c.isLetterOrNumber()) return {};
    return chooseFiles(parent,title.isEmpty() ? QObject::tr("保存文件") : title,initialDir,filter,FilePickerWidget::SaveFile,suffix).value(0);
}

QString DialogUtils::openDirectory(QWidget* parent, const QString& title, const QString& initialDir)
{
    return chooseFiles(parent,title.isEmpty() ? QObject::tr("选择文件夹") : title,initialDir,{},FilePickerWidget::OpenDirectory).value(0);
}

QColor DialogUtils::pickColor(QWidget* parent, const QColor& initial, const QString& title)
{
    QColor effectiveInitial = initial.isValid() ? initial : s_lastPickedColor;
    QPointer<FramelessDialog> dlg=new FramelessDialog(true,parent);
    dlg->setTitle(title.isEmpty() ? QObject::tr("选择颜色") : title);
    auto* widget = new ColorPickerWidget(dlg, effectiveInitial);
    widget->setProperty("bwMsgContent", QVariant(true));
    widget->setProperty("msgContent", QVariant(true));
    dlg->setContentWidget(widget);
    dlg->setCustomDialogBtn(true,true,true);
    QObject::connect(dlg,&FramelessDialog::okButtonClicked,dlg,[dlg,widget] {
        if (widget->validateInput() && dlg) dlg->accept();
    });
    QObject::connect(dlg, &FramelessDialog::cancelButtonClicked, dlg, &QDialog::reject);

    const bool accepted=dlg->exec()==QDialog::Accepted && dlg;
    if (accepted) {
        effectiveInitial=widget->currentColor();
        s_lastPickedColor=effectiveInitial;
    }
    delete dlg.data();
    return effectiveInitial;
}

} // namespace basewidgets

#include <QProcess>
#include <QSplitter>
#include <basewidgets/Core/UiScaleManager.h>
#include <QFontDialog>
#include <QSlider>
#include "../support/TestSupport.h"
#include <QTextDocument>

class DialogsTests : public QObject {
    Q_OBJECT
    QTemporaryDir output;
private slots:
    void fileAddressNavigatesWithoutSubmitting()
    {
        QTemporaryDir dir; QVERIFY(dir.isValid()); QVERIFY(QDir(dir.path()).mkdir("中文gy"));
        const auto target=dir.filePath("中文gy");
        QFile file(target+"/sample.txt"); QVERIFY(file.open(QIODevice::WriteOnly)); file.close();
        for (int mode=0;mode<3;++mode) {
            bool stayed=false;
            QTimer::singleShot(30,[&] {
                auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!dialog) return;
                auto* address=dialog->findChild<QLineEdit*>("FilePickerAddress");
                auto* name=dialog->findChild<QLineEdit*>("FilePickerName");
                name->setText(mode==1 ? "next.txt" : "");
                address->setText(dir.filePath("missing")); QTest::keyClick(address,Qt::Key_Return);
                if (!dialog->isVisible() || !dialog->findChild<QLabel*>("FilePickerStatus")->text().contains("missing")) {
                    dialog->reject(); return;
                }
                address->setText(target); QTest::keyClick(address,Qt::Key_Enter);
                stayed=dialog->isVisible(); if (!stayed) return;
                if (!mode) QTest::keyClicks(name,"sample.txt");
                dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
                if (dialog->isVisible()) dialog->reject();
            });
            const auto path=mode==0 ? DialogUtils::openFile(nullptr,{},dir.path())
                : mode==1 ? DialogUtils::saveFile(nullptr,{},dir.path()) : DialogUtils::openDirectory(nullptr,{},dir.path());
            QVERIFY(stayed); QCOMPARE(path,mode==0 ? file.fileName() : mode==1 ? target+"/next.txt" : target);
        }
    }
    void fileDeselectionAndDynamicScale()
    {
        QTemporaryDir dir; QVERIFY(dir.isValid()); QFile file(dir.filePath("sample.txt"));
        QVERIFY(file.open(QIODevice::WriteOnly)); file.close();
        struct Restore { ~Restore() { UiScaleManager::instance()->resetScale(); } } restore;
        bool valid=true;
        QTimer::singleShot(50,[&] {
            auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!dialog) return;
            auto* name=dialog->findChild<QLineEdit*>("FilePickerName");
            auto* address=dialog->findChild<QLineEdit*>("FilePickerAddress");
            auto* type=dialog->findChild<QComboBox*>("FilePickerFilter");
            auto* ok=dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
            auto* list=dialog->findChild<QTreeView*>("FilePickerList");
            auto* grid=dialog->findChild<QListView*>("FilePickerGrid");
            for (auto* view:QList<QAbstractItemView*>{list,grid}) {
                if (view==grid) dialog->findChild<QToolButton*>("FilePickerViewMode")->click();
                for (int i=0;i<50 && view->model()->rowCount(view->rootIndex())==0;++i) QTest::qWait(10);
                QTest::qWait(15);
                const auto point=view->visualRect(view->model()->index(0,0,view->rootIndex())).center();
                QTest::mouseClick(view->viewport(),Qt::LeftButton,{},point); valid&=name->text()=="sample.txt";
                QTest::mouseClick(view->viewport(),Qt::LeftButton,Qt::ControlModifier,point);
                ok->click(); valid&=name->text().isEmpty() && dialog->isVisible();
                if (!dialog->isVisible()) return;
            }
            for (double factor:{1.,1.5,2.,1.}) {
                UiScaleManager::instance()->setScaleFactor(factor); dialog->resize(1310,810); QTest::qWait(25);
                for (auto* w:QList<QWidget*>{address,name,type}) valid&=w->height()>=w->minimumSizeHint().height();
            }
            auto* splitter=dialog->findChild<QSplitter*>(); splitter->setSizes({280,900});
            const int before=splitter->sizes().first(); dialog->resize(1260,800); QApplication::processEvents();
            valid&=before>200 && qAbs(splitter->sizes().first()-before)<10;
            QTest::keyClicks(name,"sample.txt"); ok->click(); if (dialog->isVisible()) dialog->reject();
        });
        QCOMPARE(DialogUtils::openFiles(nullptr,{},dir.path()),QStringList{file.fileName()}); QVERIFY(valid);
    }
    void hexValidationAndScreenPickerCleanup()
    {
        const auto last=DialogUtils::getLastPickedColor(); bool blocked=false;
        QTimer::singleShot(20,[&] {
            auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!dialog) return;
            dialog->findChild<QComboBox*>()->setCurrentIndex(1);
            auto* hex=dialog->findChild<QLineEdit*>("ColorPickerHex");
            auto* ok=dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
            hex->setText("#12gggg"); ok->click();
            blocked=dialog->isVisible() && !hex->accessibleDescription().isEmpty() && last==DialogUtils::getLastPickedColor();
            hex->setText("#123456"); ok->click(); if (dialog->isVisible()) dialog->reject();
        });
        QCOMPARE(DialogUtils::pickColor(nullptr,Qt::red),QColor("#123456")); QVERIFY(blocked);
        QCOMPARE(DialogUtils::getLastPickedColor(),QColor("#123456"));
        const QColor original(17,147,203,128);
        QTimer::singleShot(20,[] {
            QApplication::activeModalWidget()->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        });
        QCOMPARE(DialogUtils::pickColor(nullptr,original),original);
        QCOMPARE(DialogUtils::getLastPickedColor(),original);
        QApplication::setOverrideCursor(Qt::WaitCursor);
        struct Restore { ~Restore() { QApplication::restoreOverrideCursor(); } } restore;
        QScopedPointer<QWidget> body(makeColorPickerBody(nullptr,Qt::red,nullptr)); body->show();
        auto* button=body->findChild<QPushButton*>("ColorPickerScreen"); QVERIFY(button);
        for (int i=0;i<4;++i) {
            body->show(); button->click(); button->click(); QCOMPARE(QApplication::overrideCursor()->shape(),Qt::CrossCursor);
            if (i==0) QTest::keyClick(body.data(),Qt::Key_Escape);
            if (i==1) QTest::mouseClick(body.data(),Qt::RightButton);
            if (i==2) body->hide();
            if (i==3) body.reset();
            QCOMPARE(QApplication::overrideCursor()->shape(),Qt::WaitCursor);
            if (body) for (auto* timer:body->findChildren<QTimer*>()) if (timer->interval()==50) QVERIFY(!timer->isActive());
        }
    }
    void initTestCase()
    {
        // Access tokens before lazy manager initialization: must not recurse.
        QVERIFY(ThemeTokens::instance()->primary().isValid());
        // Validate the actual consumer path: the library supplies its own themes.
        StyleManagerAdapter::initialize(QString(), "themes", "light");
        QCOMPARE(StyleManagerAdapter::instance()->currentTheme(), QString("light"));
        QVERIFY(qobject_cast<NativeStyle*>(qApp->style()));
        QVERIFY(qApp->styleSheet().isEmpty());
        StyleManagerAdapter::instance()->setOutputDirPath(output.path());
    }
    void modalHostLifetime()
    {
        if (!QCoreApplication::arguments().contains("--dialog-host-test")) {
            QProcess child;
            child.start(QCoreApplication::applicationFilePath(),QStringList{"--dialog-host-test"});
            QVERIFY(child.waitForFinished(20000));
            const QByteArray log=child.readAllStandardOutput()+child.readAllStandardError();
            QVERIFY2(child.exitStatus()==QProcess::NormalExit && child.exitCode()==0,log.constData());
            return;
        }
        QPointer<QWidget> host;
        auto transient=[&]() -> QWidget* {
            host=new QWidget;
            QTimer::singleShot(15,host,&QObject::deleteLater);
            return host;
        };
        DialogUtils::messageInfo(transient(),"Title","Info");
        QVERIFY(!host);
        DialogUtils::messageError(transient(),{},{});
        DialogUtils::messageSuccess(transient(),{},{});
        DialogUtils::messageWarning(transient(),{},{});
        QVERIFY(!DialogUtils::askQuestion(transient(),{},{}));
        QVERIFY(DialogUtils::openFile(transient(),{},output.path()).isEmpty());
        QVERIFY(DialogUtils::openFiles(transient(),{},output.path()).isEmpty());
        QVERIFY(DialogUtils::openDirectory(transient(),{},output.path()).isEmpty());
        bool ok=true;
        QVERIFY(DialogUtils::inputText(transient(),{},{},"draft",&ok).isEmpty()); QVERIFY(!ok);
        ok=true; QCOMPARE(DialogUtils::inputInt(transient(),{},{},7,0,10,1,&ok),7); QVERIFY(!ok);
        ok=true; QCOMPARE(DialogUtils::inputDouble(transient(),{},{},3.5,0,10,2,&ok),3.5); QVERIFY(!ok);
        ok=true; QCOMPARE(DialogUtils::pickFont(transient(),QFont(),&ok),QFont()); QVERIFY(!ok);
        const auto last=DialogUtils::getLastPickedColor();
        QCOMPARE(DialogUtils::pickColor(transient(),Qt::red),QColor(Qt::red));
        QCOMPARE(DialogUtils::getLastPickedColor(),last);
        QFile file(output.filePath("existing.csv")); QVERIFY(file.open(QIODevice::WriteOnly)); file.close();
        host=new QWidget;
        QTimer::singleShot(20,host,[&] {
            auto* dlg=QApplication::activeModalWidget();
            dlg->findChild<QLineEdit*>("FilePickerName")->setText("existing.csv");
            QTimer::singleShot(20,host,&QObject::deleteLater);
            dlg->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        });
        QVERIFY(DialogUtils::saveFile(host,{},output.path()).isEmpty());
        QVERIFY(!host); QVERIFY(!QApplication::activeModalWidget());
    }
    void primaryAndDialogButtonsHaveVisibleHoverFeedback()
    {
        auto* manager=StyleManagerAdapter::instance();
        const QString capture=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        for(const QString theme:manager->themes()) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            FramelessDialog dialog; dialog.resize(460,260);
            auto* primary=new PushButton("主要操作"); primary->setAppearance(ButtonAppearance::Primary);
            dialog.setContentWidget(primary); dialog.show(); dialog.activateWindow(); QTest::qWait(10);
            auto* box=dialog.findChild<QDialogButtonBox*>(); QVERIFY(box);
            auto* ok=box->button(QDialogButtonBox::Ok); QVERIFY(ok);
            QImage gallery(450,100,QImage::Format_ARGB32_Premultiplied); gallery.fill(ThemeTokens::instance()->bg1());
            int row=0;
            for(QPushButton* button:{static_cast<QPushButton*>(primary),ok}) {
                QVERIFY(button->testAttribute(Qt::WA_Hover));
                QList<QColor> colors;
                for(int state=0;state<3;++state) {
                    QStyleOptionButton option; option.initFrom(button); option.rect=QRect(0,0,140,40); option.text=button->text();
                    option.state=QStyle::State_Enabled;
                    if(state==1)option.state|=QStyle::State_MouseOver;
                    if(state==2)option.state|=QStyle::State_Sunken;
                    if(button==ok)option.features|=QStyleOptionButton::DefaultButton;
                    QImage image(option.rect.size(),QImage::Format_ARGB32_Premultiplied); image.fill(ThemeTokens::instance()->bg1());
                    { QPainter painter(&image); button->style()->drawControl(QStyle::CE_PushButton,&option,&painter,button); }
                    const QColor fill=image.pixelColor(8,20); colors.append(fill);
                    QVERIFY(contrastRatio(option.palette.color(QPalette::BrightText),fill)>=4.5);
                    { QPainter painter(&gallery); painter.drawImage(state*150,row*50,image); }
                }
                auto difference=[](const QColor& a,const QColor& b) { return qMax(qAbs(a.red()-b.red()),qMax(qAbs(a.green()-b.green()),qAbs(a.blue()-b.blue()))); };
                QVERIFY(difference(colors[0],colors[1])>=12); QVERIFY(difference(colors[1],colors[2])>=12);
                // Exercise real window mouse routing, including QDialogButtonBox's plain QPushButton.
                const QPoint outside=dialog.titleBar()->mapTo(&dialog,QPoint(6,6));
                QTest::mouseMove(dialog.windowHandle(),outside); QTest::qWait(5);
                const QColor idle=render(*button).pixelColor(8,button->height()/2);
                QTest::mouseMove(dialog.windowHandle(),button->mapTo(&dialog,button->rect().center())); QTest::qWait(5);
                const QColor hovered=render(*button).pixelColor(8,button->height()/2);
                QVERIFY(difference(idle,hovered)>=12);
                QTest::mouseMove(dialog.windowHandle(),outside); QTest::qWait(5);
                QCOMPARE(render(*button).pixelColor(8,button->height()/2),idle);
                button->setEnabled(false); const QImage disabled=render(*button);
                QTest::mouseMove(dialog.windowHandle(),button->mapTo(&dialog,button->rect().center())); QTest::qWait(5);
                QCOMPARE(render(*button),disabled); button->setEnabled(true);
                ++row;
            }
            if(!capture.isEmpty()) { QDir().mkpath(capture); QVERIFY(gallery.save(capture+"/button-states-"+theme+".png")); }
        }
    }
    void loginErrorSlotKeepsFormGeometry_data()
    {
        QTest::addColumn<QString>("theme"); QTest::addColumn<int>("width");
        QTest::addColumn<bool>("captcha"); QTest::addColumn<bool>("rtl");
        for(const QString theme:{QString("light"),QString("dark"),QString("sg-blue")})
            for(int width:{800,846})for(bool captcha:{false,true})for(bool rtl:{false,true})
                QTest::newRow(qPrintable(QString("%1-%2-captcha%3-rtl%4").arg(theme).arg(width).arg(captcha).arg(rtl)))
                    <<theme<<width<<captcha<<rtl;
    }
    void loginErrorSlotKeepsFormGeometry()
    {
        QFETCH(QString,theme); QFETCH(int,width); QFETCH(bool,captcha); QFETCH(bool,rtl);
        auto* manager=StyleManagerAdapter::instance();
        const QString previous=manager->currentTheme();
        QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
        LoginDialog dialog; dialog.setAccount("admin"); dialog.setCaptchaVisible(captcha);
        dialog.setLayoutDirection(rtl?Qt::RightToLeft:Qt::LeftToRight);
        dialog.resize(width,499); dialog.show(); QTest::qWait(10);
        // 首次显示会按屏幕工作区收回窗口，随后显式设置待测布局宽度。
        dialog.resize(width,dialog.height()); QTest::qWait(10);
        QCOMPARE(dialog.width(),qMin(width,dialog.windowHandle()->screen()->availableGeometry().width()));
        auto* error=dialog.findChild<QLabel*>("LoginDialogError"); QVERIFY(error);
        QVERIFY(error->sizePolicy().retainSizeWhenHidden());
        auto snapshot=[&] {
            QList<QRect> geometry{dialog.geometry()};
            for(const char* name:{"LoginDialogForm","LoginDialogAccount","LoginDialogPassword","LoginDialogCaptchaRow","LoginDialogSubmit"}) {
                auto* widget=dialog.findChild<QWidget*>(name);
                geometry.append(QRect(widget->mapTo(&dialog,QPoint()),widget->size()));
            }
            return geometry;
        };
        for(bool enlarged:{false,true}) {
            if(enlarged) { QFont font=dialog.font(); font.setPointSizeF(font.pointSizeF()*1.25); dialog.setFont(font); QTest::qWait(10); }
            const auto initial=snapshot(); const int slotHeight=error->height();
            const QString capture=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
            int captureIndex=0;
            if(!capture.isEmpty() && !enlarged && !captcha && !rtl) {
                QVERIFY(QDir().mkpath(capture));
                QVERIFY(dialog.grab().save(QString("%1/login-error-%2-%3-initial.png").arg(capture,theme).arg(width)));
            }
            for(const QString message:{QString("账号或密码错误"),QString("认证服务暂时不可用，请稍后重试。 ").repeated(20),QString("Failure <b>literal</b> & retry\n第二行"),QString()}) {
                dialog.setError(message); QTest::qWait(1);
                QCOMPARE(snapshot(),initial); QCOMPARE(error->height(),slotHeight);
                QCOMPARE(error->isHidden(),message.isEmpty()); QCOMPARE(error->text(),message);
                QCOMPARE(dialog.error(),message);
                if(!capture.isEmpty() && !enlarged && !captcha && !rtl)
                    QVERIFY(dialog.grab().save(QString("%1/login-error-%2-%3-%4.png").arg(capture,theme).arg(width).arg(captureIndex++)));
                QCOMPARE(dialog.findChild<QLineEdit*>("LoginDialogPassword")->accessibleDescription(),message);
                QCOMPARE(error->parentWidget()->toolTip(), error->toolTip());
                if(message.isEmpty())QVERIFY(error->toolTip().isEmpty());
                else {QTextDocument tooltip;tooltip.setHtml(error->toolTip());QCOMPARE(tooltip.toPlainText(),message);}
            }
            dialog.setBusy(true); dialog.setError(QString()); QTest::qWait(1);
            QVERIFY(dialog.isBusy()); QCOMPARE(snapshot(),initial);
            dialog.setError("稍后重试"); dialog.reset(); QTest::qWait(1);
            QCOMPARE(snapshot(),initial); QVERIFY(error->isHidden());
        }
        QVERIFY(manager->setCurrentTheme(previous)); QVERIFY(manager->updateTheme());
    }
    void dialogUtilsFontReturnsCurrentPreview()
    {
        QFont initial("DejaVu Sans",20), expected;
        bool inspected=false, accepted=false;
        QTimer::singleShot(0,[&] {
            auto* dialog=qobject_cast<FramelessDialog*>(QApplication::activeModalWidget());
            if (!dialog) return;
            auto* font=dialog->findChild<QFontDialog*>();
            if (!font) { dialog->reject(); return; }
            QFont chosen=font->currentFont(); chosen.setPointSize(22); font->setCurrentFont(chosen);
            expected=font->currentFont(); inspected=true; dialog->accept();
        });
        const auto result=DialogUtils::pickFont(nullptr,initial,&accepted);
        QVERIFY(inspected); QVERIFY(accepted); QCOMPARE(result,expected);
        QTimer::singleShot(0,[] { if (auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget())) dialog->reject(); });
        DialogUtils::pickFont(nullptr,initial,&accepted); QVERIFY(!accepted);
    }
    void loginPasswordChangeIsAnIndependentAction()
    {
        LoginDialog dialog;
        dialog.setAccount("demo");
        auto* password = dialog.findChild<QLineEdit*>("LoginDialogPassword");
        auto* action = dialog.findChild<PushButton*>("LoginDialogChangePassword");
        auto* submit = dialog.findChild<QPushButton*>("LoginDialogSubmit");
        QVERIFY(password && action && submit);
        password->setText("test");
        QSignalSpy changed(&dialog, &LoginDialog::passwordChangeRequested);
        QSignalSpy submitted(&dialog, &LoginDialog::loginRequested);
        dialog.open();
        dialog.activateWindow();
        QTRY_VERIFY(password->hasFocus());
        const QPoint center = action->mapTo(&dialog, action->rect().center());
        QTest::mouseClick(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier, center);
        QCOMPARE(changed.count(), 1);
        QVERIFY(!action->isDefault());
        QVERIFY(!action->autoDefault());
        QVERIFY(!action->isCheckable());
        QVERIFY(!action->isDown());
        QVERIFY(submit->isDefault());
        QVERIFY(action->width() < submit->width());
        submit->setFocus();
        QTest::keyClick(submit, Qt::Key_Tab);
        QCOMPARE(QApplication::focusWidget(), action);
        for (auto key : {Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter}) {
            const int count = changed.count();
            QTest::keyClick(action, key);
            QCOMPARE(changed.count(), count + 1);
            QVERIFY(submit->isDefault());
            QVERIFY(!action->isDefault());
            QVERIFY(!action->isChecked());
        }
        QCOMPARE(submitted.count(), 0);
        QVERIFY(dialog.isVisible());
        QCOMPARE(password->text(), QString("test"));
        dialog.setBusy(true);
        QVERIFY(!action->isEnabled());
        action->click();
        QCOMPARE(changed.count(), 4);
        dialog.setBusy(false);
        QTest::keyClick(password, Qt::Key_Return);
        QCOMPARE(submitted.count(), 1);
    }
    void loginEnterIsHandledOnce()
    {
        LoginDialog dialog;
        dialog.show();
        auto* account = dialog.findChild<QLineEdit*>("LoginDialogAccount");
        auto* password = dialog.findChild<QLineEdit*>("LoginDialogPassword");
        auto* captcha = dialog.findChild<QLineEdit*>("LoginDialogCaptcha");
        QVERIFY(account && password && captcha);
        dialog.setAccount("user");
        QTest::keyClick(account, Qt::Key_Return);
        QCOMPARE(dialog.focusWidget(), password);
        QVERIFY(dialog.error().isEmpty());
        int requests = 0;
        connect(&dialog, &LoginDialog::loginRequested, &dialog, [&] {
            ++requests;
            dialog.setError("Retry");
        });
        password->setText("test");
        QTest::keyClick(password, Qt::Key_Return);
        QCOMPARE(requests, 1);
        dialog.setCaptchaVisible(true);
        captcha->setText("1234");
        QTest::keyClick(captcha, Qt::Key_Enter);
        QCOMPARE(requests, 2);
    }

    void loginDialogVisibilityPreservesStateAndBusyContract()
    {
        LoginDialog dialog;
        auto* captcha = dialog.findChild<QLineEdit*>("LoginDialogCaptcha");
        auto* password = dialog.findChild<QLineEdit*>("LoginDialogPassword");
        auto* submit = dialog.findChild<QPushButton*>("LoginDialogSubmit");
        auto* refreshButton = dialog.findChild<QPushButton*>("LoginDialogCaptchaImage");
        QVERIFY(captcha && password && submit && refreshButton);
        QSignalSpy refresh(&dialog, &LoginDialog::captchaRefreshRequested);
        dialog.setCaptchaVisible(true); QCOMPARE(refresh.count(), 1);
        dialog.resize(846, 499); dialog.show(); QApplication::processEvents();
        // A scaled virtual screen may have less room than the initial size.
        QVERIFY(dialog.windowHandle()->screen()->availableGeometry().contains(dialog.frameGeometry()));
        auto* form = dialog.findChild<QWidget*>("LoginDialogForm");
        auto* row = dialog.findChild<QWidget*>("LoginDialogCaptchaRow");
        auto* heading = dialog.findChild<QLabel*>("LoginDialogTitle");
        QVERIFY(form && row && heading);
        QVERIFY(row->height() >= captcha->minimumHeight());
        QVERIFY(row->rect().contains(captcha->geometry()));
        QVERIFY(form->rect().contains(row->geometry()));
        password->setFocus();
        QTest::keyClick(password, Qt::Key_Tab);
        QCOMPARE(dialog.focusWidget(), captcha);
        captcha->setText(" 1234 ");
        QPixmap picture(88, 28); picture.fill(Qt::blue);
        dialog.setCaptchaPixmap(picture);
        const qint64 iconKey = refreshButton->icon().cacheKey();
        dialog.setCaptchaVisible(true);
        dialog.setCaptchaVisible(false); dialog.setCaptchaVisible(true);
        QCOMPARE(captcha->text(), QString(" 1234 "));
        QCOMPARE(refresh.count(), 1); QCOMPARE(refreshButton->icon().cacheKey(), iconKey);
        dialog.setRemembered(true);
        dialog.setRememberVisible(false); dialog.setRememberVisible(true);
        QVERIFY(dialog.isRemembered());
        dialog.setBusy(true); dialog.setError(QString());
        QVERIFY(dialog.isBusy()); QVERIFY(!submit->isEnabled());
        dialog.refreshCaptcha(); QCOMPARE(refresh.count(), 2); QVERIFY(captcha->text().isEmpty());
        QVERIFY(dialog.isBusy());
        dialog.setError("验证码不正确", LoginDialog::Field::Captcha);
        QVERIFY(!dialog.isBusy()); QVERIFY(submit->isEnabled());
        QCOMPARE(captcha->accessibleDescription(), dialog.error());
        QApplication::processEvents();
        QVERIFY(heading->height() >= heading->fontMetrics().height());
        QVERIFY(row->rect().contains(captcha->geometry()));
        QVERIFY(form->rect().contains(submit->geometry()));
        refreshButton->click(); QCOMPARE(refresh.count(), 3);
        dialog.setAccount(" user "); password->setText(" secret "); captcha->setText(" code ");
        QSignalSpy requested(&dialog, &LoginDialog::loginRequested);
        submit->click(); QCOMPARE(requested.count(), 1); QVERIFY(dialog.isBusy());
        const auto credentials = qvariant_cast<LoginDialog::Credentials>(requested.first().first());
        QCOMPARE(credentials.account, QString("user"));
        QCOMPARE(credentials.password, QString(" secret "));
        QCOMPARE(credentials.captcha, QString(" code ")); QVERIFY(credentials.remember);
        QVERIFY(captcha->accessibleDescription().isEmpty());
        submit->click(); QCOMPARE(requested.count(), 1);
        dialog.loginSucceeded(); QVERIFY(!dialog.isBusy());
        QVERIFY(password->text().isEmpty()); QVERIFY(captcha->text().isEmpty());
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        dialog.reset(); QVERIFY(dialog.account().isEmpty()); QVERIFY(!dialog.isRemembered());
        dialog.setProductName("<b>Literal</b>");
        auto* title = dialog.findChild<QLabel*>("LoginDialogProduct"); QVERIFY(title);
        QCOMPARE(title->textFormat(), Qt::PlainText);
        dialog.setLoginTitle("Workspace sign in");
        dialog.setAccountPlaceholder("User ID");
        dialog.setPasswordPlaceholder("Passphrase");
        dialog.setCaptchaPlaceholder("Security code");
        dialog.setRememberText("Keep me signed in");
        dialog.setRevealText("Show passphrase");
        dialog.setCaptchaPixmap(QPixmap());
        dialog.setCaptchaButtonText("Refresh code");
        dialog.setSubmitText("Continue");
        dialog.setBusyText("Checking…");
        dialog.setChangePasswordText("Change passphrase");
        QCOMPARE(dialog.loginTitle(), QString("Workspace sign in"));
        QCOMPARE(heading->textFormat(), Qt::PlainText);
        QCOMPARE(heading->text(), QString("Workspace sign in"));
        QCOMPARE(dialog.findChild<QLineEdit*>("LoginDialogAccount")->placeholderText(), QString("User ID"));
        QCOMPARE(dialog.findChild<QLineEdit*>("LoginDialogPassword")->placeholderText(), QString("Passphrase"));
        QCOMPARE(dialog.findChild<QLineEdit*>("LoginDialogCaptcha")->placeholderText(), QString("Security code"));
        QCOMPARE(dialog.findChild<QCheckBox*>("LoginDialogRemember")->text(), QString("Keep me signed in"));
        QCOMPARE(dialog.findChild<QCheckBox*>("LoginDialogReveal")->text(), QString("Show passphrase"));
        QCOMPARE(dialog.findChild<QPushButton*>("LoginDialogCaptchaImage")->text(), QString("Refresh code"));
        QCOMPARE(dialog.findChild<QPushButton*>("LoginDialogSubmit")->text(), QString("Continue"));
        QCOMPARE(dialog.findChild<QPushButton*>("LoginDialogChangePassword")->text(), QString("Change passphrase"));
    }
    void loginDialogUsesThemeSpecificVectorArtworkAndOwnCloseButton()
    {
        QVERIFY(QFile::exists(QStringLiteral(
            ":/styles/themes/common/login/background-dark.svg")));
        QVERIFY(QFile::exists(QStringLiteral(
            ":/styles/themes/common/login/background-light.svg")));

        QWidget host;
        host.resize(1000, 700);
        host.show();
        QApplication::processEvents();
        LoginDialog dialog(&host);
        dialog.resize(846, 499);
        QVERIFY(dialog.windowFlags().testFlag(Qt::FramelessWindowHint));
        QVERIFY(!dialog.findChild<CustomTitleBar*>());
        auto* close = dialog.findChild<QToolButton*>("LoginDialogCloseButton");
        QVERIFY(close);
        auto* form = dialog.findChild<QWidget*>("LoginDialogForm");
        auto* banner = dialog.findChild<QWidget*>("LoginDialogBanner");
        auto* logo = dialog.findChild<QLabel*>("LoginDialogLogo");
        auto* subtitle = dialog.findChild<QLabel*>("LoginDialogSubtitle");
        auto* footer = dialog.findChild<QLabel*>("LoginDialogFooter");
        auto* accountLabel = dialog.findChild<QLabel*>("LoginDialogAccountLabel");
        auto* account = dialog.findChild<QLineEdit*>("LoginDialogAccount");
        QVERIFY(form && banner && logo && subtitle && footer && accountLabel && account);
        QVERIFY(!form->autoFillBackground());
        QVERIFY(accountLabel->isHidden());
        QCOMPARE(accountLabel->buddy(), account);

        dialog.show();
        QApplication::processEvents();
        QVERIFY(!logo->grab().isNull());
        QVERIFY(subtitle->isVisible());
        QVERIFY(footer->isVisible());
        QVERIFY(close->isVisible());
        QCOMPARE(close->palette().color(QPalette::ButtonText), ThemeTokens::instance()->textPrimary());
        QCOMPARE(banner->geometry(), dialog.rect());
        const QRect formRect(form->mapTo(&dialog,QPoint()),form->size());
        if (logo->isVisible()) {
            QVERIFY(logo->mapTo(&dialog,logo->rect().bottomRight()).x()<formRect.left());
            QVERIFY(formRect.left()>banner->width()/2-30);
        } else QVERIFY(formRect.width()>banner->width()/2);
        QVERIFY(formRect.y()>close->geometry().bottom());
        const QString capture = qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        if (!capture.isEmpty()) {
            QDir().mkpath(capture);
            QVERIFY(dialog.grab().save(capture + "/login-dialog.png"));
        }

        dialog.setLoginTitle("Workspace sign in\n登录到工作区");
        QApplication::processEvents();
        auto* title = dialog.findChild<QLabel*>("LoginDialogTitle");
        QVERIFY(title && title->height() >= title->heightForWidth(title->width()));
        QVERIFY(form->mapTo(&dialog,QPoint()).y() > close->geometry().bottom());
        dialog.setBannerVisible(false);
        QVERIFY(!dialog.isBannerVisible());
        QVERIFY(banner->isVisible()); // the surface stays in place and paints its fallback.
        QTest::mouseClick(close, Qt::LeftButton);
        QTRY_VERIFY(dialog.isHidden());
        QCOMPARE(dialog.result(), int(QDialog::Rejected));
    }
    void loginDialogModalDragRoutesThroughWindowWithoutMovingParent()
    {
        if (QGuiApplication::platformName().contains(QStringLiteral("wayland")))
            QSKIP("Wayland system dragging requires real compositor input.");

        FramelessWidgetWindow host;
        host.resize(1000, 700);
        host.show();
        QApplication::processEvents();
        const QRect hostGeometry = host.geometry();
        LoginDialog dialog(&host);
        dialog.setCaptchaVisible(true);
        dialog.open(); // Match the demo's window-modal entry point and parent type.
        QApplication::processEvents();
        QCOMPARE(dialog.windowModality(), Qt::WindowModal);
        QCOMPARE(QApplication::activeModalWidget(), &dialog);
        QVERIFY(dialog.windowHandle());
        QVERIFY(dialog.windowHandle() != host.windowHandle());
        if (QGuiApplication::platformName() == QStringLiteral("xcb")) {
            QCOMPARE(dialog.windowType(), Qt::Window);
            QCOMPARE(dialog.windowHandle()->transientParent(), host.windowHandle());
        }
        auto* form = dialog.findChild<QWidget*>("LoginDialogForm");
        auto* account = dialog.findChild<QLineEdit*>("LoginDialogAccount");
        auto* password = dialog.findChild<QLineEdit*>("LoginDialogPassword");
        auto* remember = dialog.findChild<QCheckBox*>("LoginDialogRemember");
        auto* close = dialog.findChild<QToolButton*>("LoginDialogCloseButton");
        QVERIFY(form && account && password && remember && close);
        const QSize dialogSize = dialog.size();
        const QPoint originalPosition = dialog.pos();
        QList<QPoint> dragPoints{QPoint(1, 1), QPoint(dialog.width() / 2, 18),
                                QPoint(4, dialog.height() / 2)};
        for (const char* name : {"LoginDialogLogo", "LoginDialogProduct", "LoginDialogTitle",
                                 "LoginDialogSubtitle", "LoginDialogFooter"}) {
            auto* label = dialog.findChild<QLabel*>(name);
            QVERIFY(label);
            const QPoint point=label->mapTo(&dialog,label->rect().center());
            if (label->isVisible() && dialog.rect().contains(point)) dragPoints.append(point);
        }
        // QWindow events exercise Qt's widget hit testing and implicit mouse grab.
        for (const QPoint& point : dragPoints) {
            dialog.move(originalPosition);
            QApplication::processEvents();
            const QPoint destination = dialog.mapToGlobal(point + QPoint(19, 13));
            QTest::mousePress(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier, point);
            QTest::mouseMove(dialog.windowHandle(), point + QPoint(19, 13));
            QTest::mouseRelease(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier,
                                dialog.mapFromGlobal(destination));
            QVERIFY(!QWidget::mouseGrabber());
            // Let the window manager respond before checking the settled position.
            QGuiApplication::sync();
            QCOMPARE(dialog.pos(), originalPosition + QPoint(19, 13));
            QCOMPARE(dialog.size(), dialogSize); // Even the edge moves; it never resizes.
            QCOMPARE(host.geometry(), hostGeometry);
        }

        dialog.move(originalPosition);
        const QPoint background(4,120);
        QTest::mouseClick(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier, background);
        QVERIFY(!QWidget::mouseGrabber());
        QTest::mouseMove(dialog.windowHandle(), QPoint(80, 120));
        QCOMPARE(dialog.pos(), originalPosition);

        // Deactivation cancels movement even if the left button is still down.
        QTest::mousePress(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier, background);
        QEvent deactivate(QEvent::WindowDeactivate);
        QApplication::sendEvent(&dialog, &deactivate);
        QTest::mouseMove(dialog.windowHandle(), QPoint(130, 150));
        QTest::mouseRelease(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier, QPoint(130, 150));
        QCOMPARE(dialog.pos(), originalPosition);
        QVERIFY(!QWidget::mouseGrabber());

        // Direct widget clicks would bypass a stale dialog grab.
        QTest::mouseClick(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier,
                          account->mapTo(&dialog, account->rect().center()));
        QCOMPARE(dialog.focusWidget(), account);
        QTest::keyClicks(account, "test-user");
        QCOMPARE(account->text(), QString("test-user"));
        const QPoint start = account->mapTo(&dialog, account->rect().center());
        const QPoint end = account->mapTo(&dialog, QPoint(8, account->height() / 2));
        QTest::mousePress(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier, start);
        QTest::mouseMove(dialog.windowHandle(), end);
        QTest::mouseRelease(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier, end);
        QVERIFY(account->hasSelectedText());
        QCOMPARE(dialog.pos(), originalPosition);
        QTest::mouseClick(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier,
                          password->mapTo(&dialog, password->rect().center()));
        QCOMPARE(dialog.focusWidget(), password);
        QTest::keyClicks(password, "example-password");
        QCOMPARE(password->text(), QString("example-password"));
        QTest::mouseClick(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier,
                          remember->mapTo(&dialog, remember->rect().center()));
        QVERIFY(remember->isChecked());
        QCOMPARE(dialog.pos(), originalPosition);
        QCOMPARE(host.geometry(), hostGeometry);
        QTest::mouseDClick(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier,
                           QPoint(dialog.width() / 2, 18));
        QVERIFY(!dialog.isMaximized());
        QCOMPARE(dialog.size(), dialogSize);

        QTest::mouseClick(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier,
                          close->mapTo(&dialog, close->rect().center()));
        QTRY_VERIFY(dialog.isHidden());
        QCOMPARE(dialog.result(), int(QDialog::Rejected));
        dialog.open();
        QApplication::processEvents();
        const QPoint reopenedPosition = dialog.pos();
        QTest::mouseMove(dialog.windowHandle(), QPoint(90, 120));
        QCOMPARE(dialog.pos(), reopenedPosition);
        QTest::mousePress(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier, QPoint(90, 120));
        const QPoint destination = dialog.mapToGlobal(QPoint(102, 129));
        QTest::mouseMove(dialog.windowHandle(), QPoint(102, 129));
        QTest::mouseRelease(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier,
                            dialog.mapFromGlobal(destination));
        QCOMPARE(dialog.pos(), reopenedPosition + QPoint(12, 9));
        QCOMPARE(host.geometry(), hostGeometry);
    }
    void loginCancelClearsSensitiveStateForReuse()
    {
        LoginDialog dialog;
        dialog.setAccount("demo");
        dialog.setRemembered(true);
        dialog.setCaptchaVisible(true);
        auto* password = dialog.findChild<QLineEdit*>("LoginDialogPassword");
        auto* captcha = dialog.findChild<QLineEdit*>("LoginDialogCaptcha");
        auto* reveal = dialog.findChild<QCheckBox*>("LoginDialogReveal");
        QVERIFY(password && captcha && reveal);
        QSignalSpy rejected(&dialog, &QDialog::rejected);
        dialog.open();
        password->setText("sample");
        reveal->setChecked(true);
        dialog.hide();
        dialog.open();
        QCOMPARE(password->text(), QString("sample"));
        dialog.setError("Retry");
        QTest::keyClick(password, Qt::Key_Escape);
        QCOMPARE(rejected.count(), 1);
        QVERIFY(password->text().isEmpty() && !reveal->isChecked());
        QCOMPARE(password->echoMode(), QLineEdit::Password);
        QVERIFY(dialog.error().isEmpty());
        dialog.open();
        password->setText("sample");
        captcha->setText("ABCD");
        QTest::keyClick(captcha, Qt::Key_Return);
        QVERIFY(dialog.isBusy());
        dialog.close();
        QCOMPARE(rejected.count(), 2);
        dialog.open();
        QVERIFY(!dialog.isBusy() && password->isEnabled());
        QVERIFY(password->text().isEmpty() && captcha->text().isEmpty());
        QCOMPARE(dialog.account(), QString("demo"));
        QVERIFY(dialog.isRemembered());
    }
    void loginDialogCaptchaIsAQuietClickableImage()
    {
        LoginDialog dialog;
        dialog.setCaptchaVisible(true);
        QPixmap picture(88, 28);
        picture.fill(QColor(80, 140, 220));
        dialog.setCaptchaPixmap(picture);
        dialog.open();
        QApplication::processEvents();
        auto* image = dialog.findChild<QPushButton*>("LoginDialogCaptchaImage");
        auto* account = dialog.findChild<QLineEdit*>("LoginDialogAccount");
        QVERIFY(image && account && dialog.windowHandle());
        QVERIFY(!image->autoDefault());
        QVERIFY(!image->isDefault());
        QSignalSpy refreshed(&dialog, &LoginDialog::captchaRefreshRequested);
        QSignalSpy submitted(&dialog, &LoginDialog::loginRequested);
        const QPoint imageCenter = image->mapTo(&dialog, image->rect().center());
        account->setFocus();
        QTest::mouseMove(dialog.windowHandle(), QPoint(80, 100));
        const QImage idle = render(*image);
        QTest::mouseMove(dialog.windowHandle(), imageCenter);
        QCOMPARE(render(*image), idle);
        image->click();
        QCOMPARE(refreshed.count(), 1);
        QCOMPARE(submitted.count(), 0);
        image->setFocus(Qt::TabFocusReason);
        QTest::keyClick(image, Qt::Key_Space);
        QCOMPARE(refreshed.count(), 2);
        QCOMPARE(submitted.count(), 0);
        dialog.setBusy(true);
        QVERIFY(!image->isEnabled());
        QTest::mouseClick(dialog.windowHandle(), Qt::LeftButton, Qt::NoModifier, imageCenter);
        QTest::keyClick(image, Qt::Key_Space);
        QCOMPARE(refreshed.count(), 2);
        QCOMPARE(submitted.count(), 0);
    }
    void loginDialogArtworkFollowsThemeAndCoversCorners()
    {
        auto* manager = StyleManagerAdapter::instance();
        const QString previousTheme = manager->currentTheme();
        struct RestoreTheme {
            acss::QtAdvancedStylesheet* manager;
            QString theme;
            ~RestoreTheme()
            {
                if (!theme.isEmpty()) {
                    manager->setCurrentTheme(theme);
                    manager->updateTheme();
                }
            }
        } restore{manager, previousTheme};

        LoginDialog dialog;
        dialog.resize(846, 499);
        dialog.show();
        QApplication::processEvents();
        auto* banner = dialog.findChild<QWidget*>("LoginDialogBanner");
        QVERIFY(banner);

        for (const QString& theme : {QStringLiteral("dark"), QStringLiteral("light"), QStringLiteral("sg-blue")}) {
            QVERIFY(manager->setCurrentTheme(theme));
            QVERIFY(manager->updateTheme());
            QApplication::processEvents();
            const QImage image = banner->grab().toImage();
            QVERIFY(!image.isNull());
            for (const QPoint& corner : {QPoint(0, 0), QPoint(image.width() - 1, 0),
                                         QPoint(0, image.height() - 1),
                                         QPoint(image.width() - 1, image.height() - 1)})
                QCOMPARE(image.pixelColor(corner).alpha(), 255);

            const QColor formSurface = image.pixelColor(image.width() - 6, image.height() / 2);
            if (theme == QStringLiteral("light")) QVERIFY(formSurface.lightness() > 150);
            else QVERIFY(formSurface.lightness() < 150);

            const QString captureDir = qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
            if (!captureDir.isEmpty()) {
                QVERIFY(QDir().mkpath(captureDir));
                QVERIFY(dialog.grab().save(captureDir + "/login-" + theme + ".png"));
            }
        }
    }
    void fileDialogsValidationGeometryAndRepeatedOpen()
    {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const QString selected=directory.filePath("record.txt");
        QFile file(selected); QVERIFY(file.open(QIODevice::WriteOnly)); file.write("sample"); file.close();
        for(int i=0;i<30;++i) { QFile entry(directory.filePath(QString("sample-%1.txt").arg(i))); QVERIFY(entry.open(QIODevice::WriteOnly)); }
        QWidget parent; parent.resize(780,580); parent.show();
        bool inspected=false,invalidBlocked=false,listDominates=false; QString actual;
        for(const QString theme:{QString("light"),QString("dark"),QString("sg-blue")}) {
            auto* manager=StyleManagerAdapter::instance(); QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            for(int iteration=0;iteration<3;++iteration) {
                QTimer::singleShot(60,&parent,[&] {
                    auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if(!dialog)return;
                    auto* view=dialog->findChild<QTreeView*>("FilePickerList");
                    auto* name=dialog->findChild<QLineEdit*>("FilePickerName");
                    auto* filter=dialog->findChild<QComboBox*>("FilePickerFilter");
                    auto* buttons=dialog->findChild<QDialogButtonBox*>();
                    inspected=view&&name&&filter&&buttons;
                    if(!inspected) { dialog->reject(); return; }
                    listDominates=view->height()>(dialog->height()>=480?dialog->height()/2:dialog->height()/3);
                    inspected=inspected && filter->count()==1 && dialog->width()>=qMin(600,WindowPlacement::screenFor(dialog)->availableGeometry().width()-24) && dialog->width()<=WindowPlacement::screenFor(dialog)->availableGeometry().width();
                    name->setText("missing.txt"); buttons->button(QDialogButtonBox::Ok)->click(); invalidBlocked=dialog->isVisible();
                    dialog->findChild<QToolButton*>("FilePickerRefresh")->click();
                    QTest::qWait(20);
                    name->setText("record.txt");
                    const QString captures=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
                    if(!captures.isEmpty() && iteration==0) { QDir().mkpath(captures); dialog->grab().save(captures+"/file-picker-"+theme+".png"); }
                    buttons->button(QDialogButtonBox::Ok)->click();
                });
                actual=DialogUtils::openFile(&parent,"打开录音",directory.path(),"Text (*.txt)");
                QVERIFY(inspected); QVERIFY(invalidBlocked); QVERIFY(listDominates); QCOMPARE(actual,selected);
            }
        }
        QTimer::singleShot(30,&parent,[] { if(auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()))dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click(); });
        QCOMPARE(DialogUtils::openDirectory(&parent,QString(),directory.path()),directory.path());
        bool confirmationSeen=false,saveRemainsOpen=false;
        QTimer::singleShot(30,&parent,[&] {
            auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if(!dialog)return;
            dialog->findChild<QLineEdit*>("FilePickerName")->setText("record.txt");
            QTimer::singleShot(20,dialog,[&] {
                auto* confirm=qobject_cast<QDialog*>(QApplication::activeModalWidget());
                confirmationSeen=confirm && !confirm->findChild<QLineEdit*>("FilePickerName");
                if(confirm)confirm->reject();
            });
            dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
            saveRemainsOpen=dialog->isVisible(); dialog->reject();
        });
        QVERIFY(DialogUtils::saveFile(&parent,QString(),directory.path(),"Text (*.txt)").isEmpty());
        QVERIFY(confirmationSeen); QVERIFY(saveRemainsOpen);
        QVERIFY(file.open(QIODevice::ReadOnly)); QCOMPARE(file.readAll(),QByteArray("sample"));
    }
    void saveSuffixConfirmsFinalPathAndSurvivesParentClose()
    {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QFile file(directory.filePath("样本.png")); QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("original"); file.close();
        QWidget parent; int questions=0; bool finalName=false, stillOpen=false;
        QTimer::singleShot(40,&parent,[&] {
            auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!dialog) return;
            dialog->findChild<QLineEdit*>("FilePickerName")->setText("样本");
            QTimer::singleShot(25,dialog,[&] {
                auto* confirm=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!confirm) return;
                if (auto* message=confirm->findChild<QScrollArea*>("DialogMessageScroll")) {
                    ++questions; finalName=message->accessibleName().contains(file.fileName());
                }
                confirm->reject();
            });
            dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
            stillOpen=dialog->isVisible(); dialog->reject();
        });
        QVERIFY(DialogUtils::saveFileWithSuffix(&parent,{},directory.path(),"PNG (*.png)","png").isEmpty());
        QCOMPARE(questions,1); QVERIFY(finalName); QVERIFY(stillOpen);
        QVERIFY(file.open(QIODevice::ReadOnly)); QCOMPARE(file.readAll(),QByteArray("original"));
        auto* transient=new QWidget;
        QTimer::singleShot(40,transient,&QObject::deleteLater);
        QVERIFY(DialogUtils::saveFileWithSuffix(transient,{},directory.path(),"PNG (*.png)","png").isEmpty());
    }
    void embeddedLoginKeepsLayoutAndConsumesEnter()
    {
        QDialog host;
        auto* layout = new QVBoxLayout(&host);
        auto* login = new LoginWidget(&host);
        auto* outer = new QPushButton("Continue", &host);
        outer->setDefault(true);
        layout->addWidget(login);
        layout->addWidget(outer);
        auto* account = login->findChild<QLineEdit*>("LoginAccount");
        auto* password = login->findChild<QLineEdit*>("LoginPassword");
        auto* submit = login->findChild<QPushButton*>("LoginSubmit");
        auto* error = login->findChild<QLabel*>("LoginError");
        QVERIFY(account && password && submit && error);
        QSignalSpy outside(outer, &QPushButton::clicked);
        QSignalSpy requests(login, &LoginWidget::authenticationRequested);
        host.resize(600, 700);
        host.show();
        host.activateWindow();
        account->setFocus();
        QTRY_VERIFY(account->hasFocus());
        login->setAccount("demo");
        QTest::keyClick(account, Qt::Key_Return);
        QVERIFY(password->hasFocus());
        QCOMPARE(outside.count(), 0);
        for (int size : {16, 24}) {
            QFont f = login->font();
            f.setPixelSize(size);
            login->setFont(f);
            QCoreApplication::processEvents();
            const QRect initial = submit->geometry();
            QTest::keyClick(password, Qt::Key_Enter);
            QVERIFY(error->isVisible());
            QCoreApplication::processEvents();
            QCOMPARE(submit->geometry(), initial);
            const QString message = QString("Retry / 登录失败 <b>literal</b> ").repeated(12);
            login->setError(message);
            QCoreApplication::processEvents();
            QCOMPARE(submit->geometry(), initial);
            QCOMPARE(password->accessibleDescription(), message);
            QVERIFY(error->toolTip().contains("&lt;b&gt;"));
            QVERIFY(error->height() >= error->fontMetrics().height());
            login->setError(QString());
            QCoreApplication::processEvents();
            QCOMPARE(submit->geometry(), initial);
        }
        QCOMPARE(requests.count(), 0);
        password->setText("test");
        QTest::keyClick(password, Qt::Key_Return);
        QCOMPARE(requests.count(), 1);
        QCOMPARE(outside.count(), 0);
        QTest::keyClick(outer, Qt::Key_Return);
        QCOMPARE(outside.count(), 1);
    }
    void loginValidationAsyncStateAndPassword()
    {
        LoginWidget login; login.resize(360,380); login.show();
        auto* password=login.findChild<QLineEdit*>("LoginPassword"); auto* submit=login.findChild<QPushButton*>("LoginSubmit"); QVERIFY(password); QVERIFY(submit);
        QCOMPARE(password->echoMode(),QLineEdit::Password); QSignalSpy request(&login,&LoginWidget::authenticationRequested);
        submit->click(); QCOMPARE(request.count(),0); QVERIFY(!login.findChild<QLabel*>("LoginError")->isHidden());
        login.setAccount(" user "); password->setText(" secret ");
        login.findChild<QCheckBox*>("LoginReveal")->setChecked(true); QCOMPARE(password->echoMode(),QLineEdit::Normal);
        submit->click(); QCOMPARE(request.count(),1); QVERIFY(login.isBusy()); QCOMPARE(password->echoMode(),QLineEdit::Password);
        QCOMPARE(request.first().first().toString(),QString("user")); QCOMPARE(request.first().last().toString(),QString(" secret "));
        submit->click(); QCOMPARE(request.count(),1);
        login.setError("认证服务不可用"); QVERIFY(!login.isBusy()); QVERIFY(submit->isEnabled());
        login.clearPassword(); QVERIFY(password->text().isEmpty());
    }
    void filePickerRefreshRestoresSurvivingSelectionAndSaveDraft()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        for (const QString& name : {QString("a.txt"),QString("b.txt"),QString("c.txt")}) {
            QFile file(dir.filePath(name)); QVERIFY(file.open(QIODevice::WriteOnly));
        }
        bool restored=false, surviving=false;
        QString expectedSurvivor;
        QTimer::singleShot(30,[&] {
            auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (!dialog) return;
            auto* view=dialog->findChild<QTreeView*>("FilePickerList");
            auto* refresh=dialog->findChild<QToolButton*>("FilePickerRefresh");
            if (!view||!refresh) { dialog->reject(); return; }
            for(int i=0;i<50 && view->model()->rowCount(view->rootIndex())<3;++i) QTest::qWait(10);
            const auto root=view->rootIndex();
            if (view->model()->rowCount(root)<3) { dialog->reject(); return; }
            const auto first=view->model()->index(0,0,root);
            const auto second=view->model()->index(1,0,root);
            QTest::mouseClick(view->viewport(),Qt::LeftButton,Qt::NoModifier,view->visualRect(first).center());
            QTest::keyClick(view,Qt::Key_Down,Qt::ShiftModifier);
            if (view->selectionModel()->selectedRows(0).size()!=2) { dialog->reject(); return; }
            const auto chosen=view->selectionModel()->selectedRows(0);
            const QString removedName=chosen.first().data().toString();
            const QString survivingName=chosen.last().data().toString();
            expectedSurvivor=dir.filePath(survivingName);
            refresh->click();
            for(int i=0;i<50 && view->selectionModel()->selectedRows(0).size()!=2;++i) QTest::qWait(10);
            restored=view->selectionModel()->selectedRows(0).size()==2;
            auto* mode=dialog->findChild<QToolButton*>("FilePickerViewMode");
            if (mode&&mode->isVisible()) {
                mode->click(); QTest::qWait(10); mode->click();
                restored=restored&&view->selectionModel()->selectedRows(0).size()==2;
            }
            refresh->click(); QFile::remove(dir.filePath(removedName));
            for(int i=0;i<50 && (view->selectionModel()->selectedRows(0).size()!=1 || view->model()->rowCount(view->rootIndex())!=2);++i) QTest::qWait(10);
            const auto rows=view->selectionModel()->selectedRows(0);
            surviving=rows.size()==1 && rows.first().data().toString()==survivingName;
            if (surviving) dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
            if (dialog->isVisible()) dialog->reject();
        });
        const auto selected=DialogUtils::openFiles(nullptr,"Open",dir.path(),"Text (*.txt)");
        QVERIFY(restored); QVERIFY(surviving);
        QCOMPARE(selected,QStringList({expectedSurvivor}));
        bool draftPreserved=false;
        QTimer::singleShot(30,[&] {
            auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!dialog) return;
            auto* name=dialog->findChild<QLineEdit*>("FilePickerName");
            auto* refresh=dialog->findChild<QToolButton*>("FilePickerRefresh");
            if (!name||!refresh) { dialog->reject(); return; }
            name->setFocus(); name->selectAll(); QTest::keyClicks(name,"draft.txt");
            refresh->click(); QTest::qWait(60);
            if (name->text()!=QString("draft.txt")) { dialog->reject(); return; }
            refresh->click(); name->setFocus(); name->selectAll(); QTest::keyClicks(name,"next.txt");
            QTest::qWait(60);
            draftPreserved=name->text()==QString("next.txt");
            if (draftPreserved) dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
            if (dialog->isVisible()) dialog->reject();
        });
        QCOMPARE(DialogUtils::saveFile(nullptr,"Save",dir.path(),"Text (*.txt)"),dir.filePath("next.txt"));
        QVERIFY(draftPreserved);
    }
    void filePickerRefreshAbandonsObsoletePathAndFilter()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkdir("other"));
        for (const QString& fileName:{QString("file.txt"),QString("other/new.wav")}) {
            QFile file(dir.filePath(fileName)); QVERIFY(file.open(QIODevice::WriteOnly));
        }
        bool valid=false;
        QTimer::singleShot(40,[&] {
            auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if(!dialog) return;
            auto* view=dialog->findChild<QTreeView*>("FilePickerList");
            auto* refresh=dialog->findChild<QToolButton*>("FilePickerRefresh");
            auto* filter=dialog->findChild<QComboBox*>("FilePickerFilter");
            auto* address=dialog->findChild<QLineEdit*>("FilePickerAddress");
            if(!view||!refresh||!filter||!address) { dialog->reject(); return; }
            for(int i=0;i<50 && view->model()->rowCount(view->rootIndex())<2;++i) QTest::qWait(10);
            QModelIndex fileIndex;
            for(int row=0;row<view->model()->rowCount(view->rootIndex());++row) {
                auto index=view->model()->index(row,0,view->rootIndex());
                if(index.data().toString()==QString("file.txt")) fileIndex=index;
            }
            if(!fileIndex.isValid()) { dialog->reject(); return; }
            QTest::mouseClick(view->viewport(),Qt::LeftButton,Qt::NoModifier,view->visualRect(fileIndex).center());
            refresh->click(); filter->setCurrentIndex(1);
            address->setText(dir.filePath("other")); QTest::keyClick(address,Qt::Key_Return);
            for(int i=0;i<50 && view->model()->rowCount(view->rootIndex())!=1;++i) QTest::qWait(10);
            QTest::qWait(30);
            const auto first=view->model()->index(0,0,view->rootIndex());
            valid=view->selectionModel()->selectedRows(0).isEmpty() && first.data().toString()==QString("new.wav") && address->text()==dir.filePath("other");
            if(valid) {
                QTest::mouseClick(view->viewport(),Qt::LeftButton,Qt::NoModifier,view->visualRect(first).center());
                dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
            }
            if (dialog->isVisible()) dialog->reject();
        });
        const auto selected=DialogUtils::openFiles(nullptr,"Open",dir.path(),"Text (*.txt);;Wave (*.wav)");
        QVERIFY(valid); QCOMPARE(selected,QStringList({dir.filePath("other/new.wav")}));
    }
    void publicColorPickerFactoryUpdatesBorrowedOutputAndRespectsOwnership()
    {
        QColor current;
        QPointer<QWidget> body;
        {
            QWidget owner;
            body = basewidgets::makeColorPickerBody(&owner, QColor(17,34,51), &current);
            QVERIFY(body);
            QCOMPARE(body->parentWidget(), &owner);
            QCOMPARE(current.rgba(), QColor(17,34,51).rgba());

            // Drive public Qt child editors, without including the private picker class.
            const auto editors = body->findChildren<QSpinBox*>();
            QCOMPARE(editors.size(), 3);
            editors.at(0)->setValue(64);
            editors.at(1)->setValue(96);
            editors.at(2)->setValue(128);
            QCOMPARE(current, QColor(64,96,128));
        }
        QVERIFY(body.isNull()); // The parent owns and destroys the returned body.
        current = QColor(12,23,34);
        QApplication::processEvents();
        QCOMPARE(current, QColor(12,23,34)); // No retained callback after body destruction.

        // No output pointer is required; unparented bodies remain caller-owned.
        QScopedPointer<QWidget> withoutOutput(
            basewidgets::makeColorPickerBody(nullptr, QColor(22,44,66), nullptr));
        QVERIFY(withoutOutput);
        QVERIFY(!withoutOutput->parentWidget());
        const auto editors = withoutOutput->findChildren<QSpinBox*>();
        QCOMPARE(editors.size(), 3);
        editors.at(0)->setValue(99);
        withoutOutput.reset();
        QApplication::processEvents();
    }
    void colorPickerAreaEndpointsAndKeyboard()
    {
        QWidget host;
        auto* layout=new QVBoxLayout(&host);
        QColor current;
        auto* body=basewidgets::makeColorPickerBody(&host,Qt::red,&current);
        layout->addWidget(body); host.resize(370,640); host.show(); host.activateWindow();
        QApplication::processEvents();
        QCOMPARE(host.width(),370);
        auto* area=body->findChild<QWidget*>("ColorPickerArea"); QVERIFY(area);
        auto* hue=body->findChild<QSlider*>(); QVERIFY(hue);
        area->setFocus(Qt::TabFocusReason);
        QTRY_VERIFY(area->hasFocus());
        const QImage focusedArea=render(*area);
        const QImage idleHue=render(*hue);
        QTest::keyClick(area,Qt::Key_Tab);
        QTRY_VERIFY(hue->hasFocus());
        QCOMPARE(render(*area),focusedArea);
        QCOMPARE(render(*hue),idleHue);
        QTest::keyClick(hue,Qt::Key_Up); QCOMPARE(current.hue(),1);
        QTest::keyClick(hue,Qt::Key_Down); QCOMPARE(current.hue(),0);

        QTest::mouseClick(area,Qt::RightButton,Qt::NoModifier,area->rect().center());
        QCOMPARE(current.rgba(),QColor(Qt::red).rgba());
        QTest::mouseClick(area,Qt::LeftButton,Qt::NoModifier,area->rect().topRight());
        QCOMPARE(current.saturation(),255); QCOMPARE(current.value(),255);
        QTest::mouseClick(area,Qt::LeftButton,Qt::NoModifier,area->rect().bottomRight());
        QCOMPARE(current.value(),0);
        QTest::keyClick(area,Qt::Key_PageUp); QCOMPARE(current.value(),255);
        QTest::keyClick(area,Qt::Key_Home); QCOMPARE(current.saturation(),0);
        QVERIFY(!area->accessibleDescription().isEmpty());
    }
    void colorPickerDialogAcceptsPreviewAndCancelsDraft()
    {
        const QColor initial(Qt::red);
        for(bool accept:{true,false}) {
            QTimer::singleShot(30,[accept] {
                auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if(!dialog) return;
                auto* area=dialog->findChild<QWidget*>("ColorPickerArea");
                if(!area) { dialog->reject(); return; }
                QTest::mouseClick(dialog->windowHandle(),Qt::LeftButton,Qt::NoModifier,area->mapTo(dialog,area->rect().topLeft()));
                if(accept) dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
                else QTest::keyClick(dialog,Qt::Key_Escape);
            });
            QCOMPARE(DialogUtils::pickColor(nullptr,initial).rgba(),(accept?QColor(Qt::white):initial).rgba());
        }
    }
    void shortMessageDialogCentersContent()
    {
        for (const QString theme : {QString("light"),QString("dark"),QString("sg-blue")}) {
            auto* manager=StyleManagerAdapter::instance();
            const QString previous=manager->currentTheme();
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            bool inspected=false;
            QTimer::singleShot(20,[&] {
                auto* dialog=qobject_cast<FramelessDialog*>(QApplication::activeModalWidget());
                if (!dialog) return;
                auto* scroll=dialog->findChild<QScrollArea*>("DialogMessageScroll");
                auto* label=dialog->findChild<QLabel*>("DialogTextLabel");
                auto* icon=dialog->findChild<QLabel*>("DialogMessageIcon");
                if (scroll && label && icon) {
                    const auto centerY=[&](QWidget* w) { return w->mapTo(scroll->viewport(),w->rect().center()).y(); };
                    inspected=scroll->verticalScrollBar()->maximum()==0 &&
                        qAbs(centerY(icon)-centerY(label))<=2 &&
                        qAbs(centerY(label)-scroll->viewport()->rect().center().y())<=2 &&
                        dialog->height()<=dialog->minimumHeight()+label->fontMetrics().height();
                    const QString dir=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
                    if (!dir.isEmpty()) dialog->grab().save(dir+"/short-message-"+theme+".png");
                }
                dialog->accept();
            });
            DialogUtils::messageSuccess(nullptr,"成功","这是一个成功提示");
            QVERIFY(inspected);
            QVERIFY(manager->setCurrentTheme(previous)); QVERIFY(manager->updateTheme());
        }
    }
    void libraryDialogsFocusAndScrollLongPrompts()
    {
        const QString prompt=QStringLiteral("长说明 Mixed text ")+QString(2500,'W')+QStringLiteral(" END-MARKER");
        for (int kind=0;kind<3;++kind) {
            bool focused=false, scrollable=false, accepted=false;
            QTimer::singleShot(30,[&] {
                auto* dialog=qobject_cast<FramelessDialog*>(QApplication::activeModalWidget());
                if (!dialog) return;
                auto* label=dialog->findChild<QLabel*>("DialogInputLabel");
                auto* scroll=dialog->findChild<QScrollArea*>("DialogInputScroll");
                focused=label&&label->buddy()&&label->buddy()->hasFocus();
                if (focused) {
                    QTest::keyClick(dialog->windowHandle(),Qt::Key_2);
                    QTest::keyClick(dialog->windowHandle(),Qt::Key_3);
                }
                if (scroll) {
                    scrollable=scroll->verticalScrollBar()->maximum()>0 && label->height()>=label->heightForWidth(label->width());
                    scroll->setFocus(); QTest::keyClick(scroll,Qt::Key_End);
                    scrollable=scrollable&&scroll->verticalScrollBar()->value()==scroll->verticalScrollBar()->maximum();
                }
                dialog->accept();
            });
            if (kind==0) QCOMPARE(DialogUtils::inputText(nullptr,"Input",prompt,"old",&accepted),QString("23"));
            else if (kind==1) QCOMPARE(DialogUtils::inputInt(nullptr,"Input",prompt,7,0,100,1,&accepted),23);
            else QCOMPARE(DialogUtils::inputDouble(nullptr,"Input",prompt,1.25,0.0,100.0,2,&accepted),23.0);
            QVERIFY(focused); QVERIFY(scrollable); QVERIFY(accepted);
        }
        bool messageReadable=false;
        QTimer::singleShot(30,[&] {
            auto* dialog=qobject_cast<FramelessDialog*>(QApplication::activeModalWidget());
            if (!dialog) return;
            auto* scroll=dialog->findChild<QScrollArea*>("DialogMessageScroll");
            auto* label=dialog->findChild<QLabel*>("DialogTextLabel");
            if (scroll&&label) {
                scroll->setFocus(); QTest::keyClick(scroll,Qt::Key_End);
                messageReadable=label->height()>=label->heightForWidth(label->width()) && scroll->verticalScrollBar()->maximum()>0 && scroll->verticalScrollBar()->value()==scroll->verticalScrollBar()->maximum();
            }
            dialog->accept();
        });
        QVERIFY(DialogUtils::askQuestion(nullptr,"Question",prompt)); QVERIFY(messageReadable);
    }
    void libraryInputDialogsReportAcceptedAndPreserveCancellation()
    {
        // 0: unchanged acceptance, 1: cancel button, 2: Escape, 3: window close,
        // 4: changed acceptance. No business/application service is involved.
        for (int kind=0; kind<3; ++kind) {
            for (int finish=0; finish<5; ++finish) {
                bool accepted=true, inspected=false, labelContract=false, clearedBeforeExec=false;
                const QString prompt=QStringLiteral("<b>参数(&N)</b> ")+QStringLiteral("长标签用于检查自动换行 ").repeated(16);
                QTimer::singleShot(0,[&] {
                    auto* dialog=qobject_cast<FramelessDialog*>(QApplication::activeModalWidget());
                    if (!dialog) return;
                    inspected=true; clearedBeforeExec=!accepted;
                    auto* label=dialog->findChild<QLabel*>("DialogInputLabel");
                    auto* buttons=dialog->findChild<QDialogButtonBox*>("dialogBtnBox");
                    QWidget* input=label ? label->buddy() : nullptr;
                    labelContract=label && input && label->text()==prompt
                        && label->textFormat()==Qt::PlainText && label->wordWrap()
                        && label->sizePolicy().horizontalPolicy()==QSizePolicy::Ignored
                        && input->accessibleName()==prompt
                        && label->heightForWidth(180)>label->heightForWidth(360);
                    // Change the draft even when cancelling: it must not escape.
                    if (finish!=0 && input) {
                        if (kind==0) qobject_cast<QLineEdit*>(input)->setText("updated");
                        else if (kind==1) qobject_cast<QSpinBox*>(input)->setValue(23);
                        else qobject_cast<QDoubleSpinBox*>(input)->setValue(2.5);
                    }
                    if (!buttons) { dialog->reject(); return; }
                    if (finish==1) buttons->button(QDialogButtonBox::Cancel)->click();
                    else if (finish==2) QTest::keyClick(dialog,Qt::Key_Escape);
                    else if (finish==3) dialog->close();
                    else buttons->button(QDialogButtonBox::Ok)->click();
                });
                if (kind==0) {
                    const QString result=DialogUtils::inputText(nullptr,"Input",prompt,QString(),&accepted);
                    QCOMPARE(result,finish==4 ? QString("updated") : QString());
                } else if (kind==1) {
                    const int result=DialogUtils::inputInt(nullptr,"Input",prompt,7,0,100,1,&accepted);
                    QCOMPARE(result,finish==4 ? 23 : 7);
                } else {
                    const double result=DialogUtils::inputDouble(nullptr,"Input",prompt,1.25,0.0,100.0,2,&accepted);
                    QCOMPARE(result,finish==4 ? 2.5 : 1.25);
                }
                QVERIFY(inspected); QVERIFY(labelContract); QVERIFY(clearedBeforeExec);
                QCOMPARE(accepted,finish==0 || finish==4);
            }
        }
        // Compile and exercise each unchanged legacy overload.
        const auto cancel=[] {
            QTimer::singleShot(0,[] {
                if (auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget())) dialog->reject();
            });
        };
        cancel(); QCOMPARE(DialogUtils::inputText(nullptr,"Input","Value","old"),QString());
        cancel(); QCOMPARE(DialogUtils::inputInt(nullptr,"Input","Value",7),7);
        cancel(); QCOMPARE(DialogUtils::inputDouble(nullptr,"Input","Value",1.25),1.25);
    }
    void libraryInputDialogBuddyMovesFocus()
    {
        bool inspected=false, focused=false, accepted=false;
        QTimer::singleShot(0,[&] {
            auto* dialog=qobject_cast<FramelessDialog*>(QApplication::activeModalWidget());
            if (!dialog) return;
            inspected=true;
            auto* label=dialog->findChild<QLabel*>("DialogInputLabel");
            auto* buttons=dialog->findChild<QDialogButtonBox*>("dialogBtnBox");
            if (label && label->buddy() && buttons) {
                dialog->activateWindow();
                buttons->button(QDialogButtonBox::Cancel)->setFocus();
                QTest::qWait(1);
                QTest::keyClick(dialog,Qt::Key_N,Qt::AltModifier);
                focused=label->buddy()->hasFocus();
            }
            dialog->reject();
        });
        DialogUtils::inputText(nullptr,"Input",QStringLiteral("名称(&N)"),QString(),&accepted);
        QVERIFY(inspected); QVERIFY(focused); QVERIFY(!accepted);
    }
    void libraryLoginFieldErrorsClearOnRetry()
    {
        LoginWidget login;
        auto* account=login.findChild<QLineEdit*>("LoginAccount");
        auto* password=login.findChild<QLineEdit*>("LoginPassword");
        auto* error=login.findChild<QLabel*>("LoginError");
        auto* submit=login.findChild<QPushButton*>("LoginSubmit");
        QVERIFY(account); QVERIFY(password); QVERIFY(error); QVERIFY(submit);
        QSignalSpy request(&login,&LoginWidget::authenticationRequested);
        submit->click();
        QCOMPARE(account->accessibleDescription(),error->text());
        QVERIFY(!account->accessibleDescription().isEmpty());
        QVERIFY(password->accessibleDescription().isEmpty());
        login.setAccount("user"); submit->click();
        QVERIFY(account->accessibleDescription().isEmpty());
        QCOMPARE(password->accessibleDescription(),error->text());
        QVERIFY(!password->accessibleDescription().isEmpty());
        password->setText("secret"); submit->click();
        QCOMPARE(request.count(),1); QVERIFY(login.isBusy()); QVERIFY(error->isHidden());
        QVERIFY(account->accessibleDescription().isEmpty());
        QVERIFY(password->accessibleDescription().isEmpty());
        login.setError("Authentication service unavailable");
        QVERIFY(!login.isBusy()); QVERIFY(account->accessibleDescription().isEmpty());
        QCOMPARE(password->accessibleDescription(),QString("Authentication service unavailable"));
        submit->click(); QCOMPARE(request.count(),2); QVERIFY(password->accessibleDescription().isEmpty());
        login.setError("Another failure"); login.setError(QString());
        QVERIFY(error->isHidden()); QVERIFY(account->accessibleDescription().isEmpty());
        QVERIFY(password->accessibleDescription().isEmpty());
    }
    void dialogContentAndTitleButtons()
    {
        FramelessDialog dialog;
        auto* first = new QLabel("First"); dialog.setContentWidget(first);
        QPointer<QWidget> old = first;
        auto* second = new QLabel("Second"); dialog.setContentWidget(second);
        QCOMPARE(dialog.contentWidget(),second); QVERIFY(old->isHidden());
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete); QVERIFY(old.isNull());
        QCOMPARE(second->parentWidget()->layout()->count(),1);
        dialog.setTitle("Dialog title"); QCOMPARE(dialog.windowTitle(),QString("Dialog title"));
        auto* title = dialog.findChild<CustomTitleBar*>(); QVERIFY(title);
        title->setButtonsVisible(false,false,true); title->updateForWindowState();
        QVERIFY(title->findChild<QToolButton*>("TitleBarMinButton")->isHidden());
        QVERIFY(title->findChild<QToolButton*>("TitleBarMaxButton")->isHidden());
        dialog.setContentWidget(nullptr); QVERIFY(!dialog.contentWidget());
    }
    void dialogSurfaceAndTextButtons()
    {
        auto* manager=StyleManagerAdapter::instance();
        QWidget parent; parent.resize(700,460); parent.show();
        FramelessDialog dialog(true,&parent); dialog.setTitle("请确认");
        auto* body=new QLabel("是否关闭软件？"); dialog.setContentWidget(body);
        dialog.resize(420,260); dialog.show(); QTest::qWait(20);
        QVERIFY(!dialog.testAttribute(Qt::WA_ShowWithoutActivating));
        auto* box=dialog.findChild<QDialogButtonBox*>(); QVERIFY(box);
        QCOMPARE(dialog.style()->styleHint(QStyle::SH_DialogButtonBox_ButtonsHaveIcons),0);
        for (const QString theme : {QString("dark"),QString("light")}) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            QApplication::processEvents();
            for (auto* button:box->buttons()) QVERIFY(button->icon().isNull());
            const QImage image=render(dialog);
            QCOMPARE(image.pixelColor(0,dialog.height()/2),ThemeTokens::instance()->border());
            QCOMPARE(image.pixelColor(4,dialog.height()/2),ThemeTokens::instance()->bg1());
            QVERIFY(dialog.palette().color(QPalette::Window)!=parent.palette().color(QPalette::Window));
            const QString capture=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
            if (!capture.isEmpty()) { QDir().mkpath(capture); QVERIFY(dialog.grab().save(capture+"/dialog-"+theme+".png")); }
        }
        dialog.setCustomDialogBtn(false,true);
        QVERIFY(!box->button(QDialogButtonBox::Ok)->isDefault());
        dialog.setCustomDialogBtn(true,true);
        QVERIFY(box->button(QDialogButtonBox::Ok)->isDefault());
        QVERIFY(manager->setCurrentTheme("dark")); QVERIFY(manager->updateTheme());
    }
    void dialogDragRecoversAfterMissedRelease()
    {
#ifdef Q_OS_LINUX
        FramelessDialog dialog; dialog.setContentWidget(new QLabel("Drag check"));
        dialog.move(60,60); dialog.resize(420,260); dialog.show(); QTest::qWait(20);
        auto* title=dialog.findChild<CustomTitleBar*>(); QVERIFY(title);
        const QPoint point(title->width()/2,title->height()/2);
        auto sendMouse=[&](QEvent::Type type,const QPoint& global,Qt::MouseButton button,Qt::MouseButtons buttons) {
            QMouseEvent mouse(type,title->mapFromGlobal(global),global,button,buttons,Qt::NoModifier);
            QApplication::sendEvent(title,&mouse);
        };
        QPoint origin=title->mapToGlobal(point);
        const QPoint before=dialog.pos();
        sendMouse(QEvent::MouseButtonPress,origin,Qt::LeftButton,Qt::LeftButton);
        sendMouse(QEvent::MouseMove,origin+QPoint(25,15),Qt::NoButton,Qt::LeftButton);
        QVERIFY(dialog.pos()!=before); // offscreen exercises the manual fallback
        const QPoint dragged=dialog.pos();
        sendMouse(QEvent::MouseMove,origin+QPoint(50,30),Qt::NoButton,Qt::NoButton);
        QCOMPARE(dialog.pos(),dragged); // missing release no longer leaves dragging active
        origin=title->mapToGlobal(point);
        sendMouse(QEvent::MouseButtonPress,origin,Qt::LeftButton,Qt::LeftButton);
        QEvent lostGrab(QEvent::UngrabMouse); QApplication::sendEvent(title,&lostGrab);
        sendMouse(QEvent::MouseMove,origin+QPoint(30,20),Qt::NoButton,Qt::LeftButton);
        QCOMPARE(dialog.pos(),dragged);
        QTest::mouseRelease(title,Qt::LeftButton);
        auto* button=dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
        // QWindow input goes through the same widget hit-test/enter/leave dispatcher as
        // platform events. QWidget mouseMove only warps the offscreen cursor, which may
        // not deliver hover transitions at fractional DPR after moving a top-level window.
        QTest::mouseMove(dialog.windowHandle(),title->mapTo(&dialog,point));
        QApplication::processEvents(); const QImage idle=render(*button);
        QTest::mouseMove(dialog.windowHandle(),button->mapTo(&dialog,button->rect().center()));
        QApplication::processEvents();
        QVERIFY(button->underMouse()); QVERIFY(render(*button)!=idle);
        QSignalSpy clicks(button,&QPushButton::clicked);
        QTest::mouseClick(dialog.windowHandle(),Qt::LeftButton,Qt::NoModifier,
                          button->mapTo(&dialog,button->rect().center()));
        QCOMPARE(clicks.count(),1);
#endif
    }
    void dialogDragUsesTitleTextAndKeepsParentStill()
    {
#ifdef Q_OS_LINUX
        QWidget parent; parent.resize(900,620); parent.show();
        FramelessDialog dialog(true,&parent);
        dialog.setTitle("录音详情");
        dialog.setContentWidget(new QLabel("body"));
        dialog.resize(420,260);
        dialog.show();
        QTest::qWait(20);
        auto* title=dialog.findChild<CustomTitleBar*>(); QVERIFY(title);
        auto* label=title->findChild<QLabel*>("TitleLabel"); QVERIFY(label);
        // 标题文字是鼠标透明子控件，必须和空白区域一样可以开始拖动。
        const QPoint local=label->geometry().center();
        const QPoint global=title->mapToGlobal(local);
        const QPoint dialogBefore=dialog.pos();
        const QPoint parentBefore=parent.pos();
        auto sendMouse=[&](QEvent::Type type,const QPoint& globalPoint,Qt::MouseButton button,Qt::MouseButtons buttons) {
            QMouseEvent event(type,title->mapFromGlobal(globalPoint),globalPoint,button,buttons,Qt::NoModifier);
            QApplication::sendEvent(title,&event);
        };
        sendMouse(QEvent::MouseButtonPress,global,Qt::LeftButton,Qt::LeftButton);
        sendMouse(QEvent::MouseMove,global+QPoint(36,24),Qt::NoButton,Qt::LeftButton);
        QCOMPARE(dialog.pos(),dialogBefore+QPoint(36,24));
        QCOMPARE(parent.pos(),parentBefore); // 拖动弹窗不得移动父窗口。
        sendMouse(QEvent::MouseButtonRelease,global+QPoint(36,24),Qt::LeftButton,Qt::NoButton);

        // 模态与非模态使用同一枚举配置；showWithModality 不阻塞调用栈。
        dialog.setDialogModality(FramelessDialog::Modality::ApplicationModal);
        QCOMPARE(dialog.windowModality(),Qt::ApplicationModal);
        QCOMPARE(dialog.dialogModality(),FramelessDialog::Modality::ApplicationModal);
        dialog.setDialogModality(FramelessDialog::Modality::WindowModal);
        QCOMPARE(dialog.windowModality(),Qt::WindowModal);
        dialog.setDialogModality(FramelessDialog::Modality::NonModal);
        QCOMPARE(dialog.windowModality(),Qt::NonModal);
#endif
    }

};
int runDialogHostTest()
{
    DialogsTests checks;
    char name[]="basewidgets.Dialogs", test[]="modalHostLifetime";
    char* args[]={name,test,nullptr};
    return QTest::qExec(&checks,2,args);
}
int runDialogsTests() { DialogsTests checks; char name[]="basewidgets.Dialogs"; char* args[]={name,nullptr}; return QTest::qExec(&checks,1,args); }
#include "TestDialogs.moc"

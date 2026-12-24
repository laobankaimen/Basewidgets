#include <basewidgets/Containers/ResultState.h>
#include "../support/TestSupport.h"
#include <QTranslator>
#include <QStyleOptionComboBox>

namespace {
QFont largerFont(QFont font) {
    if(font.pixelSize()>0)font.setPixelSize(qRound(font.pixelSize()*1.5));
    else font.setPointSizeF(font.pointSizeF()*1.5);
    return font;
}
void captureWidget(QWidget& widget,const QString& name) {
    const QString directory=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
    if(!directory.isEmpty()) { QVERIFY(QDir().mkpath(directory)); QVERIFY(widget.grab().save(directory+"/"+name+".png")); }
}
class EnglishTranslator : public QTranslator {
public:
    bool isEmpty() const override { return false; }
    QString translate(const char*,const char* source,const char*,int) const override {
        const QString text=QString::fromUtf8(source);
        if(text=="搜索…")return "Search…";
        if(text=="搜索")return "Search";
        if(text=="立即搜索")return "Search now";
        if(text=="关闭提示")return "Dismiss";
        if(text=="登录")return "Sign in";
        if(text=="欢迎登录")return "Welcome back";
        if(text=="请输入账号")return "Enter account";
        if(text=="修改密码")return "Change password";
        if(text=="显示密码")return "Show password";
        if(text=="正在登录…")return "Signing in to your workspace…";
        if(text=="关闭")return "Close";
        if(text=="认证由本地服务处理")return "Local authentication";
        if(text=="每页")return "Items per page";
        if(text=="跳转")return "Go to page";
        if(text=="首页")return "First page";
        if(text=="上一页")return "Previous page";
        if(text=="下一页")return "Next page";
        if(text=="尾页")return "Last page";
        if(text=="全部已读")return "Mark all as read";
        if(text=="仅未读")return "Unread messages only";
        if(text=="关闭提示")return "Dismiss message";
        return {};
    }
};
}
class TypographyTests : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { StyleManagerAdapter::initialize(QString(),"themes","light"); }
#ifdef BW_TEST_QM
    void installedEnglishCatalog()
    {
        QTranslator english; QVERIFY(english.load(QString::fromUtf8(BW_TEST_QM)));
        EmptyState empty, custom; custom.setTitle("暂无数据");
        ResultState result; result.setState(ResultState::State::NoMatch); result.setDescription("draft");
        SearchEdit search; search.setText("abc"); search.selectAll();
        NotificationPanel panel; panel.resize(400,520); panel.setTitle("Inbox / 收件箱");
        panel.show(); panel.activateWindow(); QTRY_VERIFY(panel.isActiveWindow());
        auto* count=panel.findChild<QLabel*>("NotificationCount");
        auto* clear=panel.findChild<QPushButton*>("NotificationClear");
        auto* cancel=panel.findChild<QPushButton*>("NotificationClearCancel");
        auto* question=panel.findChild<QLabel*>("NotificationClearQuestion");
        auto* list=panel.findChild<QListView*>("NotificationList");
        QVERIFY(count && clear && cancel && question && list);
        QVERIFY(qApp->installTranslator(&english));
        QTRY_COMPARE(result.accessibleName(),QString("No results"));
        QCOMPARE(result.description(),QString("draft"));
        QTRY_COMPARE(empty.title(),QString("No data")); QCOMPARE(custom.title(),QString("暂无数据"));
        QCOMPARE(search.actions().first()->toolTip(),QString("Search now")); QCOMPARE(search.selectedText(),QString("abc"));
        for (const int n:{0,1,2,1000}) {
            NotificationModel model; model.setMaximumCount(1000);
            for (int i=0;i<n;++i) model.addMessage({QString::number(i),"标题","Body"});
            panel.setModel(&model);
            QFont f=panel.font(); f.setPixelSize(n>1 ? 24 : 16); panel.setFont(f);
            panel.setLayoutDirection(n==2 ? Qt::RightToLeft : Qt::LeftToRight);
            QCOMPARE(count->text(),QString(n==1 ? "1 message · 1 unread" : "%1 messages · %1 unread").replace("%1",QString::number(n)));
            if (n==0) { QVERIFY(!clear->isEnabled()); continue; }
            QVERIFY(model.index(0).data(Qt::AccessibleTextRole).toString().contains("unread · Info"));
            list->setCurrentIndex(list->model()->index(n/2,0));
            list->scrollTo(list->currentIndex(),QAbstractItemView::PositionAtCenter);
            clear->click(); QTRY_VERIFY(cancel->hasFocus());
            const auto selected=list->currentIndex().data(NotificationModel::IdRole);
            const auto offset=list->verticalScrollBar()->value();
            QVERIFY(question->text().startsWith(n==1?QString("Clear 1 message?"):QString("Clear all %1 messages?").arg(n)));
            QVERIFY(qApp->removeTranslator(&english)); QTRY_COMPARE(cancel->text(),QString("取消"));
            QCOMPARE(empty.title(),QString("暂无数据"));
            QVERIFY(qApp->installTranslator(&english)); QTRY_COMPARE(cancel->text(),QString("Cancel"));
            QCOMPARE(panel.findChild<QLabel*>("NotificationTitle")->text(),QString("Inbox / 收件箱"));
            QCOMPARE(list->currentIndex().data(NotificationModel::IdRole),selected);
            QCOMPARE(list->verticalScrollBar()->value(),offset); QVERIFY(cancel->hasFocus());
            QTest::keyClick(cancel,Qt::Key_Escape); QCOMPARE(model.rowCount(),n);
        }
        QVERIFY(qApp->removeTranslator(&english));
        QTRY_COMPARE(clear->text(),QString("清空消息"));
    }
#endif
    void feedbackAndSearchLanguageChange()
    {
        EnglishTranslator translator;
        QWidget host; host.resize(640,480);
        SearchEdit search(&host),custom(&host);
        custom.setPlaceholderText("Filter files"); custom.setAccessibleName("File filter");
        MessageBanner banner(&host); banner.setMessage("Caller message");
        Toast toast(&host); host.show(); toast.showMessage("Result",FeedbackTone::Info,0);
        QSignalSpy requests(&search,&SearchEdit::searchRequested);
        search.setText("station_1"); search.setSelection(0,7);
        QVERIFY(qApp->installTranslator(&translator));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::LanguageChange);
        QCOMPARE(search.placeholderText(),QString("Search…"));
        QCOMPARE(search.accessibleName(),QString("Search"));
        QCOMPARE(search.actions().first()->toolTip(),QString("Search now"));
        QCOMPARE(search.selectedText(),QString("station"));
        QCOMPARE(custom.placeholderText(),QString("Filter files"));
        QCOMPARE(custom.accessibleName(),QString("File filter"));
        for (const auto name : {"MessageBannerClose","ToastClose"}) {
            auto* close=host.findChild<QWidget*>(name); QVERIFY(close);
            QCOMPARE(close->accessibleName(),QString("Dismiss")); QCOMPARE(close->toolTip(),close->accessibleName());
        }
        QCOMPARE(banner.message(),QString("Caller message")); QCOMPARE(toast.message(),QString("Result"));
        QVERIFY(qApp->removeTranslator(&translator));
        QTRY_COMPARE(search.placeholderText(),QString("搜索…"));
        QTRY_COMPARE(requests.count(),1); QCOMPARE(requests.first().first().toString(),QString("station_1"));
    }
    void loginRuntimeLanguageAndPixelFont()
    {
        const QFont original = qApp->font();
        QFont pixels = original;
        pixels.setPixelSize(16);
        qApp->setFont(pixels);
        LoginDialog dialog;
        auto* account = dialog.findChild<QLineEdit*>("LoginDialogAccount");
        const int fieldPixels = account ? account->font().pixelSize() : -1;
        qApp->setFont(original);
        QVERIFY(account);
        QVERIFY(fieldPixels > 0 && fieldPixels <= 16);
        pixels.setPixelSize(24);
        dialog.setFont(pixels);
        QVERIFY(account->font().pixelSize() > fieldPixels);
        dialog.setAccount("alice");
        dialog.setChangePasswordText("修改密码"); // 与初始默认值相同，也属于调用方的文案。
        dialog.setFooterText(QString());
        dialog.setRemembered(true);
        dialog.setCaptchaVisible(true);
        dialog.setCaptchaButtonText("Refresh code");
        auto* password = dialog.findChild<QLineEdit*>("LoginDialogPassword");
        auto* submit = dialog.findChild<QPushButton*>("LoginDialogSubmit");
        auto* change = dialog.findChild<QPushButton*>("LoginDialogChangePassword");
        auto* close = dialog.findChild<QToolButton*>("LoginDialogCloseButton");
        auto* refresh = dialog.findChild<QPushButton*>("LoginDialogCaptchaImage");
        QVERIFY(password && submit && change && close && refresh);
        password->setText("test");
        dialog.setBusy(true);
        dialog.show();
        QSignalSpy requests(&dialog, &LoginDialog::loginRequested);
        EnglishTranslator translator;
        QVERIFY(qApp->installTranslator(&translator));
        QTRY_COMPARE(submit->accessibleName(), QString("Signing in to your workspace…"));
        QCOMPARE(dialog.windowTitle(), QString("Sign in"));
        QCOMPARE(dialog.loginTitle(), QString("Welcome back"));
        QCOMPARE(account->placeholderText(), QString("Enter account"));
        QCOMPARE(dialog.revealText(), QString("Show password"));
        QCOMPARE(close->accessibleName(), QString("Close"));
        QCOMPARE(change->text(), QString("修改密码"));
        QVERIFY(dialog.findChild<QLabel*>("LoginDialogFooter")->isHidden());
        QCOMPARE(refresh->toolTip(), QString("Refresh code"));
        QVERIFY(!change->isEnabled());
        QVERIFY(dialog.isBusy());
        QVERIFY(dialog.isRemembered());
        QVERIFY(qApp->removeTranslator(&translator));
        QTRY_COMPARE(submit->accessibleName(), QString("正在登录…"));
        QCOMPARE(dialog.account(), QString("alice"));
        QCOMPARE(password->text(), QString("test"));
        QCOMPARE(requests.count(), 0);
        dialog.setBusy(false);
        dialog.setLoginTitle(QString("WorkspaceIdentifier").repeated(4));
        auto* title = dialog.findChild<QLabel*>("LoginDialogTitle");
        QVERIFY(title);
        QTRY_VERIFY(title->height() >= title->heightForWidth(title->width()));
        QVERIFY(title->height() >= 2 * title->fontMetrics().height());
        captureWidget(dialog, "login-pixel-long-title");
    }
    void loginFontAndLongText()
    {
        LoginDialog dialog;
        auto* account=dialog.findChild<QLineEdit*>("LoginDialogAccount"); QVERIFY(account);
        const int original=QFontMetrics(account->font()).height();
        dialog.setFont(largerFont(dialog.font()));
        QVERIFY2(QFontMetrics(account->font()).height()>original,"Login inputs must follow changes to the dialog font");
        dialog.setLoginTitle("Welcome back / 欢迎登录您的工作区");
        dialog.setRememberText("Remember this workstation / 记住账号");
        dialog.setRevealText("Show password / 显示密码");
        dialog.setSubmitText("Sign in to the workspace / 登录工作区");
        dialog.setChangePasswordText("Change your password / 修改密码");
        dialog.setCaptchaVisible(true);dialog.show();QTest::qWait(30);
        QVERIFY(dialog.windowHandle()->screen()->availableGeometry().contains(dialog.frameGeometry()));
        auto* panel=dialog.findChild<QWidget*>("LoginDialogForm"); QVERIFY(panel);
        for(const char* name:{"LoginDialogRemember","LoginDialogReveal","LoginDialogSubmit","LoginDialogChangePassword"}) {
            auto* widget=dialog.findChild<QWidget*>(name); QVERIFY(widget);
            QVERIFY2(panel->rect().contains(QRect(widget->mapTo(panel,QPoint()),widget->size())),name);
            QVERIFY2(widget->width()>=widget->minimumSizeHint().width(),name);
        }
        dialog.setRememberText(QString("Remember / 记住账号 ").repeated(12));
        dialog.setRevealText(QString("Show password / 显示密码 ").repeated(12));
        QTest::qWait(10);
        QVERIFY(dialog.windowHandle()->screen()->availableGeometry().contains(dialog.frameGeometry()));
        auto* submit=dialog.findChild<QPushButton*>("LoginDialogSubmit");
        dialog.activateWindow();
        submit->setFocus(); QTest::qWait(10);
        auto* scroll=dialog.findChild<QScrollArea*>(); QVERIFY(scroll);
        QVERIFY(scroll->viewport()->rect().contains(QRect(submit->mapTo(scroll->viewport(),QPoint()),submit->size())));
        captureWidget(dialog,"login-large-mixed");
    }
    void paginationFontAndLargeCounts()
    {
        Pagination pagination; pagination.setPageCount(12345678); pagination.setCurrentPage(12345676);
        pagination.setPageSizeOptions({20,1000000}); pagination.setPageSize(1000000);
        pagination.setFont(largerFont(pagination.font())); pagination.resize(1100,160); pagination.show(); QTest::qWait(30);
        auto* jump=pagination.findChild<QSpinBox*>("PageJump"); QVERIFY(jump);
        QVERIFY2(jump->width()>=jump->sizeHint().width(),"Large page number must fit the jump editor");
        auto* combo=pagination.findChild<QComboBox*>("PaginationPageSize"); QVERIFY(combo);
        QStyleOptionComboBox option; option.initFrom(combo); option.rect=combo->rect();
        const QRect field=combo->style()->subControlRect(QStyle::CC_ComboBox,&option,QStyle::SC_ComboBoxEditField,combo);
        QVERIFY(field.width()>=QFontMetrics(combo->font()).horizontalAdvance(combo->currentText()));
        for(auto* button:pagination.findChildren<PushButton*>())if(button->isVisible()&&button->property("pageNumber").toInt()>0)
            QVERIFY2(button->width()>=QFontMetrics(button->font()).horizontalAdvance(button->text())+14,"Page digits must fit the button");
        captureWidget(pagination,"pagination-large");
    }
    void paginationTranslatedPlainSummary()
    {
        Pagination pagination;
        const int limit=std::numeric_limits<int>::max();
        pagination.setPageCount(limit);
        pagination.setCurrentPage(limit-2);
        pagination.setPageSize(limit);
        const QString summary=QStringLiteral("<b>结果</b> / ")+QString(96,'W');
        pagination.setSummaryText(summary);
        pagination.setFont(largerFont(pagination.font()));
        pagination.resize(1440,180);
        pagination.show();
        auto* label=pagination.findChild<QLabel*>("PaginationSummary"); QVERIFY(label);
        auto* combo=pagination.findChild<QComboBox*>("PaginationPageSize"); QVERIFY(combo);
        auto* jump=pagination.findChild<QSpinBox*>("PageJump"); QVERIFY(jump);
        auto* first=pagination.findChild<QPushButton*>("FirstPageBtn"); QVERIFY(first);
        EnglishTranslator translator;
        QVERIFY(qApp->installTranslator(&translator));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::LanguageChange);
        QTest::qWait(10);
        QVERIFY(jump->width()>=jump->sizeHint().width());
        QStyleOptionComboBox option; option.initFrom(combo);
        const QRect field=combo->style()->subControlRect(QStyle::CC_ComboBox,&option,QStyle::SC_ComboBoxEditField,combo);
        QVERIFY(field.width()>=combo->fontMetrics().horizontalAdvance(combo->currentText()));
        for (auto* dots:pagination.findChildren<QLabel*>("PaginationEllipsis"))
            if (dots->isVisible()) QVERIFY(dots->width()>=dots->fontMetrics().horizontalAdvance(dots->text()));
        captureWidget(pagination,"pagination-large-english");
        QVERIFY(first->isVisible());
        QCOMPARE(first->accessibleName(),QString("First page"));
        QCOMPARE(label->textFormat(),Qt::PlainText);
        QCOMPARE(label->text(),summary);
        QVERIFY(!label->wordWrap());
        QCOMPARE(label->accessibleName(),summary);
        QVERIFY(label->toolTip().contains(summary.toHtmlEscaped()));
        pagination.setSummaryToolTip("Caller tooltip");
        QVERIFY(qApp->removeTranslator(&translator));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::LanguageChange);
        QTest::qWait(10);
        QCOMPARE(first->accessibleName(),QStringLiteral("首页"));
        QCOMPARE(label->text(),summary);
        QCOMPARE(label->toolTip(),QString("Caller tooltip"));
        pagination.setSummaryToolTip(QString());
        QVERIFY(label->toolTip().contains(summary.toHtmlEscaped()));
        QCOMPARE(pagination.summaryText(),summary);
        QCOMPARE(pagination.currentPage(),limit-2);
        QCOMPARE(pagination.pageSize(),limit);
    }
    void paginationPreservesUncommittedJump()
    {
        Pagination pagination;
        pagination.setPageCount(5000);
        pagination.resize(1280,160);
        pagination.show();
        pagination.activateWindow();
        auto* jump=pagination.findChild<QSpinBox*>("PageJump"); QVERIFY(jump);
        jump->setFocus();
        QTRY_VERIFY(jump->hasFocus());
        QSignalSpy pages(&pagination,&Pagination::currentPageChanged);
        jump->selectAll();
        QTest::keyClicks(jump,"1234");
        pagination.setFont(largerFont(pagination.font()));
        pagination.setSummaryText("Caller summary / 调用方摘要");
        EnglishTranslator translator;
        QVERIFY(qApp->installTranslator(&translator));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::LanguageChange);
        QCOMPARE(jump->text(),QString("1234"));
        QVERIFY(jump->hasFocus());
        QCOMPARE(pages.count(),0);
        QTest::keyClick(jump,Qt::Key_Return);
        QCOMPARE(pagination.currentPage(),1233);
        QCOMPARE(pages.count(),1);
        qApp->removeTranslator(&translator);
    }
    void paginationDestructionWithPendingJump()
    {
        QScopedPointer<Pagination> pagination(new Pagination);
        pagination->setPageCount(100);
        pagination->resize(1280,120);
        pagination->show();
        pagination->activateWindow();
        auto* jump=pagination->findChild<QSpinBox*>("PageJump"); QVERIFY(jump);
        jump->setFocus();
        QTRY_VERIFY(jump->hasFocus());
        QSignalSpy pages(pagination.data(),&Pagination::currentPageChanged);
        jump->selectAll();
        QTest::keyClicks(jump,"32");
        QCOMPARE(jump->text(),QString("32"));
        pagination.reset();
        QCOMPARE(pages.count(),0);
    }
    void runtimeTranslationPreservesState()
    {
        Pagination pagination; pagination.setPageCount(100);pagination.setCurrentPage(7);pagination.setSummaryText("Caller summary / 调用方摘要");
        NotificationPanel panel; panel.setTitle("Caller inbox / 调用方消息");
        EnglishTranslator translator; QVERIFY(qApp->installTranslator(&translator));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::LanguageChange);
        QCOMPARE(pagination.findChild<QLabel*>("PaginationPageSizeLabel")->text(),QString("Items per page"));
        QCOMPARE(pagination.findChild<QLabel*>("PaginationJumpLabel")->text(),QString("Go to page"));
        QCOMPARE(panel.findChild<QPushButton*>("NotificationMarkAll")->text(),QString("Mark all as read"));
        QCOMPARE(pagination.currentPage(),7);QCOMPARE(pagination.summaryText(),QString("Caller summary / 调用方摘要"));
        qApp->removeTranslator(&translator);
    }
};
int runTypographyTests() { TypographyTests tests; char name[]="basewidgets.Typography";char* args[]={name,nullptr};return QTest::qExec(&tests,1,args); }
#include "TestTypography.moc"

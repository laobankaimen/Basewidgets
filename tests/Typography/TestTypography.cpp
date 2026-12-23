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

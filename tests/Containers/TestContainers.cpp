#include <basewidgets/Inputs/DashboardNavButton.h>
#include <basewidgets/Core/DashboardTitleBar.h>
#include <basewidgets/Containers/DashboardUsage.h>
#include <basewidgets/Containers/ValidationSummary.h>
#include <basewidgets/Containers/Frame.h>
#include <basewidgets/Containers/DashboardStatusBar.h>
#include <basewidgets/Containers/ScrollArea.h>
#include <basewidgets/Core/UiScaleManager.h>
#include "../support/LayoutChecks.h"
#include <basewidgets/Inputs/TextActionButton.h>
#include <basewidgets/Containers/ResultState.h>
#include <QStackedWidget>
#include "../support/TestSupport.h"

class ContainersTests : public QObject {
    Q_OBJECT
    QTemporaryDir output;
private slots:
    void standaloneDashboardControls()
    {
        DashboardTitleBar bar;
        QVERIFY(bar.prominentTitle());
        QCOMPARE(bar.titleAlignment(),CustomTitleBar::TitleAlignment::Center);
        QCOMPARE(bar.decoration(),CustomTitleBar::Decoration::Technical);
        bar.setTitle("Test");
        DashboardTitleBar::applyTo(bar);
        QCOMPARE(bar.title(),QString("Test"));
        DashboardNavButton button;
        button.click();
        QVERIFY(button.isChecked());
        button.setKind(DashboardNavButton::Kind::Group);
        QSignalSpy expanded(&button,&DashboardNavButton::expandedChanged);
        button.click();
        QVERIFY(button.isExpanded());
        QVERIFY(button.isChecked());
        button.setExpanded(true);
        QCOMPARE(expanded.count(),1);
        QTest::keyClick(&button,Qt::Key_Space);
        QVERIFY(!button.isExpanded());
        DashboardSidebarHandle handle;
        handle.click();
        QVERIFY(handle.isChecked());
        DashboardUsage usage;
        QVERIFY(usage.setUsage("CPU",30));
        QVERIFY(!usage.setUsage("CPU",101));
        QCOMPARE(usage.findChild<QProgressBar*>()->value(),30);
    }

    void dashboardLayoutAndStatus()
    {
        QWidget host;
        auto* grid=new ResponsiveGridLayout(&host,100,2);
        grid->setContentsMargins(0,0,0,0);
        grid->setSpacing(0);
        auto* a=new QWidget;
        auto* b=new QWidget;
        grid->addWidget(a);
        grid->addWidget(b);
        QVERIFY(grid->setColumnWeights({56,44}));
        QVERIFY(!grid->setColumnWeights({50,-1}));
        grid->setGeometry(QRect(0,0,1000,100));
        QCOMPARE(a->width(),560);
        QCOMPARE(b->width(),440);
        grid->setGeometry(QRect(0,0,200,100));
        QCOMPARE(a->width(),100);
        DashboardStatusBar bar;
        bar.setUtilization("Memory",50);
        auto* progress=bar.findChild<QProgressBar*>();
        QVERIFY(progress);
        QCOMPARE(progress->value(),50);
        bar.setUtilization("Memory",101);
        QCOMPARE(progress->value(),50);
        bar.setUtilization("Memory",-1);
        QVERIFY(progress->parentWidget()->isHidden());
    }

    void hiddenDocumentTabsReserveOnlyThePage()
    {
        TabWidget tabs;
        tabs.setDocumentMode(true);
        auto* page=new QWidget;
        page->setMinimumSize(320,180);
        tabs.addTab(page,"示例");
        tabs.show();
        const auto visible=tabs.minimumSizeHint();
        tabs.tabBar()->hide();
        QCOMPARE(tabs.minimumSizeHint(),page->minimumSize());
        QVERIFY(visible.height()>tabs.minimumSizeHint().height());
        tabs.tabBar()->show();
        QCOMPARE(tabs.minimumSizeHint(),visible);
    }
    void designGridReflowsWithoutForcingSingleColumnWidth()
    {
        auto* scale = UiScaleManager::instance();
        struct Reset { ~Reset() { UiScaleManager::instance()->resetScale(); } } reset;
        QVERIFY(scale->setScaleFactor(1.));
        ScrollArea scroll;
        auto* content = new Frame;
        auto* grid = new ResponsiveGridLayout(content, {200, 8}, 2);
        grid->setContentsMargins(0,0,0,0);
        for (int i = 0; i < 2; ++i) {
            auto* item = new Frame(content);
            item->setMinimumSize(80, 60);
            grid->addWidget(item);
        }
        QCOMPARE(grid->sizeHint().width(), 408);
        QCOMPARE(grid->heightForWidth(408), 60);
        QVERIFY(scale->setScaleFactor(1.5));
        QCOMPARE(grid->spacing(), 12);
        QCOMPARE(grid->sizeHint().width(), 612);
        QCOMPARE(grid->heightForWidth(611), 132);
        QCOMPARE(grid->heightForWidth(612), 60);
        QCOMPARE(grid->minimumSize().width(), 80);
        scroll.setWidget(content);
        scroll.resize(190, 210);
        scroll.show();
        QTest::qWait(20);
        bwtests::checkReflow(&scroll);
        bwtests::checkMinimumSize(grid->itemAt(0)->widget());
        grid->setDesignMetrics(140, 10);
        QCOMPARE(grid->sizeHint().width(), 435);
        grid->setMinimumColumnWidth(140);
        QCOMPARE(grid->sizeHint().width(), 295);
        QCOMPARE(grid->minimumSize().width(), 140);
        QVERIFY(scale->setScaleFactor(1.));
        QCOMPARE(grid->sizeHint().width(), 290);
    }

    void stretchRowsPreservesNaturalHeight()
    {
        QWidget host;
        auto* grid=new ResponsiveGridLayout(&host,100,2);
        grid->setContentsMargins(0,0,0,0);
        grid->setSpacing(10);
        for (int i=0;i<3;++i) {
            auto* item=new QWidget(&host);
            item->setMinimumSize(100,50);
            grid->addWidget(item);
        }
        grid->setGeometry(QRect(0,0,240,201));
        QCOMPARE(grid->itemAt(2)->geometry().bottom(),109);
        grid->setStretchRows(true);
        grid->setGeometry(QRect(0,0,240,201));
        QCOMPARE(grid->heightForWidth(240),110);
        QCOMPARE(grid->itemAt(2)->geometry().bottom(),200);
        QCOMPARE(grid->heightForWidth(110),170);
        grid->setGeometry(QRect(0,0,110,100));
        QCOMPARE(grid->itemAt(2)->geometry().bottom(),169);
    }
    void wideGridDoesNotKeepSingleColumnScrollHeight()
    {
        QScrollArea scroll; scroll.setWidgetResizable(true);
        auto* content=new QWidget; auto* grid=new ResponsiveGridLayout(content,200,2);
        for(int i=0;i<2;++i) {auto* item=new QWidget(content);item->setMinimumSize(200,80);grid->addWidget(item);}
        scroll.setWidget(content);scroll.resize(500,140);scroll.show();QTest::qWait(20);
        QCOMPARE(grid->heightForWidth(scroll.viewport()->width()),104);
        QCOMPARE(scroll.verticalScrollBar()->maximum(),0);
        scroll.resize(240,140);QTest::qWait(20);
        QVERIFY(scroll.verticalScrollBar()->maximum()>0);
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
    void validationSummaryFollowsLiveFields()
    {
        QWidget host; QVBoxLayout layout(&host);
        ValidationSummary summary(&host); QStackedWidget pages(&host);
        layout.addWidget(&summary); layout.addWidget(&pages);
        auto* first=new FormField("&Name",new QLineEdit("draft"));
        auto* second=new FormField("Code",new QLineEdit);
        pages.addWidget(first); pages.addWidget(second);
        summary.setFields({first,nullptr,first,second}); QVERIFY(summary.isHidden());
        host.resize(460,280); host.show(); host.activateWindow(); QTRY_VERIFY(host.isActiveWindow());
        int activations=0;
        connect(&summary,&ValidationSummary::fieldActivated,&pages,[&](FormField* field) {
            ++activations; pages.setCurrentWidget(field);
        });
        first->setError("必填"); second->setError("<invalid> & retry"); second->setLabel("R&&D");
        summary.setFields({first,second,second}); QCOMPARE(summary.errorCount(),2);
        QVERIFY(summary.isVisible()); QCOMPARE(activations,0); QCOMPARE(pages.currentIndex(),0);
        auto actions=summary.findChildren<TextActionButton*>(); QCOMPARE(actions.size(),2);
        QCOMPARE(actions[1]->accessibleName(),QString("R&D · <invalid> & retry"));
        QVERIFY(actions[1]->toolTip().contains("&lt;invalid&gt;"));
        second->setEnabled(false); QVERIFY(!actions[1]->isEnabled()); actions[1]->click(); QCOMPARE(activations,0);
        second->setEnabled(true); auto* replacement=new QLineEdit("new"); second->setField(replacement);
        QTest::keyClick(actions[1],Qt::Key_Return); QCOMPARE(activations,1);
        QTRY_VERIFY(replacement->hasFocus()); QCOMPARE(replacement->text(),QString("new"));
        delete second; QCOMPARE(summary.errorCount(),1); QVERIFY(actions[1]->isHidden());
        first->clearError(); QCOMPARE(summary.errorCount(),0); QVERIFY(summary.isHidden());
        summary.setFields({}); first->setError("Again"); QCOMPARE(summary.errorCount(),0);
    }
    void resultStateSignalsAndAnimation()
    {
        using State=ResultState::State;
        ResultState result; result.resize(440,320); result.show();
        auto* action=result.findChild<QPushButton*>("EmptyStateAction"); QVERIFY(action);
        auto* busy=result.findChild<BusyIndicator*>(); QVERIFY(busy);
        auto* timer=busy->findChild<QTimer*>(); QVERIFY(timer);
        QSignalSpy retry(&result,&ResultState::retryRequested),clear(&result,&ResultState::clearFilterRequested);
        QCOMPARE(result.state(),State::Empty); QVERIFY(!timer->isActive()); QVERIFY(!action->isVisible());
        result.setState(State::Loading); QTRY_VERIFY(timer->isActive());
        result.hide(); QVERIFY(!timer->isActive()); result.show(); QVERIFY(timer->isActive());
        result.setState(State::Failed); result.setDescription("Network / 请检查连接");
        result.setState(State::Failed); result.setState(static_cast<State>(99));
        QCOMPARE(result.description(),QString("Network / 请检查连接")); QVERIFY(!timer->isActive());
        QVERIFY(action->isVisible()); QCOMPARE(retry.count(),0); QCOMPARE(clear.count(),0);
        action->click(); QCOMPARE(retry.count(),1);
        result.setState(State::NoMatch); QVERIFY(result.description().isEmpty());
        action->click(); QCOMPARE(clear.count(),1); QCOMPARE(retry.count(),1);
        result.setState(State::Empty); QVERIFY(!action->isVisible());
    }
    void gridMeasuresOnlyVisibleItems()
    {
        QWidget host;
        auto* grid = new ResponsiveGridLayout(&host, 200, 2);
        QWidget first, second;
        first.setMinimumSize(200, 40);
        second.setMinimumSize(200, 40);
        grid->addWidget(&first);
        grid->addWidget(&second);
        QCOMPARE(grid->sizeHint(), QSize(436, 64));
        QCOMPARE(grid->minimumSize(), QSize(224, 64));
        QCOMPARE(grid->heightForWidth(224), 116);
        second.hide();
        QCOMPARE(grid->sizeHint(), QSize(224, 64));
        first.hide();
        QCOMPARE(grid->sizeHint(), QSize(24, 24));
    }

    void feedbackActionsLeaveHostDefaultAlone()
    {
        QDialog host;
        QVBoxLayout layout(&host);
        MessageBanner banner(&host); banner.setActionText("Details");
        EmptyState empty(&host); empty.setSecondaryActionText("Reset");
        QPushButton submit("Submit", &host); submit.setDefault(true);
        layout.addWidget(&banner); layout.addWidget(&empty); layout.addWidget(&submit);
        host.resize(640,480); host.show(); host.activateWindow();
        QSignalSpy submitted(&submit,&QPushButton::clicked);
        for (const auto name : {"MessageBannerAction", "EmptyStateSecondaryAction"}) {
            auto* action=host.findChild<QPushButton*>(name); QVERIFY(action);
            action->setFocus(Qt::TabFocusReason);
            QTRY_VERIFY(action->hasFocus());
            QVERIFY(!action->isDefault()); QVERIFY(submit.isDefault());
            QSignalSpy activated(action,&QPushButton::clicked);
            QTest::keyClick(action,Qt::Key_Return); QCOMPARE(activated.count(),1);
            QTest::keyClick(action,Qt::Key_Space); QCOMPARE(activated.count(),2);
            QCOMPARE(submitted.count(),0);
        }
    }
    void toastActionPreservesReplacement()
    {
        QWidget host; host.resize(640,400); host.show();
        Toast toast(&host); toast.setActionText("Retry");
        toast.showMessage("Before",FeedbackTone::Warning,0);
        auto* button=toast.findChild<QPushButton*>("ToastAction"); QVERIFY(button);
        QSignalSpy dismissed(&toast,&Toast::dismissed);
        auto retry=connect(&toast,&Toast::actionTriggered,&toast,[&toast] {
            toast.showMessage("After",FeedbackTone::Success,0);
        });
        QTest::keyClick(button,Qt::Key_Enter);
        QCOMPARE(toast.message(),QString("After")); QVERIFY(toast.isVisible());
        QCOMPARE(dismissed.count(),0);
        disconnect(retry);
        button->click(); QCOMPARE(dismissed.count(),1); QVERIFY(toast.isHidden());
    }
    void latestToastOrderFollowsShowMessage()
    {
        QWidget host; host.resize(330,120); host.show();
        Toast a(&host),b(&host);
        QSignalSpy dismissedA(&a,&Toast::dismissed),dismissedB(&b,&Toast::dismissed);
        b.showMessage("B",FeedbackTone::Info,0);
        a.showMessage("A",FeedbackTone::Info,0);
        QVERIFY(a.isVisible()); QVERIFY(b.isHidden()); QCOMPARE(dismissedA.count(),0); QCOMPARE(dismissedB.count(),1);
        b.showMessage("B again",FeedbackTone::Info,0);
        QVERIFY(b.isVisible()); QVERIFY(a.isHidden()); QCOMPARE(dismissedA.count(),1);
        b.showMessage("B updated",FeedbackTone::Info,0);
        QCOMPARE(dismissedB.count(),1); QVERIFY(b.isVisible());
    }
    void narrowFeedbackActionsDoNotExpandHost()
    {
        const QString longAction=QStringLiteral("Action with long descriptive prefix and distinctive suffix ").repeated(3);
        QWidget host; QVBoxLayout layout(&host);
        auto* banner=new MessageBanner(&host); banner->setMessage(QStringLiteral("LongEnglishWordWithoutSpace").repeated(12)); banner->setActionText(longAction);
        auto* empty=new EmptyState(&host); empty->setActionText(longAction);
        layout.addWidget(banner); layout.addWidget(empty);
        host.resize(330,800); host.show(); QTest::qWait(20);
        QCOMPARE(host.width(),330);
        auto* action=banner->findChild<QPushButton*>("MessageBannerAction");
        auto* close=banner->findChild<QAbstractButton*>("MessageBannerClose");
        QVERIFY(banner->rect().contains(action->geometry())); QVERIFY(!action->geometry().intersects(close->geometry()));
        QCOMPARE(action->toolTip(),longAction);
        auto* emptyAction=empty->findChild<QPushButton*>("EmptyStateAction");
        QVERIFY(empty->rect().contains(emptyAction->geometry())); QCOMPARE(emptyAction->accessibleName(),longAction);
        Toast toast(&host); toast.setActionText(longAction); toast.showMessage("Message",FeedbackTone::Info,0);
        auto* toastAction=toast.findChild<QPushButton*>("ToastAction");
        QVERIFY(toast.isVisible()); QVERIFY(toast.rect().contains(toastAction->geometry()));
        QCOMPARE(toastAction->toolTip(),longAction);
    }
    void aboutExpansionNeverPaintsCompressedRows()
    {
        AboutDialog dialog;
        AboutInfo info; info.productName="Workspace"; info.version="1.0"; info.build="Qt Widgets";
        info.organization="Sample"; info.details={{"Mode","Analysis"},{"Data","Demo"}};
        info.description=QStringLiteral("工作区介绍 Description ").repeated(5);
        info.license=QStringLiteral("许可声明 / License terms\n").repeated(14);
        QVERIFY(dialog.setInfo(info)); dialog.resize(540,580); dialog.show(); QTest::qWait(30);
        auto* section=dialog.findChild<CollapsibleSection*>("AboutLicense"); QVERIFY(section);
        auto* header=section->findChild<QToolButton*>("CollapsibleSectionHeader"); QVERIFY(header);
        auto* scroll=dialog.findChild<QScrollArea*>("AboutScroll"); QVERIFY(scroll);
        const auto initial=header->mapTo(scroll->viewport(),{});
        struct Observer : QObject {
            QList<QPoint> paints;
            QWidget* viewport=nullptr;
            bool eventFilter(QObject* object,QEvent* event) override {
                if (event->type()==QEvent::Paint) paints.append(static_cast<QWidget*>(object)->mapTo(viewport,{}));
                return false;
            }
        } observer;
        observer.viewport=scroll->viewport(); header->installEventFilter(&observer);
        for (int n=0;n<12;++n) {
            QTest::mouseClick(header,Qt::LeftButton);
            // A window-system paint may arrive before the next queued scroll-area layout.
            QCoreApplication::sendPostedEvents(nullptr,QEvent::LayoutRequest);
            header->repaint(); QApplication::processEvents();
            QCOMPARE(header->mapTo(scroll->viewport(),{}),initial);
            QCOMPARE(section->isExpanded(),n%2==0);
        }
        QVERIFY(!observer.paints.isEmpty());
        for (const auto& pos:observer.paints) QCOMPARE(pos,initial);
    }
    void aboutLicenseExpansionKeepsViewportWidth()
    {
        AboutDialog dialog;
        AboutInfo info;
        info.productName=QStringLiteral("水声数据管理中心");
        info.description=QStringLiteral("Mixed Chinese and English description / 关于页面内容换行测试。 ").repeated(4);
        info.license=QStringLiteral("License terms / 第三方许可声明。\n").repeated(25);
        QVERIFY(dialog.setInfo(info));
        dialog.resize(540,580);
        dialog.show(); QTest::qWait(20);
        auto* scroll=dialog.findChild<QScrollArea*>("AboutScroll"); QVERIFY(scroll);
        auto* section=dialog.findChild<CollapsibleSection*>("AboutLicense"); QVERIFY(section);
        auto* header=section->findChild<QToolButton*>("CollapsibleSectionHeader"); QVERIFY(header);
        const auto title=dialog.findChild<QLabel*>("AboutProductName"); QVERIFY(title);
        const int initialScrollMaximum=scroll->verticalScrollBar()->maximum();
        const int viewportWidth=scroll->viewport()->width();
        const QSize dialogSize=dialog.size();
        const QRect titleGeometry(title->mapTo(scroll->viewport(),QPoint()),title->size());
        const QPoint headerPosition=header->mapTo(scroll->viewport(),QPoint());
        struct WidthObserver : QObject {
            QList<int> widths;
            bool eventFilter(QObject* watched,QEvent* event) override {
                if (event->type()==QEvent::Resize) widths.append(static_cast<QResizeEvent*>(event)->size().width());
                return QObject::eventFilter(watched,event);
            }
        } observer;
        scroll->viewport()->installEventFilter(&observer);
        for (int n=0;n<3;++n) {
            QTest::mouseClick(header,Qt::LeftButton);
            QTRY_VERIFY(section->isExpanded());
            QTRY_VERIFY(scroll->verticalScrollBar()->maximum()>initialScrollMaximum);
            QCOMPARE(scroll->viewport()->width(),viewportWidth);
            QCOMPARE(dialog.size(),dialogSize);
            QCOMPARE(QRect(title->mapTo(scroll->viewport(),QPoint()),title->size()),titleGeometry);
            QCOMPARE(header->mapTo(scroll->viewport(),QPoint()),headerPosition);
            scroll->verticalScrollBar()->setValue(0);
            QTest::mouseClick(header,Qt::LeftButton);
            QTRY_VERIFY(!section->isExpanded());
            QTRY_COMPARE(scroll->verticalScrollBar()->maximum(),initialScrollMaximum);
            QCOMPARE(scroll->viewport()->width(),viewportWidth);
            QCOMPARE(header->mapTo(scroll->viewport(),QPoint()),headerPosition);
        }
        for (int width:observer.widths) QCOMPARE(width,viewportWidth);
    }
    void aboutLongLicenseAndCopyVisibility()
    {
        AboutWidget about; AboutInfo info;
        info.productName="Test"; info.license=QStringLiteral("Long wording of the license agreement 混合文字\n").repeated(90)+"END-OF-LICENSE";
        QVERIFY(about.setInfo(info)); about.resize(350,440); about.show(); QTest::qWait(20);
        auto* section=about.findChild<CollapsibleSection*>("AboutLicense"); QVERIFY(section);
        auto* scroll=about.findChild<QScrollArea*>("AboutScroll"); QVERIFY(scroll);
        section->setExpanded(true); QTest::qWait(40);
        auto* license=section->contentWidget()->findChild<QLabel*>(); QVERIFY(license);
        QVERIFY(license->height()>=license->heightForWidth(license->width()));
        scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
        QVERIFY(scroll->viewport()->rect().contains(license->mapTo(scroll->viewport(),QPoint(0,license->height()-1))));
        const int offset=scroll->verticalScrollBar()->value();
        about.setCopyButtonVisible(false); QTest::qWait(20);
        QVERIFY(section->isExpanded()); QVERIFY(scroll->verticalScrollBar()->value()>0);
        QVERIFY(qAbs(scroll->verticalScrollBar()->value()-offset)<100);
        QCOMPARE(license->text(),info.license);
    }
    void toastStacksAndDismisses()
    {
        QWidget host; host.resize(800,600); host.show(); QApplication::processEvents();
        QPointer<Toast> first=Toast::show(&host,"保存成功。",FeedbackTone::Success,100000);
        QVERIFY(first); QVERIFY(first->isVisible());
        QCOMPARE(first->message(),QString("保存成功。"));
        QVERIFY(first->findChild<QWidget*>("ToastClose"));
        QVERIFY(!first->findChild<QGraphicsOpacityEffect*>()); // 自绘页面上不做透明度动画。
        QVERIFY(first->geometry().bottom()<=host.height());
        QPointer<Toast> second=Toast::show(&host,"第二条提示。",FeedbackTone::Warning,100000);
        QVERIFY(second->isVisible());
        QVERIFY(first->y()<second->y()); // 新提示在底部，旧提示向上堆叠。
        const QString capture=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        if(!capture.isEmpty())host.grab().save(capture+"/toast-stack.png");
        QCOMPARE(second->findChild<QWidget*>("ToastClose")->isVisible(),true);
        second->setDismissible(false);
        QVERIFY(!second->findChild<QWidget*>("ToastClose")->isVisible());
        second->setDismissible(true);
        QSignalSpy dismissed(second,&Toast::dismissed);
        second->dismiss(); QCOMPARE(dismissed.count(),1);
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
        QVERIFY(second.isNull());
        QVERIFY(first->isVisible());
        first->setMessage("<b>Literal</b>"); QCOMPARE(first->message(),QString("<b>Literal</b>"));
        QPointer<Toast> quick=Toast::show(&host,"短提示。",FeedbackTone::Info,1);
        QTRY_VERIFY(!quick || !quick->isVisible());
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
        QTRY_VERIFY(quick.isNull());
        Toast* permanent=Toast::show(&host,"不自动关闭。",FeedbackTone::Danger,0);
        QTest::qWait(20); QVERIFY(permanent->isVisible());
        permanent->dismiss();
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
        host.hide();
    }
    void toastFitsSmallHostsAndSupportsKeyboardActions()
    {
        QWidget host; host.resize(400, 240);
        auto* entry = new QLineEdit(&host); entry->setGeometry(20, 0, 150, 30);
        host.show(); host.activateWindow(); entry->setFocus(); QApplication::processEvents();
        QList<QPointer<Toast>> notices;
        int dismissed = 0;
        for (int i = 0; i < 6; ++i) {
            auto* toast = Toast::show(&host, QString("通知 %1").arg(i), FeedbackTone::Info, 0);
            QVERIFY(toast);
            // 根据当前字体的实际行高，给三条提示和它们之间的空隙留出空间。
            if (i==0) host.resize(400,3*toast->height()+60);
            connect(toast, &Toast::dismissed, &host, [&dismissed] { ++dismissed; });
            notices.append(toast);
        }
        QVERIFY(entry->hasFocus());
        QCOMPARE(dismissed, 3);
        QList<Toast*> visible;
        for (const auto& toast : notices) if (toast && toast->isVisible()) visible.append(toast);
        QCOMPARE(visible.size(), 3);
        QCOMPARE(visible.last(), notices.last().data());
        for (int i = 0; i < visible.size(); ++i) {
            QVERIFY(host.rect().contains(visible[i]->geometry()));
            for (int j = i + 1; j < visible.size(); ++j)
                QVERIFY(!visible[i]->geometry().intersects(visible[j]->geometry()));
        }
        host.resize(280, 2*visible.last()->height()+50); QApplication::processEvents();
        int remaining = 0;
        for (const auto& toast : notices) if (toast && toast->isVisible()) {
            ++remaining; QVERIFY(host.rect().contains(toast->geometry()));
        }
        QCOMPARE(remaining, 2);
        auto* last = notices.last().data(); QVERIFY(last);
        last->setActionText("撤销 Undo"); last->setDismissOnAction(false);
        auto* action = last->findChild<QPushButton*>("ToastAction");
        auto* close = last->findChild<QAbstractButton*>("ToastClose");
        QVERIFY(action && close);
        auto* message = last->findChild<QLabel*>("ToastMessage"); QVERIFY(message);
        QVERIFY(message->geometry().bottom() < action->geometry().top());
        QVERIFY(last->rect().contains(action->geometry()));
        QVERIFY(last->rect().contains(close->geometry()));
        QSignalSpy actions(last, &Toast::actionTriggered);
        for (int step = 0; step < 4 && !action->hasFocus(); ++step)
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
        QVERIFY(action->hasFocus());
        QCursor::setPos(host.mapToGlobal(QPoint(0, 0)));
        last->setDuration(1);
        QTest::qWait(180); QVERIFY(last->isVisible()); // 焦点停留时倒计时暂停。
        QTest::keyClick(action, Qt::Key_Space); QCOMPARE(actions.count(), 1);
        QVERIFY(last->isVisible());
        QTest::keyClick(action, Qt::Key_Tab); QVERIFY(close->hasFocus());
        QTest::keyClick(close, Qt::Key_Space); QVERIFY(last->isHidden());
    }
    void toastLongMessagesNestedHostsAndCallbackTeardown()
    {
        QWidget host; host.resize(400, 240); host.show();
        QWidget nested(&host); nested.setGeometry(0, 0, 200, 160); nested.show();
        Toast* inner = Toast::show(&nested, "嵌套宿主", FeedbackTone::Info, 0);
        const QRect innerRect = inner->geometry();
        QPointer<Toast> outer = Toast::show(&host, QString("很长的通知 Long message ").repeated(50), FeedbackTone::Warning, 0);
        QVERIFY(outer && outer->isVisible());
        QVERIFY(host.rect().contains(outer->geometry()));
        QCOMPARE(inner->geometry(), innerRect);
        auto* label = outer->findChild<QLabel*>("ToastMessage"); QVERIFY(label);
        QCOMPARE(label->toolTip(), outer->message());
        outer->setMessage("短通知"); QVERIFY(label->toolTip().isEmpty());
        outer->setActionText("关闭宿主");
        auto* button = outer->findChild<QPushButton*>("ToastAction"); QVERIFY(button);
        connect(outer, &Toast::actionTriggered, outer, [outer] { delete outer.data(); });
        button->click(); QVERIFY(outer.isNull());

        QPointer<QWidget> transient = new QWidget;
        transient->resize(400, 240); transient->show();
        auto* toast = Toast::show(transient, "关闭时销毁宿主", FeedbackTone::Info, 0);
        connect(toast, &Toast::dismissed, transient, [transient] { delete transient.data(); });
        toast->dismiss(); QVERIFY(transient.isNull());
    }
    void feedbackActionsAndWrapping()
    {
        MessageBanner banner; banner.setTitle("Import result"); banner.setMessage(QString("Recorded data needs verification. ").repeated(18));
        banner.setActionText("Review"); banner.setTone(FeedbackTone::Warning); banner.resize(350,banner.heightForWidth(350)); banner.show();
        QSignalSpy action(&banner,&MessageBanner::actionRequested), dismissed(&banner,&MessageBanner::dismissed);
        auto* button=banner.findChild<PushButton*>("MessageBannerAction"); QVERIFY(button);
        button->click(); QCOMPARE(action.count(),1); QVERIFY(banner.isVisible());
        banner.setDismissible(false); banner.dismiss(); QCOMPARE(dismissed.count(),0); QVERIFY(banner.isVisible());
        banner.setDismissible(true); banner.findChild<QAbstractButton*>("MessageBannerClose")->click();
        QCOMPARE(dismissed.count(),1); QVERIFY(banner.isHidden()); banner.dismiss(); QCOMPARE(dismissed.count(),1); banner.show();
        QVERIFY(banner.heightForWidth(300)>banner.heightForWidth(600));
        banner.setActionText(""); QVERIFY(button->isHidden());
        banner.setMessage("<b>Literal text</b>"); QCOMPARE(banner.message(),QString("<b>Literal text</b>"));
        for(auto* label:banner.findChildren<QLabel*>())QCOMPARE(label->textFormat(),Qt::PlainText);
        EmptyState empty; empty.setTitle("No matching recordings"); empty.setDescription("Clear filters to see all recordings.");
        empty.setActionText("Clear filters"); empty.setSecondaryActionText("Choose folder"); empty.resize(330,300); empty.show();
        QSignalSpy primary(&empty,&EmptyState::actionRequested), secondary(&empty,&EmptyState::secondaryActionRequested);
        empty.findChild<PushButton*>("EmptyStateAction")->click(); empty.findChild<PushButton*>("EmptyStateSecondaryAction")->click();
        QCOMPARE(primary.count(),1); QCOMPARE(secondary.count(),1); QVERIFY(empty.isVisible());
        empty.setEnabled(false); empty.findChild<PushButton*>("EmptyStateAction")->click(); QCOMPARE(primary.count(),1);
        empty.setEnabled(true); QPixmap icon(40,20); icon.fill(Qt::blue); empty.setIcon(QIcon(icon)); QVERIFY(!empty.icon().isNull());
        empty.setIcon(QIcon()); QVERIFY(empty.icon().isNull()); empty.setSecondaryActionText("");
        QVERIFY(empty.findChild<PushButton*>("EmptyStateSecondaryAction")->isHidden());
    }
    void collapsibleSectionRetainsValuesAndFocus()
    {
        CollapsibleSection section("高级参数"); auto* input=new LineEdit("keep",section.contentWidget()); section.contentLayout()->addWidget(input);
        section.resize(320,150); section.show(); section.activateWindow(); input->setFocus(); QTest::qWait(20);
        auto* header=section.findChild<ToolButton*>("CollapsibleSectionHeader"); QVERIFY(header); QVERIFY(section.isExpanded());
        const int expandedHeight=section.sizeHint().height(); QSignalSpy toggles(&section,&CollapsibleSection::expandedChanged);
        section.setExpanded(false); QCOMPARE(toggles.count(),1); QVERIFY(section.contentWidget()->isHidden()); QVERIFY(header->hasFocus());
        QCOMPARE(input->text(),QString("keep")); QVERIFY(section.sizeHint().height()<expandedHeight);
        section.setExpanded(false); QCOMPARE(toggles.count(),1); QTest::keyClick(header,Qt::Key_Return);
        QVERIFY(section.isExpanded()); QVERIFY(!section.contentWidget()->isHidden()); QCOMPARE(input->text(),QString("keep"));
        QTest::keyClick(header,Qt::Key_Space); QVERIFY(!section.isExpanded());
        section.setLayoutDirection(Qt::RightToLeft); QCOMPARE(header->arrowType(),Qt::LeftArrow);
        section.setEnabled(false); QTest::keyClick(header,Qt::Key_Return); QVERIFY(!section.isExpanded());
        section.setEnabled(true); section.setExpanded(true); QCOMPARE(header->arrowType(),Qt::DownArrow);
        section.setTitle(QString("长标题与连接详情").repeated(30)); section.resize(240,180); QApplication::processEvents();
        QCOMPARE(section.width(),240); QCOMPARE(header->toolTip(),section.title()); QVERIFY(!render(section).isNull());
    }
    void responsiveCards()
    {
        QScrollArea area; area.setWidgetResizable(true);
        auto* content = new QWidget;
        auto* grid = new ResponsiveGridLayout(content,260,2);
        for (int i=0;i<4;++i) {
            auto* card = new QGroupBox(QString("Card %1").arg(i));
            auto* layout = new QVBoxLayout(card);
            auto* text = new QLabel("A wrapping paragraph demonstrates height-for-width when cards change columns.");
            text->setWordWrap(true); layout->addWidget(text);
            grid->addWidget(card);
        }
        area.setWidget(content); area.resize(900,500); area.show(); QTest::qWait(30);
        QVERIFY(grid->itemAt(0)->geometry().x() < grid->itemAt(1)->geometry().x());
        QCOMPARE(grid->itemAt(0)->geometry().y(),grid->itemAt(1)->geometry().y());
        area.resize(420,500); QTest::qWait(30);
        QVERIFY(grid->itemAt(0)->geometry().bottom() < grid->itemAt(1)->geometry().top());
        for (int i=0;i<grid->count();++i) QVERIFY(content->rect().contains(grid->itemAt(i)->geometry()));
        area.resize(900,500); content->setLayoutDirection(Qt::RightToLeft); QTest::qWait(30);
        QVERIFY(grid->itemAt(0)->geometry().x() > grid->itemAt(1)->geometry().x());
    }
    void tabHoverIsOptIn()
    {
        TabWidget tabs; tabs.addTab(new QWidget,"First"); tabs.addTab(new QWidget,"Second");
        tabs.show();
        auto* bar=tabs.findChild<QTabBar*>(); QVERIFY(bar); QVERIFY(!tabs.hoverEffectEnabled());
        QStyleOptionTab option; option.initFrom(bar); option.text="Second";
        option.rect=QRect(0,0,140,40); option.shape=QTabBar::RoundedNorth; option.state=QStyle::State_Enabled;
        auto paint=[&] {
            QImage image(140,40,QImage::Format_ARGB32_Premultiplied); image.fill(option.palette.color(QPalette::Window));
            QPainter painter(&image); bar->style()->drawControl(QStyle::CE_TabBarTab,&option,&painter,bar); return image;
        };
        const QImage idle=paint(); option.state|=QStyle::State_MouseOver;
        QCOMPARE(paint(),idle);
        tabs.setHoverEffectEnabled(true); QVERIFY(tabs.hoverEffectEnabled()); QVERIFY(paint()!=idle);
        tabs.setHoverEffectEnabled(false); option.state|=QStyle::State_Selected; QVERIFY(paint()!=idle);
    }
    void containerFramesDoNotHoverByDefault()
    {
        auto* manager=StyleManagerAdapter::instance();
        TabWidget tabs; QGroupBox group; QFrame frame; QLineEdit input;
        for(const QString theme:{QString("dark"),QString("light")}) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            for(const auto pair:{qMakePair(static_cast<QWidget*>(&tabs),QStyle::PE_FrameTabWidget),
                                 qMakePair(static_cast<QWidget*>(&group),QStyle::PE_FrameGroupBox),
                                 qMakePair(static_cast<QWidget*>(&frame),QStyle::PE_Frame)}) {
                QStyleOptionFrame option; option.initFrom(pair.first); option.rect=QRect(0,0,180,90); option.state=QStyle::State_Enabled;
                auto paint=[&] {
                    QImage image(option.rect.size(),QImage::Format_ARGB32_Premultiplied); image.fill(option.palette.window().color());
                    QPainter painter(&image); qApp->style()->drawPrimitive(pair.second,&option,&painter,pair.first); return image;
                };
                pair.first->setProperty("bwFrameHoverEnabled",false);
                const auto idle=paint(); option.state|=QStyle::State_MouseOver; QCOMPARE(paint(),idle);
                pair.first->setProperty("bwFrameHoverEnabled",true); QVERIFY(paint()!=idle);
                pair.first->setProperty("bwFrameHoverEnabled",false);
                option.state=QStyle::State_Enabled|QStyle::State_HasFocus|QStyle::State_KeyboardFocusChange; QVERIFY(paint()!=idle);
            }
            QStyleOptionFrame option; option.initFrom(&input); option.rect=QRect(0,0,180,36); option.lineWidth=1; option.state=QStyle::State_Enabled;
            auto inputPaint=[&] { QImage image(option.rect.size(),QImage::Format_ARGB32_Premultiplied); image.fill(Qt::transparent); QPainter painter(&image); qApp->style()->drawPrimitive(QStyle::PE_PanelLineEdit,&option,&painter,&input); return image; };
            const auto idle=inputPaint(); option.state|=QStyle::State_MouseOver; QVERIFY(inputPaint()!=idle);
        }
        QVERIFY(!tabs.contentHoverEffectEnabled()); tabs.setContentHoverEffectEnabled(true); QVERIFY(tabs.contentHoverEffectEnabled());
        QVERIFY(!tabs.hoverEffectEnabled()); tabs.setContentHoverEffectEnabled(false); QVERIFY(!tabs.contentHoverEffectEnabled());
    }

};
int runContainersTests() { ContainersTests checks; char name[]="basewidgets.Containers"; char* args[]={name,nullptr}; return QTest::qExec(&checks,1,args); }
#include "TestContainers.moc"

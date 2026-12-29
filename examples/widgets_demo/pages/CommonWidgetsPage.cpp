// 常用组件组合示例：通过公开信号连接业务，控件本身不执行导入/筛选/删除。
#include <basewidgets/Core/UiLayout.h>
#include "CommonWidgetsPage.h"
#include "../DemoAbout.h"
#include <basewidgets/Views/NotificationModel.h>
#include <basewidgets/Inputs/NotificationBell.h>
#include <basewidgets/Containers/NotificationPanel.h>
#include <basewidgets/Dialogs/NotificationPopup.h>
#include <basewidgets/Dialogs/AboutDialog.h>
#include <basewidgets/Dialogs/LoginDialog.h>
#include <basewidgets/Inputs/SegmentedControl.h>
#include <basewidgets/Inputs/FilterChip.h>
#include <basewidgets/Inputs/PushButton.h>
#include <basewidgets/Inputs/Label.h>
#include <basewidgets/Inputs/StatusBadge.h>
#include <basewidgets/Inputs/CopyField.h>
#include <basewidgets/Inputs/LineEdit.h>
#include <basewidgets/Inputs/CheckBox.h>
#include <basewidgets/Inputs/ComboBox.h>
#include <basewidgets/Inputs/SpinBox.h>
#include <basewidgets/Containers/CollapsibleSection.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Containers/MessageBanner.h>
#include <basewidgets/Containers/Toast.h>
#include <basewidgets/Containers/EmptyState.h>
#include <basewidgets/Containers/ResultState.h>
#include <basewidgets/Containers/GroupBox.h>
#include <basewidgets/Containers/ScrollArea.h>
#include <basewidgets/Containers/ResponsiveGridLayout.h>
#include <QFont>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QPixmap>
#include <QRandomGenerator>
#include <QSharedPointer>
#include <QTimer>
#include <QVBoxLayout>

using namespace basewidgets;
namespace {
// 小控件按实际业务接线：不访问磁盘/设备，不在输入事件里执行耗时查询。
void addUtilityExamples(ResponsiveGridLayout* cards,QWidget* content)
{
    auto card=[&](const QString& title) {
        auto* box=new GroupBox(title,content); auto* layout=new QVBoxLayout(box);
        UiLayout::bindMargins(layout, 8, 6, 8, 8); UiLayout::bindSpacing(layout, 8); cards->addWidget(box); return layout;
    };
    auto* loginLayout=card("登录弹框 · 接线示例");
    auto* loginHint=new Label("登录框以浮层复用，品牌、验证码和校验都由本地资源与本地服务提供。示例账号 admin，密码 123456。",content);
    loginHint->setWordWrap(true); loginLayout->addWidget(loginHint);
    auto* captchaToggle=new CheckBox("启用本地验证码",content); captchaToggle->setObjectName("CommonDemoLoginCaptcha"); loginLayout->addWidget(captchaToggle);
    auto* openLogin=new PushButton("打开登录弹框",content); openLogin->setObjectName("CommonDemoLoginOpen"); openLogin->setAppearance(ButtonAppearance::Primary); loginLayout->addWidget(openLogin);
    auto* loginResult=new Label("登录结果会显示在这里。",content); loginResult->setObjectName("CommonDemoLoginResult"); loginResult->setWordWrap(true); loginLayout->addWidget(loginResult); loginLayout->addStretch();
    QSharedPointer<QString> expectedCaptcha=QSharedPointer<QString>::create();
    // 离线验证码示例：字符和图片都在本进程生成，不请求任何在线校验服务。
    auto makeCaptcha=[expectedCaptcha] {
        static const QString alphabet=QStringLiteral("ABCDEFGHJKLMNPQRSTUVWXYZ23456789");
        QString code;
        for(int i=0;i<4;++i) code.append(alphabet.at(QRandomGenerator::global()->bounded(alphabet.size())));
        *expectedCaptcha=code;
        QPixmap pixmap(192,64); pixmap.setDevicePixelRatio(2.0); pixmap.fill(ThemeTokens::instance()->bg2());
        QPainter painter(&pixmap); painter.setRenderHint(QPainter::Antialiasing);
        const QList<QColor> colors{ThemeTokens::instance()->primary(),ThemeTokens::instance()->danger(),ThemeTokens::instance()->success()};
        for(int i=0;i<6;++i) {
            painter.setPen(QPen(colors.at(i%colors.size()),1.4));
            painter.drawLine(QPointF(QRandomGenerator::global()->bounded(96),QRandomGenerator::global()->bounded(32)),
                             QPointF(QRandomGenerator::global()->bounded(96),QRandomGenerator::global()->bounded(32)));
        }
        QFont font=painter.font(); font.setBold(true); font.setPointSizeF(13); painter.setFont(font);
        for(int i=0;i<code.size();++i) {
            painter.setPen(colors.at(i%colors.size()));
            painter.drawText(QRectF(8+i*20,-2+QRandomGenerator::global()->bounded(5),20,34),Qt::AlignCenter,QString(code.at(i)));
        }
        return pixmap;
    };
    QObject::connect(openLogin,&QPushButton::clicked,content,[=] {
        auto* dialog=new LoginDialog(content->window());
        dialog->setObjectName("CommonDemoLoginDialog");
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setProductName("水声数据管理中心");
        dialog->setTagline("本地认证服务 · 离线内网部署");
        dialog->setFooterText("示例不访问网络；账号 admin，密码 123456。");
        const bool useCaptcha=captchaToggle->isChecked();
        auto refresh=[dialog,makeCaptcha] { dialog->setCaptchaPixmap(makeCaptcha()); };
        QObject::connect(dialog,&LoginDialog::captchaRefreshRequested,dialog,refresh);
        QObject::connect(dialog,&LoginDialog::loginRequested,dialog,[=](const LoginDialog::Credentials& credentials) {
            // 模拟本地认证服务的异步返回；真实业务替换为应用自己的服务调用。
            QTimer::singleShot(650,dialog,[=] {
                const bool captchaOk=!useCaptcha || credentials.captcha.compare(*expectedCaptcha,Qt::CaseInsensitive)==0;
                if(credentials.account=="admin" && credentials.password=="123456" && captchaOk) {
                    loginResult->setText(QString("登录成功：%1 · 记住账号 %2").arg(credentials.account,credentials.remember?"是":"否"));
                    dialog->loginSucceeded();
                    return;
                }
                const QString reason=captchaOk?QString("账号或密码错误。"):QString("验证码不正确。");
                dialog->setError(reason,captchaOk?LoginDialog::Field::Password:LoginDialog::Field::Captcha);
                loginResult->setText("登录失败："+reason+"（示例账号 admin / 123456）");
                if(!captchaOk) dialog->refreshCaptcha();
            });
        });
        auto* changeHint = new Toast(dialog);
        changeHint->hide();
        QObject::connect(dialog,&LoginDialog::passwordChangeRequested,dialog,[=] {
            const QString message = QObject::tr("示例已收到改密请求，实际流程由应用提供。");
            loginResult->setText(message);
            changeHint->showMessage(message);
        });
        if(useCaptcha)dialog->setCaptchaVisible(true); // 连接完成后立即请求本地图片。
        dialog->open();
    });
    auto* lookup=card("复制与示例数据");
    auto* copy=new CopyField("REC-2026-1028-001",content); copy->setObjectName("CommonDemoCopy"); copy->textEdit()->setAccessibleName("示例录音编号"); lookup->addWidget(copy);
    auto* copied=new Label("录音编号可选择，也可一键复制。",content); copied->setObjectName("CommonDemoCopyResult"); copied->setWordWrap(true); lookup->addWidget(copied);
    auto* lookupHint=new Label("搜索与列表筛选已移到“数据视图”页签，两个页面各自保持单一滚动区。",content);
    lookupHint->setWordWrap(true); lookup->addWidget(lookupHint); lookup->addStretch();
    QObject::connect(copy,&CopyField::copied,copied,[copied](const QString&) { copied->setText("录音编号已复制到剪贴板。"); });

    auto* states=card("状态徽标");
    auto* host=new QWidget(content); auto* grid=new ResponsiveGridLayout(host, {110, 6}, 2); grid->setContentsMargins(0,0,0,0);
    const QStringList labels{"采集在线","已核验","等待连接","校验失败"};
    const QList<FeedbackTone> tones{FeedbackTone::Info,FeedbackTone::Success,FeedbackTone::Warning,FeedbackTone::Danger};
    for(int i=0;i<labels.size();++i) { auto* badge=new StatusBadge(labels[i],host); badge->setTone(tones[i]); grid->addWidget(badge); }
    states->addWidget(host);
    auto* connection=new StatusBadge("设备在线",content); connection->setObjectName("CommonDemoConnectionStatus"); connection->setTone(FeedbackTone::Success); states->addWidget(connection);
    auto* status=new ComboBox(content); status->setObjectName("CommonDemoConnectionChoice"); status->addItems({"设备在线","连接中","设备离线"}); status->setAccessibleName("模拟设备状态"); states->addWidget(status); states->addStretch();
    QObject::connect(status,QOverload<int>::of(&QComboBox::currentIndexChanged),connection,[connection,status](int index) {
        connection->setText(status->itemText(index)); connection->setTone(index==0?FeedbackTone::Success:index==1?FeedbackTone::Warning:FeedbackTone::Neutral);
    });

    auto* advanced=card("参数收纳");
    auto* section=new CollapsibleSection("高级采集参数",content); section->setObjectName("CommonDemoAdvancedSection");
    auto* form=new QFormLayout; form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    auto* overlap=new SpinBox(section->contentWidget()); overlap->setObjectName("CommonDemoOverlap"); overlap->setRange(0,90); overlap->setValue(50); overlap->setSuffix(" %"); overlap->setAccessibleName("帧重叠比例");
    auto* window=new ComboBox(section->contentWidget()); window->addItems({"Hann","矩形窗"}); window->setAccessibleName("分析窗函数");
    form->addRow("重叠",overlap); form->addRow("窗函数",window); section->contentLayout()->addLayout(form); advanced->addWidget(section);
    auto* details=new CollapsibleSection("连接详情",content); details->setObjectName("CommonDemoConnectionSection");
    auto* address=new CopyField("127.0.0.1:9000",details->contentWidget()); address->textEdit()->setAccessibleName("演示端点地址"); details->contentLayout()->addWidget(address); details->setExpanded(false); advanced->addWidget(details);
    auto* hint=new Label("折叠保留参数；Space / Enter 展开。",content); hint->setWordWrap(true); advanced->addWidget(hint); advanced->addStretch();

    auto* toasts=card("浮层提示");
    auto* toastSuccess=new PushButton("保存成功",content); toastSuccess->setObjectName("CommonDemoToastSuccess");
    auto* toastWarning=new PushButton("长文本提醒",content); toastWarning->setObjectName("CommonDemoToastWarning");
    auto* toastDanger=new PushButton("失败提示",content); toastDanger->setObjectName("CommonDemoToastDanger");
    auto* toastAction=new PushButton("带操作提示",content); toastAction->setObjectName("CommonDemoToastAction");
    for(auto* button:{toastSuccess,toastWarning,toastDanger,toastAction})button->setAppearance(ButtonAppearance::Subtle);
    toasts->addWidget(toastSuccess); toasts->addWidget(toastWarning); toasts->addWidget(toastDanger); toasts->addWidget(toastAction);
    auto* toastHint=new Label("提示浮在窗口底部，悬停暂停计时，可等待自动消失或点 × 关闭。",content);
    toastHint->setWordWrap(true); toasts->addWidget(toastHint); toasts->addStretch();
    // 浮层挂在宿主窗口上；业务重置状态时可直接调用 Toast::show，无需页面持有实例。
    QObject::connect(toastSuccess,&QPushButton::clicked,content,[content] {
        Toast::show(content->window(),"录音索引已保存。",FeedbackTone::Success,3200);
    });
    QObject::connect(toastWarning,&QPushButton::clicked,content,[content] {
        Toast::show(content->window(),"存储集群接近预警阈值，归档任务将在低峰期重试；本次操作已保留。",FeedbackTone::Warning,5000);
    });
    QObject::connect(toastDanger,&QPushButton::clicked,content,[content] {
        Toast::show(content->window(),"导出失败：目标目录不可写。",FeedbackTone::Danger,0);
    });
    // 动作由业务处理：控件只发 actionTriggered，默认点击后关闭提示。
    QObject::connect(toastAction,&QPushButton::clicked,content,[content,toastHint] {
        auto* toast=Toast::show(content->window(),"录音已移到回收站。",FeedbackTone::Info,6000);
        toast->setActionText("撤销");
        QObject::connect(toast,&Toast::actionTriggered,toastHint,[toastHint] {
            toastHint->setText("已撤销删除（示例动作，未访问真实数据）。");
        });
    });
}
void addMessageAndAboutExamples(ResponsiveGridLayout* cards,QWidget* content)
{
    auto* messages=new GroupBox("消息铃铛与面板",content); auto* layout=new QVBoxLayout(messages); UiLayout::bindMargins(layout, 8, 6, 8, 8); UiLayout::bindSpacing(layout, 8);
    auto* model=new NotificationModel(content); model->setObjectName("CommonDemoNotifications"); model->setMaximumCount(200);
    // 稳定 ID 避免重复推送造成重复条目；时间为明确的模拟快照，不接入真实服务。
    model->addMessage({"import-001","录音导入完成","已导入 12 个录音文件，可到数据目录查看。",QDateTime::fromString("2026-10-28T09:30:00+08:00",Qt::ISODate),FeedbackTone::Success,false,"查看录音"});
    model->addMessage({"storage-001","存储容量提醒","实时存储集群使用率达到预警阈值，请检查归档策略。",QDateTime::fromString("2026-10-28T09:45:00+08:00",Qt::ISODate),FeedbackTone::Warning,false,"查看存储"});
    auto* top=new QHBoxLayout; auto* bell=new NotificationBell(messages); bell->setObjectName("CommonDemoBell"); bell->setModel(model); top->addWidget(bell);
    auto* summary=new Label(messages); summary->setObjectName("CommonDemoNotificationCount"); summary->setWordWrap(true); top->addWidget(summary,1); layout->addLayout(top);
    auto refresh=[summary,model] { summary->setText(QString("%1 条消息 · %2 条未读").arg(model->rowCount()).arg(model->unreadCount())); };
    refresh(); QObject::connect(model,&NotificationModel::unreadCountChanged,summary,[refresh](int) { refresh(); }); QObject::connect(model,&NotificationModel::countChanged,summary,[refresh](int) { refresh(); });
    auto* popup=new NotificationPopup(messages); popup->setObjectName("CommonDemoNotificationPopup"); popup->setModel(model);
    QObject::connect(bell,&QToolButton::clicked,popup,[popup,bell] { if(popup->isVisible())popup->hide(); else popup->popup(bell); });
    auto* add=new PushButton("模拟收到消息",messages); add->setObjectName("CommonDemoAddMessage"); layout->addWidget(add);
    QObject::connect(add,&QPushButton::clicked,model,[model,count=0]() mutable {
        ++count; model->addMessage({QString("demo-%1").arg(count),QString("分析任务 %1 已完成").arg(count),"任务结果已就绪。这里可以连接应用自己的任务列表或消息服务。",QDateTime::currentDateTime(),FeedbackTone::Info,false,"查看任务"});
    });
    auto* read=new PushButton("全部标为已读",messages); read->setAppearance(ButtonAppearance::Subtle); layout->addWidget(read); QObject::connect(read,&QPushButton::clicked,model,&NotificationModel::markAllRead);
    auto* hint=new Label("打开铃铛查看详情；标题栏与此处共享未读状态。",messages); hint->setWordWrap(true); layout->addWidget(hint); layout->addStretch();
    QObject::connect(popup->panel(),&NotificationPanel::actionRequested,popup,[popup,hint](const QString& id) { hint->setText("业务动作："+id+"（此处接入页面跳转）"); popup->hide(); }); cards->addWidget(messages);

    auto* about=new GroupBox("可配置关于页面",content); auto* form=new QVBoxLayout(about); UiLayout::bindMargins(form, 8, 6, 8, 8); UiLayout::bindSpacing(form, 8);
    auto* name=new LineEdit("水声数据管理中心",about); name->setObjectName("CommonDemoProductName"); name->setAccessibleName("产品名称"); form->addWidget(name);
    auto* version=new LineEdit("2.0.0-demo",about); version->setObjectName("CommonDemoProductVersion"); version->setAccessibleName("产品版本"); form->addWidget(version);
    auto* preview=new PushButton("预览关于窗口",about); preview->setObjectName("CommonDemoAboutPreview"); form->addWidget(preview);
    auto* description=new Label("修改名称和版本再预览；Logo、说明、版权、许可和链接均可配置。",about); description->setWordWrap(true); form->addWidget(description); form->addStretch();
    QObject::connect(preview,&QPushButton::clicked,about,[about,name,version] {
        auto* dialog=new AboutDialog(about); dialog->setObjectName("CommonDemoAboutDialog"); dialog->setAttribute(Qt::WA_DeleteOnClose);
        auto info=demoAboutInfo(); info.productName=name->text(); info.version=version->text(); dialog->setInfo(info);
        QObject::connect(dialog->aboutWidget(),&AboutWidget::linkActivated,dialog,[dialog](const QString& id,const QUrl&) {
            if(id=="licenses")if(auto* license=dialog->findChild<CollapsibleSection*>("AboutLicense"))license->setExpanded(true);
            if(id=="guide")dialog->setTitle("使用指南 · 项目 docs 目录提供完整接入说明");
        }); dialog->open();
    }); cards->addWidget(about);
}
}
CommonWidgetsPage::CommonWidgetsPage(QWidget* parent) : StyledWidget(parent)
{
    auto* scroll=new ScrollArea(this); scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame);
    scroll->setObjectName("CommonDemoScroll");
    auto* content=new StyledWidget; auto* layout=new QVBoxLayout(content); UiLayout::bindMargins(layout, 10); UiLayout::bindSpacing(layout, 8);
    auto* cards=new ResponsiveGridLayout(nullptr, {300, 8}, 3); cards->setContentsMargins(0,0,0,0); layout->addLayout(cards);
    addUtilityExamples(cards,content);
    auto* feedback=new GroupBox("消息与反馈",content); auto* feedbackLayout=new QVBoxLayout(feedback);
    UiLayout::bindMargins(feedbackLayout, 8, 6, 8, 8); UiLayout::bindSpacing(feedbackLayout, 8);

    auto* banner=new MessageBanner(content); banner->setObjectName("CommonDemoBanner");
    banner->setTone(FeedbackTone::Info); banner->setTitle("数据目录已连接");
    banner->setMessage("示例数据已就绪，可调整视图与筛选条件。");
    banner->setActionText("查看接线说明"); feedbackLayout->addWidget(banner); feedbackLayout->addStretch();
    connect(banner,&MessageBanner::actionRequested,this,[banner] {
        banner->setMessage("分段切换使用 currentChanged；筛选标签使用 toggled 和 removeRequested。所有状态由业务层控制。");
    });

    auto* filters=new GroupBox("视图与筛选",content); auto* left=new QVBoxLayout(filters); UiLayout::bindMargins(left, 8, 6, 8, 8); UiLayout::bindSpacing(left, 8);
    auto* segments=new SegmentedControl(filters); segments->setObjectName("CommonDemoSegments"); segments->setAccessibleName("录音视图");
    segments->addTab("全部录音"); segments->setTabData(0,"all");
    segments->addTab("待核验"); segments->setTabData(1,"pending");
    segments->addTab("已归档"); segments->setTabData(2,"archived");
    left->addWidget(segments);
    auto* hint=new Label("Space 切换条件，× / Delete 移除。",filters); hint->setWordWrap(true); left->addWidget(hint);
    auto* chipHost=new QWidget(filters); auto* chipLayout=new ResponsiveGridLayout(chipHost, {120, 6}, 3); chipLayout->setContentsMargins(0,0,0,0);
    QList<FilterChip*> chips;
    for(const QString& text:{QString("东海站点"),QString("WAV 格式"),QString("已核验")}) {
        auto* chip=new FilterChip(text,chipHost); chip->setRemovable(true); chip->setChecked(true); chip->setToolTip(text);
        chipLayout->addWidget(chip); chips.append(chip);
    }
    auto refreshSupportingText=[hint] {
        auto* tokens=ThemeTokens::instance();
        for(auto* label:{hint}) {
            auto palette=label->palette(); palette.setColor(QPalette::WindowText,tokens->textSecondary());
            palette.setColor(QPalette::Disabled,QPalette::WindowText,tokens->textDisabled()); label->setPalette(palette);
        }
    };
    ThemeTokens::instance()->bind(hint, refreshSupportingText);
    chips.last()->setTone(FeedbackTone::Success); left->addWidget(chipHost);
    auto* summary=new Label(filters); summary->setObjectName("CommonDemoSummary"); summary->setWordWrap(true); left->addWidget(summary); left->addStretch();
    auto updateSummary=[segments,chips,summary] {
        int active=0; for(auto* chip:chips)if(!chip->isHidden()&&chip->isChecked())++active;
        summary->setText(QString("当前视图：%1\n已启用 %2 项筛选条件").arg(segments->tabText(segments->currentIndex())).arg(active));
    };
    connect(segments,&QTabBar::currentChanged,this,[updateSummary](int) { updateSummary(); });
    for(auto* chip:chips) {
        connect(chip,&QAbstractButton::toggled,this,[updateSummary](bool) { updateSummary(); });
        // 控件只请求移除。示例隐藏并保留对象，方便恢复；真实应用应同步模型。
        connect(chip,&FilterChip::removeRequested,this,[chip,segments,updateSummary] { chip->hide(); segments->setFocus(Qt::OtherFocusReason); updateSummary(); });
    }
    auto* reset=new PushButton("恢复示例",filters); reset->setAppearance(ButtonAppearance::Subtle); left->addWidget(reset,0,Qt::AlignLeading);
    connect(reset,&QPushButton::clicked,this,[chips,banner,segments,updateSummary] {
        for(auto* chip:chips) { chip->show(); chip->setChecked(true); }
        segments->setCurrentIndex(0); banner->setTone(FeedbackTone::Info); banner->setTitle("数据目录已连接");
        banner->setMessage("可以继续调整筛选条件，所有数据均为合成示例。"); banner->show(); updateSummary();
    });
    updateSummary(); cards->addWidget(filters); cards->addWidget(feedback);

    auto* emptyCard=new GroupBox("空状态与下一步",content); auto* right=new QVBoxLayout(emptyCard); UiLayout::bindMargins(right, 4);
    auto* empty=new EmptyState(emptyCard); empty->setObjectName("CommonDemoEmptyState");
    empty->setTitle("没有符合条件的录音"); empty->setDescription("清除筛选，或选择其他目录。");
    empty->setActionText("清除筛选"); empty->setSecondaryActionText("选择数据目录"); right->addWidget(empty);
    connect(empty,&EmptyState::actionRequested,this,[chips,banner,updateSummary] {
        for(auto* chip:chips)chip->setChecked(false);
        banner->setTone(FeedbackTone::Success); banner->setTitle("已清除筛选条件");
        banner->setMessage("示例中的所有条件已取消选中；实际应用在此重新查询录音列表。"); banner->show(); updateSummary();
    });
    connect(empty,&EmptyState::secondaryActionRequested,this,[banner] {
        banner->setTone(FeedbackTone::Warning); banner->setTitle("尚未选择数据目录");
        banner->setMessage("此处接入业务的目录选择与扫描逻辑；示例不访问或导入实际文件。"); banner->show();
    });
    cards->addWidget(emptyCard);
    auto* stateCard=new GroupBox("结果状态",content);
    auto* states=new QVBoxLayout(stateCard);
    auto* chooser=new ComboBox(stateCard); chooser->setObjectName("DemoResultState");
    chooser->addItems({"加载中","暂无数据","无匹配","加载失败"}); chooser->setCurrentIndex(1);
    auto* resultState=new ResultState(stateCard);
    states->addWidget(chooser); states->addWidget(resultState,1);
    connect(chooser,QOverload<int>::of(&QComboBox::currentIndexChanged),resultState,[resultState](int index) {
        resultState->setState(static_cast<ResultState::State>(index));
        if (index==3) resultState->setDescription("演示数据暂不可用，请重试。");
    });
    connect(resultState,&ResultState::retryRequested,chooser,[chooser]{ chooser->setCurrentIndex(0); });
    connect(resultState,&ResultState::clearFilterRequested,chooser,[chooser]{ chooser->setCurrentIndex(1); });
    cards->addWidget(stateCard); addMessageAndAboutExamples(cards,content); layout->addStretch(); scroll->setWidget(content);
    auto* outer=new QVBoxLayout(this); outer->setContentsMargins(0,0,0,0); outer->addWidget(scroll);
}

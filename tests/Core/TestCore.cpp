#include <QSettings>
#include <QToolTip>
#include <QHelpEvent>
#include <basewidgets/Core/MultiScreenWorkspace.h>
#include <basewidgets/Core/DashboardTitleBar.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Core/UiLayout.h>
#include <basewidgets/Core/ResponsiveBreakpoint.h>
#include <basewidgets/Core/PopupPlacement.h>
#include <basewidgets/Containers/Frame.h>
#include "../support/TestSupport.h"

class CoreTests : public QObject {
    Q_OBJECT
    QTemporaryDir output;
private slots:
    void dashboardTitleUsesFreeSpaceBeforeEliding()
    {
        DashboardTitleBar bar;
        bar.setTitle("水声数据管理中心");
        bar.setSearchVisible(true);
        bar.setNotificationsVisible(true);
        bar.setSettingsVisible(true);
        bar.addTitleAction(new QAction("分析",&bar),CustomTitleBar::ActionPosition::Left);
        bar.resize(UiMetrics::size(&bar,640,60));
        bar.show();
        QApplication::processEvents();
        auto* label=bar.findChild<QLabel*>("TitleLabel");
        auto* icon=bar.findChild<QLabel*>("TitleIcon");
        QVERIFY(label && icon);
        QVERIFY(label->width()>=label->fontMetrics().horizontalAdvance(bar.title()));
        const auto caption=label->geometry().united(icon->geometry());
        for(auto* button:bar.findChildren<QAbstractButton*>(QString(),Qt::FindDirectChildrenOnly))
            if(button->isVisible()) QVERIFY(!caption.intersects(button->geometry()));
        bar.resize(UiMetrics::size(&bar,1200,60));
        QVERIFY(qAbs(label->geometry().united(icon->geometry()).center().x()-bar.rect().center().x())<=1);
    }

    void titlePopupUsesEditorLimitsAndRealHoverTarget()
    {
        QWidget window; QVBoxLayout layout(&window); CustomTitleBar bar(&window); layout.addWidget(&bar);
        bar.attachToWindow(&window); bar.setTitleAlignment(CustomTitleBar::TitleAlignment::Center);
        bar.setTitle(QString(300,'W')); bar.setSearchVisible(true); window.resize(1200,200);
        window.show(); window.activateWindow(); QTest::qWait(20);
        auto* label=bar.findChild<QLabel*>("TitleLabel"); QVERIFY(label);
        const auto point=label->geometry().center(); QVERIFY(bar.isDraggableAt(point));
        QHelpEvent help(QEvent::ToolTip,point,bar.mapToGlobal(point)); QApplication::sendEvent(&bar,&help);
        QVERIFY(QToolTip::text().contains(bar.title())); QToolTip::hideText();
        bar.searchEdit()->setMaxLength(3); QSignalSpy submit(&bar,&CustomTitleBar::searchSubmitted);
        QTest::keyClick(window.windowHandle(),Qt::Key_K,Qt::ControlModifier);
        auto* popup=bar.findChild<QLineEdit*>("TitleBarPopupSearchEdit"); QVERIFY(popup); QTRY_VERIFY(popup->isVisible());
        QTest::keyClicks(popup,"abcdef"); QCOMPARE(popup->text(),QString("abc")); QCOMPARE(bar.searchText(),popup->text());
        QTest::keyClick(popup,Qt::Key_Return); QCOMPARE(submit.count(),1); QCOMPARE(submit.first().first().toString(),QString("abc"));
        bar.focusSearch(); QVERIFY(popup->isVisible()); bar.searchEdit()->setEnabled(false);
        QVERIFY(!popup->isVisible()); bar.focusSearch(); QVERIFY(!popup->isVisible()); QCOMPARE(submit.count(),1);
        bar.searchEdit()->setEnabled(true); bar.focusSearch(); QVERIFY(popup->isVisible());
    }
    void popupClosesOnlyWhenAnchorFullyClipped()
    {
        class Multi : public MultiSelectComboBox { public: using MultiSelectComboBox::showPopup; };
        QScrollArea scroll; scroll.resize(610,220); auto* content=new QWidget; content->resize(580,1100); scroll.setWidget(content);
        NotificationBell bell(content); bell.setGeometry(30,80,46,40); NotificationPopup popup(&scroll);
        Multi box; box.setParent(content); box.setGeometry(120,80,230,40); box.setOptions({"A","B"});
        CustomTitleBar title(content); title.setSearchVisible(true); title.setGeometry(0,140,560,48);
        scroll.show(); QTest::qWait(10);
        auto* y=scroll.verticalScrollBar(); popup.popup(&bell); QVERIFY(bell.isDown());
        y->setValue(95); QVERIFY(popup.isVisible()); y->setValue(130); QVERIFY(!popup.isVisible()); QVERIFY(!bell.isDown());
        popup.popup(&bell); QVERIFY(!popup.isVisible()); QVERIFY(!bell.isDown());
        y->setValue(0); box.showPopup(); QVERIFY(box.view()->isVisible()); y->setValue(130); QVERIFY(!box.view()->isVisible());
        y->setValue(0); title.focusSearch(); auto* edit=title.findChild<QLineEdit*>("TitleBarPopupSearchEdit");
        QVERIFY(edit && edit->isVisible()); y->setValue(240); QVERIFY(!edit->isVisible());
    }
    void interruptedResizeAndScopedHover()
    {
        FramelessWidgetWindow main; FramelessDialog dlg; dlg.setResizeable(true);
        main.setContentWidget(new QLineEdit); dlg.setContentWidget(new QLineEdit);
        main.show(); dlg.show(); QApplication::processEvents();
        QWidget other; other.ensurePolished(); QVERIFY(!other.testAttribute(Qt::WA_Hover));
#ifdef Q_OS_LINUX
        for (auto* w:QList<QWidget*>{&main,&dlg}) {
            w->resize(600,400);
            for (auto reason:{QEvent::UngrabMouse,QEvent::WindowDeactivate,QEvent::None,QEvent::Hide}) {
                const auto before=w->geometry(); const QPoint edge(w->width()-1,w->height()/2);
                QTest::mousePress(w,Qt::LeftButton,{},edge);
                if (reason==QEvent::Hide) { w->hide(); w->show(); }
                else if (reason!=QEvent::None) { QEvent event(reason); QApplication::sendEvent(w,&event); }
                const auto point=edge-QPoint(100,0);
                QMouseEvent move(QEvent::MouseMove,point,w->mapToGlobal(point),Qt::NoButton,Qt::NoButton,Qt::NoModifier);
                QApplication::sendEvent(w,&move); QCOMPARE(w->geometry(),before); QVERIFY(QWidget::mouseGrabber()!=w);
                QTest::mouseRelease(w,Qt::LeftButton,{},point);
            }
            const QPoint edge(w->width()-1,w->height()/2); QTest::mousePress(w,Qt::LeftButton,{},edge);
            QMouseEvent move(QEvent::MouseMove,edge,w->mapToGlobal(edge)+QPoint(15,0),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(w,&move); QTest::mouseRelease(w,Qt::LeftButton); QCOMPARE(w->width(),615);
        }
#endif
    }
    void primaryActivationKeepsMaximized()
    {
        ScreenWindow primary; MultiScreenWorkspace workspace(&primary); primary.show();
        primary.setWindowState(Qt::WindowMaximized|Qt::WindowMinimized); workspace.activatePrimary();
        QVERIFY(primary.isMaximized()); QVERIFY(!primary.isMinimized());
        primary.setWindowState(Qt::WindowMinimized); workspace.activatePrimary();
        QVERIFY(!primary.isMaximized()); QVERIFY(!primary.isMinimized());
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
    void automaticScaleAndPreferences()
    {
        QCOMPARE(UiScaleManager::recommendedScale({1920,1080}),1.);
        QCOMPARE(UiScaleManager::recommendedScale({2560,1440}),1.);
        QCOMPARE(UiScaleManager::recommendedScale({3840,2160}),1.5);
        QCOMPARE(UiScaleManager::recommendedScale({2160,3840}),1.5);
        QCOMPARE(UiScaleManager::recommendedScale({3072,1728}),1.2);
        QCOMPARE(UiScaleManager::recommendedScale({5120,1440}),1.);
        QCOMPARE(UiScaleManager::recommendedScale({7680,4320}),2.);
        auto* manager=UiScaleManager::instance();
        QCOMPARE(manager->scaleFactorForScreen(nullptr), 1.);
        QWidget window;
        const QString file=output.filePath("zoom.ini");
        const QString path="UiScale/screens/"+MultiScreenWorkspace::screenKey(qApp->primaryScreen());
        {
            QSettings settings(file,QSettings::IniFormat);
            settings.setValue("UiScale/screens/other",1.75);
            settings.setValue(path,5.);
            manager->setSettings(&settings);
            QVERIFY(manager->isAutoScaleEnabled(&window));
            manager->setAutoScaleEnabled(false,&window);
            QVERIFY(!manager->isAutoScaleEnabled(&window));
            QVERIFY(manager->setScaleFactor(1.25,&window));
            QCOMPARE(manager->scaleFactorForScreen(UiScaleManager::screenFor(&window)), 1.25);
            QCOMPARE(UiMetrics::dp(&window,16),20);
        }
        manager->setSettings(nullptr);
        QVERIFY(manager->isAutoScaleEnabled());
        QSettings restored(file,QSettings::IniFormat);
        manager->setSettings(&restored);
        QCOMPARE(manager->scaleFactor(&window),1.25);
        QVERIFY(!manager->isAutoScaleEnabled());
        manager->setAutoScaleEnabled(true);
        QVERIFY(manager->isAutoScaleEnabled());
        QVERIFY(!restored.contains(path));
        QCOMPARE(restored.value("UiScale/screens/other").toDouble(),1.75);
        manager->setSettings(nullptr);
    }
    void applicationScaleRoundTrip()
    {
        auto* scale=UiScaleManager::instance();
        const QFont startup=qApp->font();
        struct RestoreScale { ~RestoreScale() { UiScaleManager::instance()->resetScale(); } } restore;
        QVERIFY(scale->setScaleFactor(1.0));
        const QFont original=qApp->font();
        ToggleSwitch toggle;
        QSignalSpy changes(scale,&UiScaleManager::scaleFactorChanged);
        QVERIFY(!scale->setScaleFactor(0.8));
        QVERIFY(!scale->setScaleFactor(2.1));
        QVERIFY(scale->setScaleFactor(1.25));
        QVERIFY(scale->setScaleFactor(1.25));
        QCOMPARE(toggle.sizeHint(),QSize(55,30));
        QCOMPARE(qApp->style()->pixelMetric(QStyle::PM_IndicatorWidth),20);
        QVERIFY(scale->setScaleFactor(2.0));
        QCOMPARE(UiMetrics::sp(14),28);
        QCOMPARE(toggle.sizeHint(),QSize(88,48));
        QVERIFY(scale->setScaleFactor(1.0));
        QCOMPARE(qApp->font(),original);
        QCOMPARE(changes.count(),3);
        scale->resetScale();
        QVERIFY(scale->isAutoScaleEnabled());
        QCOMPARE(qApp->font(),startup);
    }
    void layoutBindingsFollowDesignValues()
    {
        auto* scale = UiScaleManager::instance();
        struct Reset { ~Reset() { UiScaleManager::instance()->resetScale(); } } reset;
        QVERIFY(scale->setScaleFactor(1.0));
        Frame host;
        auto* layout = new QVBoxLayout(&host);
        auto* child = new Frame(&host);
        layout->addWidget(child);
        child->setMaximumWidth(750);
        UiLayout::bindWidthRange(child, 40, 100);
        UiLayout::bindMinimumHeight(child, 70);
        UiLayout::bindMinimumHeight(child, 81);
        UiLayout::bindSpacing(layout, 10);
        UiLayout::bindSpacing(layout, 9);
        UiLayout::bindMargins(layout, 3, 5, 7, 9);
        for (qreal factor : {1.25, 2., 1.5, 1.}) {
            QVERIFY(scale->setScaleFactor(factor, &host));
            QCOMPARE(child->minimumSize(), QSize(qRound(40*factor), qRound(81*factor)));
            QCOMPARE(child->maximumWidth(), qRound(100*factor));
            QCOMPARE(layout->spacing(), qRound(9*factor));
            QCOMPARE(layout->contentsMargins(), UiMetrics::margins(&host, {3,5,7,9}));
            QCOMPARE(StyleMetrics::rowHeight(child, child->fontMetrics(), 0, 8),
                     child->fontMetrics().height() + qRound(8*factor));
        }
        UiLayout::bindFixedSize(child, 100, 50);
        QVERIFY(scale->setScaleFactor(1.5));
        QCOMPARE(child->minimumSize(), QSize(150,75));
        QCOMPARE(child->maximumSize(), child->minimumSize());
        UiLayout::bindMinimumSize(child, 45, 80);
        QCOMPARE(child->maximumWidth(), 750);
        QCOMPARE(child->maximumHeight(), QWIDGETSIZE_MAX);
        UiLayout::bindWidthRange(child, 200, 30);
        QCOMPARE(child->minimumSize(), QSize(68,120));
        UiLayout::unbind(child);
        UiLayout::unbind(layout);
        QVERIFY(scale->setScaleFactor(1.0));
        QCOMPARE(child->minimumSize(), QSize(68,120));
        QCOMPARE(layout->spacing(), 14);
        UiLayout::bindHeightRange(child, 30, 90);
        delete child;
        QVERIFY(scale->setScaleFactor(1.25));
    }

    void breakpointUsesContentWidthAndZoom()
    {
        auto* scale = UiScaleManager::instance();
        struct Reset { ~Reset() { UiScaleManager::instance()->resetScale(); } } reset;
        QVERIFY(scale->setScaleFactor(1.0));
        Frame host;
        host.setFrameShape(QFrame::NoFrame);
        host.resize(300, 180);
        host.show();
        ResponsiveBreakpoint threshold(&host, 300, 10);
        QVERIFY(!threshold.isCompact());
        QSignalSpy changes(&threshold, &ResponsiveBreakpoint::compactChanged);
        host.setContentsMargins(1,0,1,0);
        QVERIFY(threshold.isCompact());
        host.resize(311, 180);
        QVERIFY(threshold.isCompact());
        host.resize(312, 180);
        QVERIFY(!threshold.isCompact());
        QVERIFY(scale->setScaleFactor(1.5));
        QVERIFY(threshold.isCompact());
        QVERIFY(scale->setScaleFactor(1.0));
        QVERIFY(!threshold.isCompact());
        QCOMPARE(changes.count(), 4);
    }

    void designWindowSizeIsAppliedOnce()
    {
        auto* scale = UiScaleManager::instance();
        struct Reset { ~Reset() { UiScaleManager::instance()->resetScale(); } } reset;
        QVERIFY(scale->setScaleFactor(1.5));
        FramelessWidgetWindow window;
        const auto available = UiScaleManager::screenFor(&window)->availableGeometry().size();
        QCOMPARE(window.size(), QSize(1650,1140).boundedTo(available));
        WindowPlacement::resizeToDesign(&window, {360, 240});
        QCOMPARE(window.size(), QSize(540,360).boundedTo(available));
        const auto saved = window.size();
        QVERIFY(scale->setScaleFactor(1.));
        WindowPlacement::resizeToDesign(&window, {});
        QCOMPARE(window.size(), saved);
        WindowPlacement::resizeToDesign(&window, {12000,12000});
        QCOMPARE(window.size(), available);
    }

    void popupGeometryAndTracking()
    {
        const QRect screen(-1000, -50, 1000, 600);
        QCOMPARE(PopupPlacement::geometry({-250,500,40,30}, screen, {240,170}, Qt::AlignRight, 4),
                 QRect(-450,326,240,170));
        QCOMPARE(PopupPlacement::geometry({-60,5,20,20}, screen, {200,90}, Qt::AlignLeft, 5),
                 QRect(-200,30,200,90));
        const auto side = PopupPlacement::geometry({-810,220,40,50}, screen, {400,520},
                                                   Qt::AlignRight, 6, {300,360});
        QVERIFY(screen.contains(side));
        QCOMPARE(side.left(), -764);
        QCOMPARE(PopupPlacement::geometry({-200,400,40,30}, screen, {2000,2000}), screen);
        QVERIFY(PopupPlacement::geometry({}, screen, {20,20}).isEmpty());

        auto* scale = UiScaleManager::instance();
        struct Reset { ~Reset() { UiScaleManager::instance()->resetScale(); } } reset;
        QVERIFY(scale->setScaleFactor(1.0));
        Frame host;
        host.resize(330, 100);
        NotificationBell first(&host), second(&host);
        second.move(90, 0);
        Frame popup(&host);
        popup.setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
        host.show();
        PopupPlacement::attach(&popup, &first, {{120,80}});
        popup.show();
        QCOMPARE(popup.size(), QSize(120,80));
        PopupPlacement::attach(&popup, &second, {{160,90}});
        first.hide();
        QVERIFY(popup.isVisible());
        QVERIFY(scale->setScaleFactor(1.5));
        QCOMPARE(popup.size(), QSize(240,135));
        second.hide();
        QVERIFY(!popup.isVisible());
        QVERIFY(scale->setScaleFactor(1.0));
        QCOMPARE(popup.size(), QSize(240,135));
    }

    void themeCallbackLifetime()
    {
        auto* tokens = ThemeTokens::instance();
        int calls = 0;
        {
            Frame context;
            tokens->bind(&context, [&calls] { ++calls; });
            QCOMPARE(calls, 1);
            tokens->reload(StyleManagerAdapter::instance());
            QCOMPARE(calls, 2);
        }
        tokens->reload(StyleManagerAdapter::instance());
        QCOMPARE(calls, 2);
    }

    void themesWithoutStylesheets()
    {
        auto* mgr = StyleManagerAdapter::instance();
        for (const QString theme : {QString("dark"), QString("light"), QString("dark")}) {
            QVERIFY(mgr->setCurrentTheme(theme));
            QVERIFY(mgr->updateTheme());
            QCOMPARE(ThemeTokens::instance()->bg0(), mgr->themeColor("pageBackgroundColor"));
            QCOMPARE(qApp->palette().color(QPalette::Window), ThemeTokens::instance()->bg0());
            QCOMPARE(qApp->palette().color(QPalette::Text), ThemeTokens::instance()->textPrimary());
            QVERIFY(qApp->styleSheet().isEmpty());
            QVERIFY(mgr->styleSheet().isEmpty());
        }
        QDirIterator css(output.path(), {"*.css"}, QDir::Files, QDirIterator::Subdirectories);
        QVERIFY(!css.hasNext());
    }
    void builtInThemeTextContrast()
    {
        auto* manager = StyleManagerAdapter::instance();
        for (const QString theme : manager->themes()) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            auto* tokens = ThemeTokens::instance();
            const QPalette palette = tokens->palette();
            for (const QColor& background : {tokens->bg0(), tokens->bg1(), tokens->bg2(),
                                            tokens->bgCtrl(), tokens->bgHover(), tokens->bgPressed(), tokens->titleBarBackground()})
                QVERIFY2(contrastRatio(tokens->textPrimary(), background) >= 4.5, qPrintable(theme));
            for (const QColor& background : {tokens->bg0(), tokens->bg1(), tokens->bg2(), tokens->bgCtrl(), tokens->bgHover()})
                QVERIFY2(contrastRatio(tokens->textSecondary(), background) >= 4.5, qPrintable(theme));
            // Gauge state labels and chart annotations must stay readable in both themes.
            for (const QColor& foreground : {tokens->primary(), tokens->danger(), tokens->warning(), tokens->success()})
                for (const QColor& background : {tokens->bg0(), tokens->bg1()})
                    QVERIFY2(contrastRatio(foreground, background) >= 4.5, qPrintable(theme + " " + foreground.name()));
            QVERIFY(contrastRatio(tokens->textPlaceholder(), tokens->bg1()) >= 4.5);
            QVERIFY(tokens->textPlaceholder() != tokens->textDisabled());
            QCOMPARE(tokens->textPlaceholder(), manager->themeColor("placeholderTextColor"));
            for (QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive}) {
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
                QCOMPARE(palette.color(group, QPalette::PlaceholderText), tokens->textPlaceholder());
#endif
                QVERIFY(contrastRatio(palette.color(group, QPalette::Highlight),
                                      palette.color(group, QPalette::HighlightedText)) >= 4.5);
            }
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
            QCOMPARE(palette.color(QPalette::Disabled, QPalette::PlaceholderText), tokens->textDisabled());
#endif
            LineEdit input; input.setPlaceholderText("输入录音名称");
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
            QCOMPARE(input.palette().color(QPalette::PlaceholderText), tokens->textPlaceholder());
#endif
            input.setText("录音样本"); input.selectAll();
            QVERIFY(contrastRatio(input.palette().highlight().color(), input.palette().highlightedText().color()) >= 4.5);
        }
    }
    void filledButtonsUseReadableText()
    {
        auto* manager = StyleManagerAdapter::instance();
        for (const QString theme : manager->themes()) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            for (ButtonAppearance appearance : {ButtonAppearance::Primary, ButtonAppearance::Danger}) {
                PushButton button("Action"); button.setAppearance(appearance);
                ToolButton tool; tool.setAppearance(appearance);
                for (QStyle::State state : {QStyle::State(QStyle::State_Enabled),
                                           QStyle::State(QStyle::State_Enabled | QStyle::State_MouseOver),
                                           QStyle::State(QStyle::State_Enabled | QStyle::State_Sunken)}) {
                    QStyleOptionButton option;
                    option.initFrom(&button); option.rect = QRect(0, 0, 140, 40); option.state = state;
                    QImage surface(option.rect.size(), QImage::Format_ARGB32_Premultiplied);
                    surface.fill(option.palette.window().color());
                    { QPainter painter(&surface); button.style()->drawPrimitive(QStyle::PE_PanelButtonCommand, &option, &painter, &button); }
                    const QColor ink = option.palette.color(QPalette::BrightText);
                    QVERIFY(contrastRatio(ink, surface.pixelColor(70, 20)) >= 4.5);
                    // Selection text may be dark on the brighter indicator blue; filled
                    // buttons keep their independently readable light caption and arrow.
                    auto containsInk = [&](const QImage& image) {
                        for (int y = 0; y < image.height(); ++y)
                            for (int x = 0; x < image.width(); ++x) {
                                const QColor pixel = image.pixelColor(x, y);
                                if (pixel.alpha() > 220 && qAbs(pixel.red() - ink.red()) < 4
                                    && qAbs(pixel.green() - ink.green()) < 4 && qAbs(pixel.blue() - ink.blue()) < 4) return true;
                            }
                        return false;
                    };
                    QImage label(surface.size(), QImage::Format_ARGB32_Premultiplied); label.fill(Qt::transparent);
                    option.text = "Action";
                    { QPainter painter(&label); button.style()->drawControl(QStyle::CE_PushButtonLabel, &option, &painter, &button); }
                    QVERIFY(containsInk(label));
                    QStyleOptionToolButton toolOption; toolOption.initFrom(&tool);
                    toolOption.rect = option.rect; toolOption.state = state;
                    toolOption.toolButtonStyle = Qt::ToolButtonTextOnly; toolOption.text = "Action"; toolOption.font = tool.font();
                    label.fill(Qt::transparent);
                    { QPainter painter(&label); tool.style()->drawControl(QStyle::CE_ToolButtonLabel, &toolOption, &painter, &tool); }
                    QVERIFY(containsInk(label));
                }
            }
        }
    }
    void externalThemeControlsPaletteAndSeries()
    {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const QString style=directory.path()+"/themes";
        QVERIFY(writeThemeFixture(style+"/themes.json", R"({"name":"themes","default_theme":"ocean","resources":{"primary":{"#0000ff":"primaryColor"}}})"));
        QVERIFY(writeThemeFixture(style+"/themes/ocean.xml", R"(<resources dark="1">
            <color name="primaryColor">#69B5A5</color>
            <color name="selectionColor">#294F65</color><color name="selectionTextColor">#D4E3EC</color>
            <color name="buttonTextColor">#20342C</color><color name="primaryButtonColor">#B8DCCF</color>
            <color name="dangerButtonColor">#EDBCBC</color><color name="plotCursorColor">#A5B4C3</color>
            <color name="seriesColor1">#77C4AC</color><color name="seriesColor2">#D0AF73</color>
            <color name="switchKnobColor">#CFD9D7</color></resources>)"));
        QVERIFY(writeThemeFixture(style+"/themes/paper.xml", R"(<resources><color name="primaryColor">#326CAA</color></resources>)"));
        auto* manager=StyleManagerAdapter::instance();
        struct RestoreTheme {
            QString path,style,theme,output;
            ~RestoreTheme() { StyleManagerAdapter::initialize(path,style,theme); StyleManagerAdapter::instance()->setOutputDirPath(output); }
        } restore{manager->stylesDirPath(),manager->currentStyle(),manager->currentTheme(),manager->outputDirPath()};
        StyleManagerAdapter::initialize(directory.path(),"themes","ocean");
        manager->setOutputDirPath(directory.path()+"/generated");
        QVERIFY(manager->themes().contains("ocean")); QVERIFY(manager->updateTheme());
        auto* tokens=ThemeTokens::instance();
        QCOMPARE(tokens->primary(),QColor("#69B5A5")); QCOMPARE(tokens->bg0(),QColor("#202327"));
        QCOMPARE(qApp->palette().highlight().color(),QColor("#294F65"));
        QCOMPARE(qApp->palette().highlightedText().color(),QColor("#D4E3EC"));
        QCOMPARE(qApp->palette().brightText().color(),QColor("#20342C"));
        QCOMPARE(tokens->primaryButton(),QColor("#B8DCCF")); QCOMPARE(tokens->dangerButton(),QColor("#EDBCBC"));
        QCOMPARE(tokens->plotCursor(),QColor("#A5B4C3")); QCOMPARE(tokens->switchKnob(),QColor("#CFD9D7"));
        QCOMPARE(tokens->seriesColor(0),QColor("#77C4AC")); QCOMPARE(tokens->seriesColor(6),tokens->seriesColor(0));
        QVERIFY(!tokens->seriesColor(-1).isValid());
        AcousticWaveformPlot waveform; waveform.addChannel("Default"); waveform.addChannel("Fixed",QColor("#EC7F91"));
        AcousticSpectrumPlot spectrum;
        RateHistoryPlot rates; rates.addSeries("Default"); rates.addSeries("Fixed",QColor("#EC7F91"));
        BeamPatternPlot beams; QVERIFY(beams.setBeam("a","Default",{0,90},{-5,-10}));
        QVERIFY(beams.setBeam("b","Fixed",{0,90},{-5,-10},QColor("#EC7F91")));
        QCOMPARE(waveform.graph(0)->pen().color(),tokens->seriesColor(0));
        QCOMPARE(spectrum.graph(1)->pen().color(),tokens->seriesColor(1));
        for(ButtonAppearance appearance:{ButtonAppearance::Primary,ButtonAppearance::Danger}) {
            PushButton button("Configured"); button.setAppearance(appearance);
            for(QStyle::State state:{QStyle::State(QStyle::State_Enabled),QStyle::State(QStyle::State_Enabled|QStyle::State_MouseOver),QStyle::State(QStyle::State_Enabled|QStyle::State_Sunken)}) {
                QStyleOptionButton option; option.initFrom(&button); option.rect=QRect(0,0,120,40); option.state=state;
                QImage image(option.rect.size(),QImage::Format_ARGB32_Premultiplied); image.fill(Qt::transparent);
                { QPainter painter(&image); button.style()->drawPrimitive(QStyle::PE_PanelButtonCommand,&option,&painter,&button); }
                QVERIFY(contrastRatio(image.pixelColor(60,20),option.palette.brightText().color())>=4.5);
            }
        }
        QVERIFY(manager->setCurrentTheme("paper")); QVERIFY(manager->updateTheme());
        QVERIFY(!manager->isCurrentThemeDark()); QCOMPARE(tokens->bg0(),QColor("#E9EDF2"));
        for(StyledPlot* plot:{static_cast<StyledPlot*>(&waveform),static_cast<StyledPlot*>(&rates),static_cast<StyledPlot*>(&beams)}) {
            QCOMPARE(plot->graph(0)->pen().color(),tokens->seriesColor(0));
            QCOMPARE(plot->graph(1)->pen().color(),QColor("#EC7F91"));
        }
        QCOMPARE(spectrum.graph(0)->pen().color(),tokens->seriesColor(0));
        QCOMPARE(spectrum.graph(1)->pen().style(),Qt::DashLine);
        QVERIFY(waveform.setSeriesColor(waveform.graph(1),1)); // restore automatic theme color
        QVERIFY(!waveform.setSeriesColor(rates.graph(0),0)); QVERIFY(!waveform.setSeriesColor(nullptr,0));
        QVERIFY(!waveform.setSeriesColor(waveform.graph(0),-1));
        QPen custom=waveform.graph(0)->pen(); custom.setColor(QColor("#AABBCC")); custom.setWidthF(2.5); waveform.graph(0)->setPen(custom);
        QVERIFY(beams.setBeam("a","Fixed later",{0,90},{-5,-10},QColor("#778899")));
        rates.removeGraph(rates.graph(0)); // deleted graph must not leave a theme callback dangling
        QVERIFY(manager->setCurrentTheme("ocean")); QVERIFY(manager->updateTheme());
        QCOMPARE(waveform.graph(0)->pen().color(),QColor("#AABBCC")); QCOMPARE(waveform.graph(0)->pen().widthF(),2.5);
        QCOMPARE(waveform.graph(1)->pen().color(),tokens->seriesColor(1));
        QCOMPARE(beams.graph(0)->pen().color(),QColor("#778899"));
        QVERIFY(qApp->styleSheet().isEmpty());
    }
    void segmentedControlNavigation()
    {
        SegmentedControl segment; segment.setAccessibleName("Record view");
        segment.addTab("All"); segment.addTab("Disabled"); segment.addTab("Archived");
        segment.setTabData(2,"archived"); segment.setTabEnabled(1,false); segment.resize(380,42); segment.show();
        segment.activateWindow(); segment.setFocus(Qt::TabFocusReason); QTest::qWait(20);
        QSignalSpy changed(&segment,&QTabBar::currentChanged);
        QTest::keyClick(&segment,Qt::Key_Right); QCOMPARE(segment.currentIndex(),2); QCOMPARE(changed.count(),1);
        QCOMPARE(segment.tabData(segment.currentIndex()).toString(),QString("archived"));
        segment.setCurrentIndex(2); QCOMPARE(changed.count(),1);
        QTest::mouseClick(&segment,Qt::LeftButton,Qt::NoModifier,segment.tabRect(1).center()); QCOMPARE(segment.currentIndex(),2);
        segment.setLayoutDirection(Qt::RightToLeft); segment.setCurrentIndex(0);
        QVERIFY(segment.tabRect(0).center().x()>segment.tabRect(2).center().x());
        QTest::keyClick(&segment,Qt::Key_Left); QCOMPARE(segment.currentIndex(),2);
        segment.setTabText(2,QString(100,'W')); segment.resize(180,42);
        QVERIFY(!render(segment).isNull()); // long options use Qt elision/scrolling
        segment.removeTab(2); QVERIFY(segment.currentIndex()!=2);
    }
    void pageCountCallbackCanRedirectOrDestroy()
    {
        Pagination pages;
        pages.setPageCount(10);
        pages.setCurrentPage(8);
        QSignalSpy changed(&pages, &Pagination::currentPageChanged);
        connect(&pages, &Pagination::pageCountChanged, &pages, [&] { pages.setCurrentPage(0); });
        pages.setPageCount(3);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(pages.currentPage(), 0);
        QPointer<Pagination> transient = new Pagination;
        transient->setPageCount(10);
        transient->setCurrentPage(8);
        connect(transient.data(), &Pagination::pageCountChanged, this, [&] { delete transient.data(); });
        transient->setPageCount(3);
        QVERIFY(!transient);
    }

    void nativeDensityAndTextInsets()
    {
        using Density = StyleMetrics::Density;
        QLineEdit field;
        QStyleOptionFrame option;
        option.initFrom(&field);
        option.rect = QRect(0, 0, 180, 40);
        int previous = 0;
        for (auto density : {Density::Compact, Density::Normal, Density::Comfortable}) {
            NativeStyle style(density);
            const int height = style.sizeFromContents(QStyle::CT_LineEdit, &option, QSize(80, 10), &field).height();
            QVERIFY(height > previous);
            previous = height;
            field.setTextMargins(0, 0, 0, 0);
            const QRect padded = style.subElementRect(QStyle::SE_LineEditContents, &option, &field);
            field.setTextMargins(30, 0, 6, 0);
            const QRect custom = style.subElementRect(QStyle::SE_LineEditContents, &option, &field);
            QVERIFY(padded.left() > custom.left() && padded.right() < custom.right());
        }
        QFont pixels;
        pixels.setPixelSize(16);
        QCOMPARE(StyleMetrics::font(pixels, StyleMetrics::TextRole::Body), pixels);
        QVERIFY(StyleMetrics::font(pixels, StyleMetrics::TextRole::Heading).pixelSize() > 16);
    }

    void statusBarExplicitStateAndClock()
    {
        StatusBar status; auto* indicator=status.addIndicator("演示 · 未连接设备");
        QCOMPARE(indicator->tone(),FeedbackTone::Neutral); indicator->setText("连接失败"); indicator->setTone(FeedbackTone::Danger);
        status.setVersionText("v1.0.1"); status.setClockVisible(true);
        QVERIFY(!status.findChild<QLabel*>("StatusClock")->text().isEmpty());
        QCOMPARE(status.findChild<QLabel*>("StatusVersion")->text(),QString("v1.0.1"));
        status.setClockVisible(false); QVERIFY(status.findChild<QLabel*>("StatusClock")->isHidden());
        status.setVersionText(""); QVERIFY(status.findChild<QLabel*>("StatusVersion")->isHidden());
    }
    void scrollBarGeometryAndButtons()
    {
        for (Qt::Orientation orientation : {Qt::Horizontal, Qt::Vertical}) {
            QScrollBar bar(orientation); bar.setRange(0,100); bar.setPageStep(20); bar.setValue(50);
            bar.resize(orientation == Qt::Horizontal ? QSize(240,14) : QSize(14,240)); bar.show();
            QStyleOptionSlider opt; opt.initFrom(&bar); opt.orientation = orientation;
            opt.minimum = 0; opt.maximum = 100; opt.sliderPosition = 50; opt.sliderValue = 50;
            opt.pageStep = 20; opt.subControls = QStyle::SC_All;
            const QRect thumb = bar.style()->subControlRect(QStyle::CC_ScrollBar,&opt,QStyle::SC_ScrollBarSlider,&bar);
            QCOMPARE(bar.style()->hitTestComplexControl(QStyle::CC_ScrollBar,&opt,thumb.center(),&bar),QStyle::SC_ScrollBarSlider);
            const QImage image = render(bar);
            QCOMPARE(image.pixelColor(thumb.center()),bar.palette().color(QPalette::Mid));
            const QRect add = bar.style()->subControlRect(QStyle::CC_ScrollBar,&opt,QStyle::SC_ScrollBarAddLine,&bar);
            QTest::mouseClick(&bar,Qt::LeftButton,Qt::NoModifier,add.center()); QVERIFY(bar.value() > 50);
        }
    }
    void cleanThemeBundle()
    {
        const QString path = QStringLiteral(BASEWIDGETS_GENERATED_RCC);
        QVERIFY(QResource::registerResource(path,"/bundle-check"));
        QDirIterator css(":/bundle-check/styles", {"*.css","*.qss","*.css.template"}, QDir::Files, QDirIterator::Subdirectories);
        QVERIFY(!css.hasNext());
        QVERIFY(QFile::exists(":/bundle-check/styles/themes/themes/dark.xml"));
        QVERIFY(QResource::unregisterResource(path,"/bundle-check"));
    }
    void mainWindowLayoutAndOwnership()
    {
        FramelessWidgetWindow window;
        window.setTitle(QString(200,'x'));
        auto* content = new QLabel("Content"); window.setContentWidget(content);
        auto* menu = new QMenuBar; menu->addMenu("File"); window.setMenuBar(menu);
        auto* toolbar = new QToolBar; toolbar->addAction("Action"); window.setToolBar(toolbar);
        auto* status = new QStatusBar; status->showMessage("Ready"); window.setStatusBar(status);
        window.resize(800,600); window.show(); QTest::qWait(30);
        QCOMPARE(window.contentWidget(),content);
        QCOMPARE(window.windowTitle(),QString(200,'x'));
        QCOMPARE(window.toolBarArea(toolbar),Qt::TopToolBarArea);
        QCOMPARE(static_cast<QMainWindow*>(&window)->statusBar(),status);
        QVERIFY(window.width() < 1000); // the long title must not force the main window wider
        QVERIFY(toolbar->mapTo(&window,QPoint()).y() >= menu->mapTo(&window,QPoint()).y()+menu->height());
        QVERIFY(content->mapTo(&window,QPoint()).y()+content->height() <= status->mapTo(&window,QPoint()).y());
        QPointer<QWidget> old = content;
        auto* replacement = new QLabel("Replacement"); window.setContentWidget(replacement);
        QVERIFY(old->isHidden()); QCOMPARE(window.contentWidget(),replacement);
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete); QVERIFY(old.isNull());
        window.setMenuBar(nullptr); window.setToolBar(nullptr); window.setStatusBar(nullptr);
        QVERIFY(!window.menuBar()); QVERIFY(!window.toolBar()); QVERIFY(!window.statusBar());
        window.setResizableEdgesEnabled(false); window.showMaximized(); window.activateWindow();
        QTest::qWait(30); window.showFullScreen(); QTest::qWait(30);
        QVERIFY(window.isFullScreen());
        QTest::keyClick(&window,Qt::Key_F11); QTest::qWait(30);
        QVERIFY(window.isMaximized()); QVERIFY(!window.isResizeable());
    }
    void titleIconDpiAndAspectRatio()
    {
        CustomTitleBar title; title.resize(UiMetrics::size(&title,600,48)); title.setTitle("水声数据管理"); title.setSettingsVisible(true); title.setUserVisible(true);
        title.setUserInfo("演示用户"); title.show(); QCoreApplication::processEvents();
        auto* label=title.findChild<QLabel*>("TitleIcon"); QVERIFY(label);
        QCOMPARE(label->size(),UiMetrics::size(&title,20,20)); QCOMPARE(title.settingsButton()->iconSize(),UiMetrics::size(&title,20,20)); QCOMPARE(title.userButton()->iconSize(),UiMetrics::size(&title,20,20));
        const QString directory=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        for(qreal scale:{1.,1.25,1.5,2.}) {
            QImage image(QSize(qRound(title.width()*scale),qRound(title.height()*scale)),QImage::Format_ARGB32_Premultiplied);
            image.setDevicePixelRatio(scale); image.fill(Qt::transparent); title.render(&image);
            if(!directory.isEmpty()) { QDir().mkpath(directory); QVERIFY(image.save(QString("%1/title-vector-%2.png").arg(directory).arg(scale))); }
            QImage mark(label->size()*scale,QImage::Format_ARGB32_Premultiplied);
            mark.setDevicePixelRatio(scale); mark.fill(Qt::transparent); label->render(&mark);
            QRect blue;
            for(int y=0;y<mark.height();++y)for(int x=0;x<mark.width();++x) {
                const auto color=mark.pixelColor(x,y);
                if(color.blue()>color.red()+50 && color.blue()>color.green()+20)blue=blue.united(QRect(x,y,1,1));
            }
            QVERIFY(!blue.isEmpty()); QVERIFY(qAbs(blue.center().x()-mark.rect().center().x())<=1);
            QVERIFY(qAbs(blue.center().y()-mark.rect().center().y())<=1);
            QVERIFY(blue.width()>mark.width()*0.8); QVERIFY(blue.height()>mark.height()*0.8);
        }
        // A non-square application icon must fit rather than stretch/crop, even at DPR=2.
        QPixmap wide(80,40); wide.fill(Qt::red); title.setIcon(QIcon(wide));
        QImage image(label->size()*2,QImage::Format_ARGB32_Premultiplied); image.setDevicePixelRatio(2); image.fill(Qt::transparent); label->render(&image);
        QRect red;
        for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x) {
            const auto color=image.pixelColor(x,y); if(color.red()>200&&color.green()<50)red=red.united(QRect(x,y,1,1));
        }
        QVERIFY(qAbs(red.width()-2*red.height())<=2); QVERIFY(qAbs(red.center().y()-image.rect().center().y())<=1);
        for(const auto& icon:{"settings","search","more","user","bell"})
            QVERIFY(QFile::exists(QString(":/styles/themes/common/icons/titlebar/%1.svg").arg(icon)));
    }
    void titleActionOpticalSizesAcrossThemesAndScales()
    {
        CustomTitleBar title; title.resize(UiMetrics::size(&title,1100,48)); title.setSearchVisible(false);
        title.setTitle("分析工作台"); title.setSettingsVisible(true); title.setUserVisible(true);
        title.setNotificationsVisible(true); title.setUserInfo("演示用户");
        QAction tasks("任务中心",&title); title.addTitleAction(&tasks);
        QMenu userMenu; userMenu.addAction("用户信息"); title.userButton()->setMenu(&userMenu);
        title.show();
        const QString directory=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        for(const QString theme:{QString("dark"),QString("light"),QString("sg-blue")}) {
            auto* manager=StyleManagerAdapter::instance(); QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            QCoreApplication::processEvents();
            const QList<QToolButton*> controls{title.notificationButton(),title.settingsButton(),title.userButton()};
            for(auto* control:controls) { QCOMPARE(control->iconSize(),UiMetrics::size(&title,20,20)); QVERIFY(!control->icon().isNull()); }
            QCOMPARE(controls[0]->geometry().center().y(),controls[1]->geometry().center().y());
            QCOMPARE(controls[1]->geometry().center().y(),controls[2]->geometry().center().y());
            for(qreal scale:{1.,1.25,1.5,2.}) {
                QList<QRect> bounds;
                for(auto* control:controls) {
                    QImage icon(control->iconSize()*scale,QImage::Format_ARGB32_Premultiplied);
                    icon.setDevicePixelRatio(scale); icon.fill(Qt::transparent);
                    { QPainter painter(&icon); control->icon().paint(&painter,QRect(QPoint(),control->iconSize())); }
                    QRect ink;
                    for(int y=0;y<icon.height();++y)for(int x=0;x<icon.width();++x)
                        if(icon.pixelColor(x,y).alpha()>80)ink=ink.united(QRect(x,y,1,1));
                    QVERIFY(!ink.isEmpty()); QVERIFY(ink.height()>=icon.height()*0.75); QVERIFY(ink.height()<=icon.height());
                    QVERIFY(qAbs(ink.center().y()-icon.rect().center().y())<=qCeil(scale));
                    bounds.append(ink);
                }
                const int iconHeight=qRound(controls.first()->iconSize().height()*scale);
                for(const QRect& ink:bounds)QVERIFY(qAbs(ink.height()-bounds.first().height())<=qCeil(iconHeight*0.1));
                if(!directory.isEmpty()) {
                    QImage full(QSize(qRound(title.width()*scale),qRound(title.height()*scale)),QImage::Format_ARGB32_Premultiplied);
                    full.setDevicePixelRatio(scale); full.fill(Qt::transparent); title.render(&full);
                    QRect crop=controls.first()->geometry().united(controls.last()->geometry());
                    for(auto* button:title.findChildren<QToolButton*>())if(button->defaultAction()==&tasks)crop=crop.united(button->geometry());
                    crop=crop.adjusted(-8,-6,8,6).intersected(title.rect());
                    const QRect physical(qFloor(crop.x()*scale),qFloor(crop.y()*scale),qCeil(crop.width()*scale),qCeil(crop.height()*scale));
                    QDir().mkpath(directory);
                    QVERIFY(full.copy(physical).save(directory+QString("/title-actions-%1-%2.png").arg(theme).arg(scale)));
                }
            }
        }
    }
    void screenWorkspaceRolesAndSharedModel()
    {
        ScreenWindow primary; primary.setTitle("主控"); primary.resize(700,500); primary.show();
        MultiScreenWorkspace workspace(&primary);
        QStandardItemModel model(3,2); model.setData(model.index(0,0),"shared recording");
        int created=0;
        connect(&workspace,&MultiScreenWorkspace::windowCreated,&primary,[&](const QString&,ScreenWindow* window) {
            ++created; auto* table=new AdvancedTable; table->setSourceModel(&model); window->setContentWidget(table);
            window->setContextText("采集源 A / 子屏独立状态");
        });
        QVERIFY(!workspace.openSecondary("",WindowPlacement::screenFor(&primary))); QVERIFY(!workspace.openSecondary("invalid",nullptr));
        auto* direction=workspace.openSecondary("direction",WindowPlacement::screenFor(&primary),"测向子屏");
        auto* data=workspace.openSecondary("data",WindowPlacement::screenFor(&primary),"数据管理子屏");
        QVERIFY(direction&&data); QCOMPARE(created,2); QVERIFY(direction!=data);
        QVERIFY(!direction->parentWidget()); QVERIFY(!direction->testAttribute(Qt::WA_QuitOnClose));
        QCOMPARE(primary.role(),ScreenWindow::Role::Primary); QCOMPARE(direction->role(),ScreenWindow::Role::Secondary);
        QCOMPARE(direction->titleBar()->profile(),CustomTitleBar::Profile::SecondaryWindow);
        auto expectedHeight=[](CustomTitleBar* bar,int minimum) {
            return qMax(UiMetrics::dp(bar,minimum),bar->fontMetrics().height()+UiMetrics::dp(bar,20));
        };
        QCOMPARE(direction->titleBar()->height(),expectedHeight(direction->titleBar(),40));
        QCOMPARE(primary.titleBar()->height(),expectedHeight(primary.titleBar(),48));
        QVERIFY(direction->titleBar()->settingsButton()->isHidden()); QVERIFY(direction->titleBar()->userButton()->isHidden());
        QVERIFY(!direction->titleBar()->findChild<QToolButton*>("TitleBarMaxButton")->isHidden());
        QCOMPARE(direction->statusBar()->objectName(),QString("SecondaryScreenStatusBar"));
        QCOMPARE(primary.statusBar()->objectName(),QString("PrimaryScreenStatusBar"));
        QVERIFY(direction->findChild<QToolButton*>("ReturnToPrimaryButton"));
        auto* first=qobject_cast<AdvancedTable*>(direction->contentWidget()); auto* second=qobject_cast<AdvancedTable*>(data->contentWidget());
        QVERIFY(first&&second); QCOMPARE(first->sourceModel(),second->sourceModel());
        model.setData(model.index(0,0),"updated across screens");
        QCOMPARE(first->pager()->index(0,0).data().toString(),QString("updated across screens"));
        QCOMPARE(second->pager()->index(0,0).data().toString(),QString("updated across screens"));
        primary.showMinimized(); QCoreApplication::processEvents(); QVERIFY(direction->isVisible()); QVERIFY(!direction->isMinimized());
        direction->findChild<QToolButton*>("ReturnToPrimaryButton")->click(); QVERIFY(!primary.isMinimized());
        workspace.closeSecondary("direction"); QVERIFY(!direction->isVisible()); QVERIFY(data->isVisible());
        QCOMPARE(workspace.openSecondary("direction",WindowPlacement::screenFor(&primary)),direction); QCOMPARE(created,2); QVERIFY(direction->isVisible());
        QVERIFY(!workspace.setPrimaryScreen(nullptr)); QVERIFY(workspace.setPrimaryScreen(WindowPlacement::screenFor(&primary)));
        primary.close(); QVERIFY(!direction->isVisible()); QVERIFY(!data->isVisible());
        QVERIFY(!workspace.openSecondary("after shutdown",WindowPlacement::screenFor(&primary)));
    }
    void screenWorkspaceTopologyAndOwnership()
    {
        QCOMPARE(MultiScreenWorkspace::secondaryScreenIndexes(1,0),QList<int>());
        QCOMPARE(MultiScreenWorkspace::secondaryScreenIndexes(2,0),QList<int>({1}));
        QCOMPARE(MultiScreenWorkspace::secondaryScreenIndexes(3,1),QList<int>({0,2}));
        QCOMPARE(MultiScreenWorkspace::secondaryScreenIndexes(3,2),QList<int>({0,1}));
        QVERIFY(MultiScreenWorkspace::secondaryScreenIndexes(3,-1).isEmpty());
        ScreenWindow primary;
        auto* workspace=new MultiScreenWorkspace(&primary);
        QPointer<ScreenWindow> a=workspace->openSecondary("view-a",WindowPlacement::screenFor(&primary));
        QPointer<ScreenWindow> b=workspace->openSecondary("view-b",WindowPlacement::screenFor(&primary));
        QVERIFY(a&&b); QVERIFY(!MultiScreenWorkspace::screenKey(WindowPlacement::screenFor(&primary)).isEmpty());
        QCOMPARE(workspace->targetScreen("view-a"),WindowPlacement::screenFor(&primary));
        workspace->setAutomaticSecondaryWindows(true); QVERIFY(workspace->automaticSecondaryWindows());
        workspace->setAutomaticSecondaryWindows(false); QVERIFY(a->isVisible()); // manually assigned views remain open
        delete a; QVERIFY(!workspace->secondaryIds().contains("view-a"));
        delete workspace; QVERIFY(b.isNull()); // controller owns top-level child-screen lifetimes
        // A window-created hook may reject/delete a window without leaving a dangling entry.
        MultiScreenWorkspace rejecting(&primary);
        connect(&rejecting,&MultiScreenWorkspace::windowCreated,&primary,[](const QString&,ScreenWindow* window) { delete window; });
        QVERIFY(!rejecting.openSecondary("rejected",WindowPlacement::screenFor(&primary))); QVERIFY(rejecting.secondaryIds().isEmpty());
    }
    void screenWorkspaceSimulatedDisconnect()
    {
        // Exercise only controller signal handling; QGuiApplication's real screen inventory
        // is unchanged. This does not claim a physical hotplug or compositor test.
        ScreenWindow primary; MultiScreenWorkspace workspace(&primary);
        auto* screen=WindowPlacement::screenFor(&primary); auto* child=workspace.openSecondary("preview",screen); QVERIFY(child);
        QSignalSpy available(&workspace,&MultiScreenWorkspace::secondaryAvailabilityChanged);
        QVERIFY(QMetaObject::invokeMethod(qGuiApp,"screenRemoved",Qt::DirectConnection,Q_ARG(QScreen*,screen)));
        QVERIFY(!child->isVisible()); QVERIFY(workspace.isSuspended("preview"));
        workspace.synchronizeScreens(); QVERIFY(child->isVisible()); QVERIFY(!workspace.isSuspended("preview"));
        QVERIFY(available.count()>=2);
        workspace.closeSecondary("preview");
        QVERIFY(QMetaObject::invokeMethod(qGuiApp,"screenRemoved",Qt::DirectConnection,Q_ARG(QScreen*,screen)));
        workspace.synchronizeScreens(); QVERIFY(!child->isVisible()); QVERIFY(!workspace.isSuspended("preview"));
    }
    void screenRoleVisuals()
    {
        ScreenWindow primary; ScreenWindow secondary(ScreenWindow::Role::Secondary);
        primary.setTitle("水声数据管理 · 主控"); primary.titleBar()->setSearchVisible(true); primary.titleBar()->setSettingsVisible(true); primary.titleBar()->setUserVisible(true); primary.titleBar()->setUserInfo("演示用户");
        secondary.setTitle("测向分析 · 子屏 2");
        primary.setContextText("主控会话 / 全局任务状态"); secondary.setContextText("测站 A · 测向视图");
        for(auto* window:{&primary,&secondary}) {
            auto* content=new QWidget; auto* layout=new QVBoxLayout(content);
            auto* checked=new CheckBox("选中"); checked->setChecked(true); auto* half=new CheckBox("半选"); half->setTristate(true); half->setCheckState(Qt::PartiallyChecked);
            auto* radio=new RadioButton("选项 A"); radio->setChecked(true); auto* unchecked=new RadioButton("选项 B");
            layout->addWidget(checked); layout->addWidget(half); layout->addWidget(radio); layout->addWidget(unchecked); layout->addStretch();
            window->setContentWidget(content); window->resize(900,360);
        }
        const QString directory=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        for(const QString theme:{QString("dark"),QString("light")}) {
            auto* manager=StyleManagerAdapter::instance(); QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            for(auto* window:{&primary,&secondary}) {
                window->show(); QCoreApplication::processEvents();
                for(qreal dpr:{1.,1.25,1.5,2.}) {
                    QImage image(QSize(qRound(window->width()*dpr),qRound(window->height()*dpr)),QImage::Format_ARGB32_Premultiplied);
                    image.setDevicePixelRatio(dpr); image.fill(Qt::transparent); window->render(&image);
                    if(!directory.isEmpty()) {
                        QDir().mkpath(directory);
                        QVERIFY(image.save(QString("%1/ScreenRole-%2-%3-%4.png").arg(directory,theme).arg(int(window->role())).arg(dpr)));
                    }
                }
            }
        }
    }
    void titleBarIdentityAndProfiles()
    {
        QWidget window,other;
        window.setWindowTitle("Window identity"); other.setWindowTitle("Second identity");
        QPixmap red(24,24); red.fill(Qt::red); QPixmap blue(24,24); blue.fill(Qt::blue);
        const QIcon windowIcon(red),overrideIcon(blue); window.setWindowIcon(windowIcon);
        CustomTitleBar title; title.resize(UiMetrics::size(&title,1100,48));
        title.attachToWindow(&window); QCOMPARE(title.title(),QString("Window identity")); QCOMPARE(title.icon().cacheKey(),windowIcon.cacheKey());
        title.setTitle("Independent title"); title.setIcon(overrideIcon);
        window.setWindowTitle("Changed window"); window.setWindowIcon(QIcon()); title.updateIcons();
        QCOMPARE(title.title(),QString("Independent title")); QCOMPARE(title.icon().cacheKey(),overrideIcon.cacheKey());
        QCOMPARE(window.windowTitle(),QString("Changed window"));
        title.attachToWindow(&other); QCOMPARE(title.title(),QString("Independent title"));
        title.resetTitle(); QCOMPARE(title.title(),QString("Second identity"));
        window.setWindowTitle("Old window must not affect new binding"); QCOMPARE(title.title(),QString("Second identity"));
        title.setTitle(""); title.setIcon(QIcon()); QVERIFY(title.title().isEmpty()); QVERIFY(title.icon().isNull());
        title.resetTitle(); title.resetIcon(); QVERIFY(!title.icon().isNull());
        title.setSearchVisible(true); title.setSettingsVisible(true); title.setUserVisible(true);
        title.setProfile(CustomTitleBar::Profile::Dialog);
        QCOMPARE(title.profile(),CustomTitleBar::Profile::Dialog); QVERIFY(title.icon().isNull());
        QVERIFY(title.settingsButton()->isHidden()); QVERIFY(title.userButton()->isHidden()); QVERIFY(title.searchEdit()->isHidden());
        QVERIFY(title.findChild<QToolButton*>("TitleBarMaxButton")->isHidden()); QVERIFY(!title.doubleClickToToggleEnabled());
        title.setIcon(overrideIcon); QCOMPARE(title.icon().cacheKey(),overrideIcon.cacheKey());
        title.setProfile(CustomTitleBar::Profile::MainWindow); QVERIFY(title.doubleClickToToggleEnabled());
        QVERIFY(!title.settingsButton()->isHidden());
        title.attachToWindow(nullptr); title.resetTitle(); QVERIFY(!title.title().isEmpty());
        FramelessWidgetWindow main; FramelessDialog dialog;
        QCOMPARE(main.titleBar()->profile(),CustomTitleBar::Profile::MainWindow);
        QCOMPARE(dialog.titleBar()->profile(),CustomTitleBar::Profile::Dialog);
    }
    void titleBarLayoutAndInteraction()
    {
        QWidget window;
        auto* layout=new QVBoxLayout(&window); layout->setContentsMargins(0,0,0,0); layout->setSpacing(0);
        auto* title=new CustomTitleBar(&window); title->attachToWindow(&window); title->setTitle("水声数据管理中心");
        title->setSearchVisible(true); title->setSettingsVisible(true); title->setUserVisible(true);
        title->setNotificationsVisible(true); title->notificationButton()->setUnreadCount(8);
        title->setUserInfo("演示用户",QPixmap(),"只读分析员"); layout->addWidget(title); layout->addStretch();
        auto* task=new QAction("任务中心",&window); title->addTitleAction(task);
        window.resize(UiMetrics::size(&window,1100,240)); window.show(); QTest::qWait(15);
        QVERIFY(!title->searchEdit()->isHidden());
        auto* label=title->findChild<QLabel*>("TitleLabel"); QVERIFY(label);
        auto verifyNoOverlap=[&] {
            const auto children=title->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly);
            QList<QWidget*> visible;
            for(auto* child:children)if(!child->isWindow()&&!child->isHidden()&&child->width()>0) {
                QVERIFY2(title->rect().contains(child->geometry()),qPrintable(child->objectName())); visible.append(child);
            }
            for(int i=0;i<visible.size();++i)for(int j=i+1;j<visible.size();++j)
                QVERIFY2(!visible[i]->geometry().intersects(visible[j]->geometry()),qPrintable(visible[i]->objectName()+" intersects "+visible[j]->objectName()));
        };
        verifyNoOverlap();
        QSignalSpy settings(title,&CustomTitleBar::settingsRequested),users(title,&CustomTitleBar::userRequested);
        title->settingsButton()->click(); title->userButton()->click(); QCOMPARE(settings.count(),1); QCOMPARE(users.count(),1);
        QVERIFY(!title->isDraggableAt(title->settingsButton()->geometry().center()));
        QVERIFY(!title->isDraggableAt(title->searchEdit()->geometry().center()));
        QVERIFY(title->isDraggableAt(label->geometry().center()));
        const QString directory=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        for(auto alignment:{CustomTitleBar::TitleAlignment::Left,CustomTitleBar::TitleAlignment::Center}) {
            title->setTitleAlignment(alignment);
            for(int width:{1100,640,380,240}) {
                window.resize(UiMetrics::size(&window,width,240)); QApplication::processEvents(); verifyNoOverlap();
                if(alignment==CustomTitleBar::TitleAlignment::Center && width>=640)
                    QVERIFY(qAbs(label->geometry().center().x()-title->rect().center().x())<=1);
                if(!directory.isEmpty()) {
                    QDir().mkpath(directory);
                    QVERIFY(render(*title).save(QString("%1/TitleBar-%2-%3.png").arg(directory).arg(int(alignment)).arg(width)));
                }
            }
        }
        window.resize(UiMetrics::size(&window,640,240)); title->setTitleAlignment(CustomTitleBar::TitleAlignment::Left); QApplication::processEvents();
        auto* more=title->findChild<QToolButton*>("TitleBarMoreButton"); QVERIFY(more); QVERIFY(more->menu()->actions().contains(task));
        QSignalSpy taskTriggered(task,&QAction::triggered); task->trigger(); QCOMPARE(taskTriggered.count(),1);
        task->setVisible(false); QVERIFY(!more->menu()->actions().contains(task));
        task->setVisible(true); QVERIFY(more->menu()->actions().contains(task));
        delete task; QVERIFY(more->isHidden());
        QSignalSpy messages(title,&CustomTitleBar::notificationsRequested); title->notificationButton()->click(); QCOMPARE(messages.count(),1);
        window.resize(UiMetrics::size(&window,240,240)); QApplication::processEvents();
        QAction* overflowMessage=nullptr; for(auto* action:more->menu()->actions())if(action->text().contains("消息中心"))overflowMessage=action;
        QVERIFY(overflowMessage); QVERIFY(overflowMessage->text().contains("8")); overflowMessage->trigger(); QCOMPARE(messages.count(),2);
        title->notificationButton()->setEnabled(false); QVERIFY(!overflowMessage->isEnabled()); title->notificationButton()->setEnabled(true); QVERIFY(overflowMessage->isEnabled());
        title->setNotificationsVisible(false); for(auto* action:more->menu()->actions())QVERIFY(!action->text().contains("消息中心"));
        window.resize(UiMetrics::size(&window,640,240)); QApplication::processEvents();
        QFont large=title->font(); large.setPixelSize(28); title->setFont(large); QApplication::processEvents();
        QVERIFY(title->height()>=title->fontMetrics().height()+20); verifyNoOverlap();
        title->setLayoutDirection(Qt::RightToLeft); QApplication::processEvents(); verifyNoOverlap();
    }
    void titleBarLeftActionsAndCenteredIdentity()
    {
        QWidget window; auto* layout=new QVBoxLayout(&window); layout->setContentsMargins(0,0,0,0);
        auto* bar=new CustomTitleBar(&window); layout->addWidget(bar); layout->addStretch(); bar->attachToWindow(&window);
        bar->setTitle("水声数据管理中心"); bar->setTitleAlignment(CustomTitleBar::TitleAlignment::Center);
        bar->setIconPlacement(CustomTitleBar::IconPlacement::WithTitle);
        bar->setSearchVisible(true); bar->setSettingsVisible(true); bar->setUserVisible(true);
        bar->setUserInfo("分析员");
        auto* first=new QAction("算法启动",&window); first->setCheckable(true);
        auto* second=new QAction("采集配置",&window); auto* menu=new QMenu(&window); menu->addAction("本机"); second->setMenu(menu);
        auto* right=new QAction("任务",&window); bar->addTitleAction(right);
        bar->addTitleAction(first,CustomTitleBar::ActionPosition::Left);
        bar->addTitleAction(second,CustomTitleBar::ActionPosition::Left);
        bar->addTitleAction(first,CustomTitleBar::ActionPosition::Left);
        auto buttonFor=[&](QAction* action)->QToolButton* {
            for(auto* button:bar->findChildren<QToolButton*>("TitleBarCustomAction"))if(button->defaultAction()==action)return button;
            return nullptr;
        };
        QCOMPARE(bar->findChildren<QToolButton*>("TitleBarCustomAction").size(),3);
        auto* firstButton=buttonFor(first); auto* secondButton=buttonFor(second); QVERIFY(firstButton&&secondButton);
        auto* label=bar->findChild<QLabel*>("TitleLabel"); auto* icon=bar->findChild<QLabel*>("TitleIcon");
        auto* more=bar->findChild<QToolButton*>("TitleBarMoreButton");
        auto verifyLayout=[&] {
            QList<QWidget*> visible;
            for(auto* child:bar->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly))
                if(!child->isWindow()&&!child->isHidden()&&child->width()>0) {
                    QVERIFY2(bar->rect().contains(child->geometry()),qPrintable(child->objectName())); visible.append(child);
                }
            for(int i=0;i<visible.size();++i)for(int j=i+1;j<visible.size();++j)
                QVERIFY2(!visible[i]->geometry().intersects(visible[j]->geometry()),qPrintable(visible[i]->objectName()+" / "+visible[j]->objectName()));
        };
        window.resize(UiMetrics::size(&window,1400,240)); window.show(); QTest::qWait(10); verifyLayout();
        QVERIFY(firstButton->isVisible()&&secondButton->isVisible());
        QVERIFY(firstButton->geometry().right()<secondButton->x());
        QVERIFY(secondButton->geometry().right()<icon->x());
        QVERIFY(qAbs(icon->geometry().united(label->geometry()).center().x()-bar->rect().center().x())<=1);
        QVERIFY(!bar->isDraggableAt(firstButton->geometry().center()));
        QVERIFY(bar->isDraggableAt(icon->geometry().center()));
        QSignalSpy triggered(first,&QAction::triggered); QTest::mouseClick(firstButton,Qt::LeftButton);
        QCOMPARE(triggered.count(),1); QVERIFY(first->isChecked());
        firstButton->setFocus(); QTest::keyClick(firstButton,Qt::Key_Space);
        QCOMPARE(triggered.count(),2); QVERIFY(!first->isChecked()); QVERIFY(firstButton->hasFocus());
        first->setEnabled(false); QVERIFY(!firstButton->isEnabled()); first->setEnabled(true);
        for(int width:{1100,640,500,380,240,220}) {
            window.resize(UiMetrics::size(&window,width,240)); QApplication::processEvents(); verifyLayout();
            if(width>=640)QVERIFY(qAbs(icon->geometry().united(label->geometry()).center().x()-bar->rect().center().x())<=1);
        }
        QVERIFY(more->menu()->actions().contains(first)); QVERIFY(more->menu()->actions().contains(second));
        QCOMPARE(second->menu(),menu); QCOMPARE(more->menu()->actions().count(first),1);
        first->setVisible(false); QVERIFY(!more->menu()->actions().contains(first));
        first->setVisible(true); QVERIFY(more->menu()->actions().contains(first));
        // Removing or destroying a left action must leave the caller's other actions intact.
        QPointer<QAction> alive=second; bar->removeTitleAction(second); QVERIFY(alive); QVERIFY(!more->menu()->actions().contains(second));
        delete first; QVERIFY(!more->menu()->actions().contains(first));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
        bar->addTitleAction(second,CustomTitleBar::ActionPosition::Left);
        bar->setProfile(CustomTitleBar::Profile::Dialog); QVERIFY(buttonFor(second)->isHidden()); QVERIFY(more->isHidden());
        bar->setProfile(CustomTitleBar::Profile::MainWindow); window.resize(UiMetrics::size(&window,1400,240)); QApplication::processEvents();
        QVERIFY(buttonFor(second)->isVisible());
        bar->addTitleAction(second,CustomTitleBar::ActionPosition::Right); QVERIFY(buttonFor(second)->isHidden()); // centered compact mode
        bar->addTitleAction(second,CustomTitleBar::ActionPosition::Left); QVERIFY(buttonFor(second)->isVisible());
        QFont large=bar->font(); large.setPixelSize(28); bar->setFont(large);
        for(auto direction:{Qt::LeftToRight,Qt::RightToLeft})for(int width:{1100,640,220}) {
            bar->setLayoutDirection(direction); window.resize(UiMetrics::size(&window,width,240)); QApplication::processEvents(); verifyLayout();
            bar->setTitleVisible(false); verifyLayout(); bar->setTitleVisible(true);
            bar->setIconVisible(false); verifyLayout(); bar->setIconVisible(true);
        }
    }
    void titleBarTechnicalDecoration()
    {
        CustomTitleBar bar; bar.resize(1200,48); bar.setTitle("数据管理软件");
        bar.setTitleAlignment(CustomTitleBar::TitleAlignment::Center); bar.setIconPlacement(CustomTitleBar::IconPlacement::WithTitle);
        bar.show(); QApplication::processEvents();
        auto* label=bar.findChild<QLabel*>("TitleLabel"); const QRect geometry=label->geometry();
        const auto plain=render(bar); bar.setDecoration(CustomTitleBar::Decoration::Technical);
        const auto decorated=render(bar); QVERIFY(plain!=decorated); QCOMPARE(label->geometry(),geometry);
        QVERIFY(bar.isDraggableAt(label->geometry().center()));
        bar.setProfile(CustomTitleBar::Profile::Dialog); const auto dialog=render(bar);
        bar.setDecoration(CustomTitleBar::Decoration::Plain); QCOMPARE(render(bar),dialog);
    }
    void titleBarConfiguredBackground()
    {
        CustomTitleBar bar; bar.resize(1100,48); bar.show();
        auto* manager=StyleManagerAdapter::instance();
        for(const auto& theme:manager->themes()) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme()); QApplication::processEvents();
            const auto configured=manager->themeColor("titleBarBackgroundColor");
            const auto expected=configured.isValid()?configured:ThemeTokens::instance()->bg0();
            QCOMPARE(ThemeTokens::instance()->titleBarBackground(),expected);
            QCOMPARE(bar.palette().color(QPalette::Window),expected);
            const auto image=render(bar);
            if(ThemeTokens::instance()->titleBarGradientEnd()==expected)QCOMPARE(image.pixelColor(500,2),expected);
            else QVERIFY(image.pixelColor(500,2)!=image.pixelColor(1000,2));
            QVERIFY(contrastRatio(ThemeTokens::instance()->textPrimary(),ThemeTokens::instance()->titleBarGradientEnd())>=4.5);
        }
    }
    void titleBarMenusAndActionOwnership()
    {
        QWidget window; auto* layout=new QVBoxLayout(&window); layout->setContentsMargins(0,0,0,0);
        auto* title=new CustomTitleBar(&window); layout->addWidget(title); layout->addStretch(); title->attachToWindow(&window);
        title->setSettingsVisible(true); title->setUserVisible(true); window.resize(1100,240); window.show(); QTest::qWait(10);
        auto* settings=new QMenu(title); auto* preference=settings->addAction("Preferences"); title->settingsButton()->setMenu(settings);
        QCoreApplication::processEvents(); QSignalSpy selected(preference,&QAction::triggered);
        bool opened=false;
        QTimer::singleShot(20,&window,[&] {
            auto* menu=qobject_cast<QMenu*>(QApplication::activePopupWidget()); if(!menu)return;
            opened=true; menu->setActiveAction(preference); QTest::keyClick(menu,Qt::Key_Return);
        });
        QTest::mouseClick(title->settingsButton(),Qt::LeftButton); QTRY_VERIFY(opened); QCOMPARE(selected.count(),1);
        window.resize(240,240); QCoreApplication::processEvents();
        auto* more=title->findChild<QToolButton*>("TitleBarMoreButton"); QVERIFY(more);
        bool submenu=false;
        for(auto* action:more->menu()->actions())if(action->menu()==settings)submenu=true;
        QVERIFY(submenu); // settings remain reachable when the gear moves into overflow
        auto* external=new QAction("External action",&window); QPointer<QAction> alive=external;
        title->addTitleAction(external); title->addTitleAction(external);
        QCOMPARE(more->menu()->actions().count(external),1);
        title->removeTitleAction(external); QVERIFY(alive); QVERIFY(!more->menu()->actions().contains(external));
        title->setSearchVisible(true); title->setSearchShortcut(QKeySequence());
        QVERIFY(!title->findChild<QShortcut*>()->isEnabled());
        title->setSearchShortcut(QKeySequence("Ctrl+F")); QVERIFY(title->findChild<QShortcut*>()->isEnabled());
    }
    void titleBarThemeAndAvatarRendering()
    {
        FramelessWidgetWindow window; window.setContentWidget(new QLabel("Content"));
        auto* title=window.titleBar(); title->setTitle("项目 / 水声数据处理"); title->setSettingsVisible(true); title->setSearchVisible(true); title->setUserVisible(true);
        QPixmap avatar(100,70); avatar.fill(QColor("#568AB0"));
        { QPainter painter(&avatar); painter.setBrush(Qt::white); painter.drawEllipse(30,10,30,30); }
        title->setUserInfo("演示用户",avatar,"业务角色 / 数据分析");
        auto* menu=new QMenu(title); menu->addAction("Preferences"); title->settingsButton()->setMenu(menu);
        auto* userMenu=new QMenu(title); userMenu->addAction("Profile"); title->userButton()->setMenu(userMenu);
        auto* manager=StyleManagerAdapter::instance();
        title->setIconPlacement(CustomTitleBar::IconPlacement::WithTitle);
        title->addTitleAction(new QAction("算法启动",title),CustomTitleBar::ActionPosition::Left);
        const QString directory=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        for(const auto& theme:manager->themes()) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            for(auto alignment:{CustomTitleBar::TitleAlignment::Left,CustomTitleBar::TitleAlignment::Center}) {
                title->setTitleAlignment(alignment);
                for(int width:{1100,640}) {
                    window.resize(width,300); window.show(); QApplication::processEvents();
                    QVERIFY(!title->userButton()->icon().isNull());
                    if(!directory.isEmpty()) {
                        QDir().mkpath(directory);
                        QVERIFY(render(*title).save(QString("%1/TitleBar-%2-%3-%4.png").arg(directory,theme).arg(int(alignment)).arg(width)));
                    }
                }
            }
            FramelessDialog dialog; dialog.setTitle("录音详情"); dialog.titleBar()->setTitleAlignment(CustomTitleBar::TitleAlignment::Center);
            dialog.resize(440,260); dialog.show(); QApplication::processEvents();
            QVERIFY(dialog.titleBar()->findChild<QLabel*>("TitleIcon")->isHidden());
            if(!directory.isEmpty())QVERIFY(render(dialog).save(directory+"/TitleBar-Dialog-"+theme+".png"));
        }
    }
    void iconSurvivesManager()
    {
        QIcon original;
        {
            acss::QtAdvancedStylesheet manager;
            manager.setStylesDirPath(QStringLiteral(BASEWIDGETS_SOURCE_DIR "/assets/styles"));
            QVERIFY(manager.setCurrentStyle("themes")); QVERIFY(manager.setCurrentTheme("dark"));
            original = manager.loadThemeAwareSvgIcon(QStringLiteral(BASEWIDGETS_SOURCE_DIR "/assets/styles/themes/common/icons/user.svg"));
        }
        QIcon detached = original; detached.addPixmap(QPixmap(8,8)); // forces engine clone
        auto* runtime = StyleManagerAdapter::instance();
        QVERIFY(runtime->setCurrentTheme("light")); QVERIFY(runtime->updateTheme());
        QVERIFY(!original.pixmap(24,24).isNull());
        QVERIFY(runtime->setCurrentTheme("dark")); QVERIFY(runtime->updateTheme());
    }
    void navigationIdsAndSignals()
    {
        NavigationList list; list.addButton("First",4); list.addButton("Second",9);
        list.resize(200,160); list.show(); QTest::qWait(20);
        QSignalSpy clicks(&list,&NavigationList::buttonActivated);
        QTest::mouseClick(list.viewport(),Qt::LeftButton,Qt::NoModifier,list.visualItemRect(list.item(1)).center());
        QCOMPARE(clicks.count(),1); QCOMPARE(clicks.first().at(0).toInt(),9);
        list.setCurrentButton(4); QCOMPARE(clicks.count(),1);
        QTest::keyClick(&list,Qt::Key_Down); QCOMPARE(list.getCurrentButton(),9); QCOMPARE(clicks.count(),1);
        QTest::keyClick(&list,Qt::Key_Return);
        QCOMPARE(clicks.count(),2); QCOMPARE(clicks.last(),QVariantList({9,QString("Second"),1}));
        QTest::keyClick(&list,Qt::Key_Space); QCOMPARE(clicks.count(),3);
        list.item(0)->setFlags(list.item(0)->flags() & ~Qt::ItemIsEnabled);
        QTest::keyClick(&list,Qt::Key_Up); QCOMPARE(list.getCurrentButton(),9);
        delete list.takeItem(0); list.setCurrentButton(4); QCOMPARE(list.getCurrentButton(),-1);
        list.clear(); list.addButton("Fresh",4); list.setCurrentButton(4); QCOMPARE(list.getCurrentButton(),4);
    }
    void multiScreenTopology()
    {
        // Logical pixels: left monitor uses a negative origin; a third monitor sits above/right.
        const QVector<QRect> screens{QRect(0,0,1920,1040),QRect(-1280,0,1280,984),QRect(2560,-900,1600,900)};
        const QRect left(-1200,50,900,700);
        QCOMPARE(WindowPlacement::bestScreen(left,screens),1);
        QCOMPARE(WindowPlacement::fitToScreens(left,screens),left);
        const QRect gap(2100,100,500,600);
        const auto fitted=WindowPlacement::fitToScreens(gap,screens);
        QVERIFY(screens[WindowPlacement::bestScreen(fitted,screens)].contains(fitted));
        const QRect third(2800,-800,1200,700);
        QCOMPARE(WindowPlacement::bestScreen(third,screens),2);
        const auto disconnected=WindowPlacement::fitToScreens(third,{screens[0],screens[1]},0);
        QVERIFY(screens[0].contains(disconnected));
        QCOMPARE(WindowPlacement::fitToScreens(QRect(-4000,-3000,6000,4000),{screens[1]}),screens[1]);
        QCOMPARE(WindowPlacement::bestScreen(left,{}),-1);
        QCOMPARE(WindowPlacement::fitToScreens(left,{}),left);
    }
    void windowPlacementPersistence()
    {
        QWidget window; window.resize(360,260); window.move(30,40);
        auto* guard=WindowPlacement::watch(&window); QVERIFY(guard); QCOMPARE(WindowPlacement::watch(&window),guard);
        const auto saved=WindowPlacement::save(&window); QVERIFY(!saved.isEmpty());
        window.move(4000,4000); QVERIFY(WindowPlacement::restore(&window,saved));
        QCOMPARE(window.size(),QSize(360,260)); QVERIFY(WindowPlacement::screenFor(&window)->availableGeometry().contains(window.geometry()));
        const QRect before=window.geometry(); QVERIFY(!WindowPlacement::restore(&window,"bad json")); QCOMPARE(window.geometry(),before);
        auto object=QJsonDocument::fromJson(saved).object();
        object["screenName"]="disconnected-screen"; object["serial"]="missing";
        object["normal"]=QJsonArray{9999,-9999,900,700};
        QVERIFY(WindowPlacement::restore(&window,QJsonDocument(object).toJson()));
        QVERIFY(WindowPlacement::screenFor(&window)->availableGeometry().contains(window.geometry()));
        object["normal"]=QJsonArray{0,0,-10,10};
        QVERIFY(!WindowPlacement::restore(&window,QJsonDocument(object).toJson()));
        QCOMPARE(WindowPlacement::moveToScreen(&window,nullptr),WindowPlacement::MoveResult::InvalidTarget);
        QVERIFY(WindowPlacement::moveToScreen(&window,WindowPlacement::screenFor(&window))!=WindowPlacement::MoveResult::InvalidTarget);
        QVERIFY(!window.isVisible()); // moving an auxiliary window must not show it
        QWidget child(&window); QVERIFY(!WindowPlacement::watch(&child));
        window.setWindowState(Qt::WindowMaximized);
        const auto maximized=WindowPlacement::save(&window);
        window.setWindowState(Qt::WindowNoState); QVERIFY(WindowPlacement::restore(&window,maximized));
        QVERIFY(window.isMaximized());
    }
    void resizeClampsOppositeEdge()
    {
#ifdef Q_OS_LINUX
        FramelessWidgetWindow window; window.setContentWidget(new QLabel("Resize"));
        window.setMinimumSize(300,240); window.resize(600,400); window.move(30,30); window.show(); QTest::qWait(20);
        const QRect before = window.geometry();
        const QPoint edge(1,window.height()/2);
        QTest::mousePress(&window,Qt::LeftButton,Qt::NoModifier,edge);
        const QPoint global = window.mapToGlobal(edge)+QPoint(900,0);
        QMouseEvent move(QEvent::MouseMove,window.mapFromGlobal(global),global,Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(&window,&move);
        QTest::mouseRelease(&window,Qt::LeftButton);
        QCOMPARE(window.width(),300); QCOMPARE(window.geometry().right(),before.right());
#endif
    }
    void buttonHierarchyAndCaptionStates()
    {
        auto* style=qApp->style();
        auto paintPanel = [style](QStyleOptionButton& option,PushButton& button) {
            QImage image(option.rect.size(),QImage::Format_ARGB32_Premultiplied);
            image.fill(option.palette.color(QPalette::Window));
            QPainter p(&image); style->drawPrimitive(QStyle::PE_PanelButtonCommand,&option,&p,&button);
            return image;
        };
        PushButton button;
        QStyleOptionButton option;
        option.rect=QRect(0,0,100,36); option.palette=qApp->palette(); option.state=QStyle::State_Enabled;
        const QImage normal=paintPanel(option,button);
        // The center of a straight edge equals the fill: ordinary buttons have no outline.
        QCOMPARE(normal.pixelColor(1,18),normal.pixelColor(50,18));
        button.setAppearance(ButtonAppearance::Outline);
        QCOMPARE(button.appearance(),ButtonAppearance::Outline);
        QVERIFY(paintPanel(option,button).pixelColor(0,18)!=normal.pixelColor(0,18));
        button.setAppearance(ButtonAppearance::Neutral);
        option.state|=QStyle::State_HasFocus;
        QCOMPARE(paintPanel(option,button),normal); // mouse focus alone adds no persistent outline
        option.state|=QStyle::State_KeyboardFocusChange;
        QVERIFY(paintPanel(option,button)!=normal); // keyboard users retain a visible focus cue
        option.state=QStyle::State_Enabled;
        button.setAppearance(ButtonAppearance::Primary);
        const QImage primary=paintPanel(option,button);
        QVERIFY(primary.pixelColor(50,18)!=normal.pixelColor(50,18));
        button.setAppearance(ButtonAppearance::Neutral); option.state|=QStyle::State_On;
        QVERIFY(paintPanel(option,button)!=primary); // selected state is not the same as a primary action
        option.state=QStyle::State_Enabled;
        button.setAppearance(ButtonAppearance::Subtle);
        QCOMPARE(paintPanel(option,button).pixelColor(50,18),option.palette.color(QPalette::Window));
        button.setAppearance(ButtonAppearance::Danger);
        QVERIFY(paintPanel(option,button).pixelColor(50,18).red()>paintPanel(option,button).pixelColor(50,18).blue());

        ToolButton close;
        close.setProperty("bwWindowControl","close"); close.setAppearance(ButtonAppearance::Danger);
        QStyleOptionToolButton caption; caption.rect=QRect(0,0,46,40); caption.palette=qApp->palette();
        auto paintCaption = [&] {
            QImage image(caption.rect.size(),QImage::Format_ARGB32_Premultiplied);
            image.fill(caption.palette.color(QPalette::Window));
            QPainter p(&image); style->drawComplexControl(QStyle::CC_ToolButton,&caption,&p,&close); return image;
        };
        caption.state=QStyle::State_Enabled;
        const QString captureDir=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        if (!captureDir.isEmpty()) { QDir().mkpath(captureDir); QVERIFY(paintCaption().save(captureDir+"/close-normal.png")); }
        QCOMPARE(paintCaption().pixelColor(4,4),caption.palette.color(QPalette::Window));
        caption.state|=QStyle::State_MouseOver;
        if (!captureDir.isEmpty()) QVERIFY(paintCaption().save(captureDir+"/close-hover.png"));
        const QColor hover=paintCaption().pixelColor(4,4);
        QVERIFY(hover.red()>hover.green()*2);
        caption.state|=QStyle::State_Sunken;
        if (!captureDir.isEmpty()) QVERIFY(paintCaption().save(captureDir+"/close-pressed.png"));
        QVERIFY(paintCaption().pixelColor(4,4).lightness()<hover.lightness());
        caption.state=QStyle::State_None;
        QCOMPARE(paintCaption().pixelColor(4,4),caption.palette.color(QPalette::Window));
    }
    void embeddedThemesNeedNoWrites()
    {
        auto* manager=StyleManagerAdapter::instance();
        QCOMPARE(manager->stylesDirPath(),QString(":/styles"));
        QTemporaryDir empty;
        manager->setOutputDirPath(empty.path());
        for (const QString theme : {QString("light"),QString("dark")}) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            QVERIFY(!QIcon("bwicon:buttons/hx_custom_close.svg").pixmap(18,18).isNull());
        }
        QDirIterator files(empty.path(),QDir::Files,QDirIterator::Subdirectories);
        QVERIFY(!files.hasNext()); // all variants came from the build, not runtime regeneration
        manager->setOutputDirPath(output.path());
    }
    void toolMenuGeometryAndRendering()
    {
        QWidget gallery;
        QGridLayout layout(&gallery);
        int row=0;
        for (bool rtl : {false,true}) {
            for (auto mode : {QToolButton::InstantPopup,QToolButton::MenuButtonPopup,QToolButton::DelayedPopup}) {
                auto* tool=new TestToolButton;
                tool->setText(QStringLiteral("更多选项")); tool->setToolButtonStyle(Qt::ToolButtonTextOnly);
                QFont font=tool->font(); font.setPointSize(18); tool->setFont(font);
                tool->setLayoutDirection(rtl ? Qt::RightToLeft : Qt::LeftToRight);
                auto* menu=new QMenu(tool); menu->addAction("Action"); tool->setMenu(menu); tool->setPopupMode(mode);
                layout.addWidget(new QLabel(QString("RTL %1 / mode %2").arg(rtl).arg(mode)),row,0);
                layout.addWidget(tool,row++,1);
                tool->resize(tool->sizeHint());
                QVERIFY(tool->width()>tool->fontMetrics().horizontalAdvance(tool->text())+20);
                const auto option=tool->option();
                if (mode==QToolButton::MenuButtonPopup) {
                    const QRect main=tool->style()->subControlRect(QStyle::CC_ToolButton,&option,QStyle::SC_ToolButton,tool);
                    const QRect arrow=tool->style()->subControlRect(QStyle::CC_ToolButton,&option,QStyle::SC_ToolButtonMenu,tool);
                    QVERIFY(!main.intersects(arrow)); QVERIFY(arrow.width()>=20);
                    QCOMPARE(arrow.center().y(),main.center().y());
                    QCOMPARE(arrow.center().x()<main.center().x(),rtl);
                    QCOMPARE(tool->style()->hitTestComplexControl(QStyle::CC_ToolButton,&option,arrow.center(),tool),QStyle::SC_ToolButtonMenu);
                }
            }
        }
        gallery.show(); QTest::qWait(20);
        const QString capture=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        if (!capture.isEmpty()) { QDir().mkpath(capture); QVERIFY(gallery.grab().save(capture+"/tool-menu-layout.png")); }
    }
    void renderGallery()
    {
        const QString capture = qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        QWidget gallery; gallery.setWindowTitle("Native painter controls");
        QGridLayout layout(&gallery);
        PushButton normal("&Apply"), checked("Selected"), disabled("Disabled");
        checked.setCheckable(true); checked.setChecked(true); disabled.setEnabled(false);
        layout.addWidget(&normal,0,0); layout.addWidget(&checked,0,1); layout.addWidget(&disabled,0,2);
        PushButton primary("Primary"), subtle("Subtle"), danger("Danger");
        primary.setAppearance(ButtonAppearance::Primary); subtle.setAppearance(ButtonAppearance::Subtle);
        danger.setAppearance(ButtonAppearance::Danger);
        layout.addWidget(&primary,6,0); layout.addWidget(&subtle,6,1); layout.addWidget(&danger,6,2);
        CheckBox check("Checked"), partial("Partial"); check.setChecked(true); partial.setCheckState(Qt::PartiallyChecked);
        RadioButton radio("Selected radio"); radio.setChecked(true);
        layout.addWidget(&check,1,0); layout.addWidget(&partial,1,1); layout.addWidget(&radio,1,2);
        Slider slider(Qt::Horizontal); slider.setValue(50); slider.setTickPosition(QSlider::TicksBelow);
        layout.addWidget(&slider,2,0,1,3);
        QLineEdit line("Editable text"); QComboBox combo; combo.addItems({"Choice one","Choice two"}); QSpinBox spin; spin.setValue(42);
        layout.addWidget(&line,3,0); layout.addWidget(&combo,3,1); layout.addWidget(&spin,3,2);
        QToolButton tool; tool.setText("Tool button"); QMenu menu; menu.addAction("Action"); tool.setMenu(&menu); tool.setPopupMode(QToolButton::MenuButtonPopup);
        ProgressBar progress; progress.setValue(42);
        layout.addWidget(&tool,4,0); layout.addWidget(&progress,4,1,1,2);
        QTabWidget tabs; QWidget page; QVBoxLayout pageLayout(&page);
        QGroupBox group("Checkable group"); group.setCheckable(true); QVBoxLayout groupLayout(&group); QLabel label("Palette + QPainter, no QSS"); groupLayout.addWidget(&label);
        pageLayout.addWidget(&group);
        QTextEdit edit("Text editing, selection, cursor and scrolling stay with Qt."); pageLayout.addWidget(&edit);
        QTreeWidget tree; tree.setHeaderLabels({"Name","Value"});
        for(int i=0;i<12;++i) new QTreeWidgetItem(&tree,{QString("Row %1").arg(i),QString::number(i)});
        pageLayout.addWidget(&tree); tabs.addTab(&page,"Controls"); tabs.addTab(new QWidget,"Second tab");
        layout.addWidget(&tabs,5,0,1,3);
        gallery.resize(700,620); gallery.show();
        for (const QString theme : {QString("dark"),QString("light")}) {
            auto* mgr = StyleManagerAdapter::instance(); QVERIFY(mgr->setCurrentTheme(theme)); QVERIFY(mgr->updateTheme());
            QTest::qWait(30); const QImage image = render(gallery); QVERIFY(!image.isNull());
            if (!capture.isEmpty()) { QDir().mkpath(capture); QVERIFY(gallery.grab().save(capture+"/native-"+theme+".png")); }
            QVERIFY(qApp->styleSheet().isEmpty());
        }
    }
};
int runCoreTests() { CoreTests checks; char name[]="basewidgets.Core"; char* args[]={name,nullptr}; return QTest::qExec(&checks,1,args); }
#include "TestCore.moc"

#include <QHelpEvent>
#include <QToolTip>
#include "../support/TestSupport.h"

class ChartsTests : public QObject {
    Q_OBJECT
    QTemporaryDir output;
private slots:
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
    void waveformCapacityGapsAndCursors()
    {
        AcousticWaveformPlot plot; QVERIFY(plot.configure(8,16)); const int channel=plot.addChannel("CH1"); QCOMPARE(channel,0);
        QVector<double> block(8,.25);
        QVERIFY(plot.appendSamples(channel,0,block)); QVERIFY(plot.appendSamples(channel,1,block)); QCOMPARE(plot.storedPointCount(channel),16);
        QVERIFY(!plot.appendSamples(channel,1,block)); QCOMPARE(plot.storedPointCount(channel),16);
        QVERIFY(plot.appendSamples(channel,3,block)); QVERIFY(plot.storedPointCount(channel)<=16);
        bool hasGap=false; for(auto it=plot.graph(0)->data()->constBegin();it!=plot.graph(0)->data()->constEnd();++it) if(std::isnan(it->value)) hasGap=true;
        QVERIFY(hasGap); QVERIFY(!plot.appendSamples(channel,4,{std::numeric_limits<double>::infinity()}));
        plot.setFollowLatest(false); const auto range=plot.xAxis->range(); QVERIFY(plot.appendSamples(channel,4,block));
        QCOMPARE(plot.xAxis->range().upper,range.upper);
        QSignalSpy cursors(&plot,&AcousticWaveformPlot::cursorsChanged); QVERIFY(plot.setCursors(1.25,1.5));
        QCOMPARE(plot.cursorDeltaSeconds(),.25); QCOMPARE(cursors.count(),1);
        QVERIFY(plot.fitAmplitude()); plot.clearSamples(); QCOMPARE(plot.storedPointCount(0),0);
        QVERIFY(!plot.fitAmplitude()); QVERIFY(!plot.configure(0,16));
    }
    void pixelSamplingPreservesPeaksGapsAndRawData()
    {
        StyledPlot plot; plot.resize(640,300); plot.show();
        auto* graph=qobject_cast<SampledGraph*>(plot.addGraph()); QVERIFY(graph);
        QVector<double> keys(65536),values(65536,0.);
        for(int i=0;i<keys.size();++i)keys[i]=i;
        values[21001]=11.; values[21002]=-13.; values[40000]=std::numeric_limits<double>::quiet_NaN();
        graph->setData(keys,values,true); plot.setViewRanges(QCPRange(0,65535),QCPRange(-15,15)); plot.replot(QCustomPlot::rpImmediateRefresh);
        const auto raw=graph->data(); const auto samples=graph->displaySamples();
        QVERIFY(samples.size()<=9*(qMin(plot.axisRect()->width(),4096)+2)); QVERIFY(samples.size()<keys.size()/4);
        bool peak=false,trough=false,gap=false; double previous=-1;
        for(const auto& sample:samples) { QVERIFY(sample.key>=previous); previous=sample.key; peak|=sample.value==11.; trough|=sample.value==-13.; gap|=std::isnan(sample.value); }
        QVERIFY(peak&&trough&&gap); QCOMPARE(raw->size(),65536); QCOMPARE(raw->at(21001)->value,11.); QVERIFY(std::isnan(raw->at(40000)->value));
        plot.setViewRanges(QCPRange(20999,21004),QCPRange(-15,15)); plot.replot(QCustomPlot::rpImmediateRefresh);
        auto detail=graph->displaySamples(); QVERIFY(detail.size()>=6); QVERIFY(detail.size()<10);
        plot.xAxis->setRangeReversed(true); QCOMPARE(graph->displaySamples().size(),detail.size());
        plot.xAxis->setScaleType(QCPAxis::stLogarithmic); plot.xAxis->setTicker(QSharedPointer<QCPAxisTickerLog>::create());
        plot.xAxis->setRange(1,65535); plot.replot(QCustomPlot::rpImmediateRefresh);
        QVERIFY(graph->displaySamples().size()<=9*(plot.axisRect()->width()+2)); QCOMPARE(raw->size(),65536);
        // Many alternating missing values must stay bounded and never bridge gaps.
        for(int i=0;i<values.size();++i)values[i]=i%2?std::numeric_limits<double>::quiet_NaN():1.;
        graph->setData(keys,values,true); const auto gaps=graph->displaySamples();
        QVERIFY(gaps.size()<=9*(plot.axisRect()->width()+2));
        for(int i=1;i<gaps.size();++i)QVERIFY(!std::isfinite(gaps[i].value)||!std::isfinite(gaps[i-1].value));
    }
    void chartExportUsesThemedSaveAndFinalSuffix()
    {
        QTemporaryDir dir; QVERIFY(dir.isValid());
        StyledPlot plot; plot.resize(640,320); plot.show();
        QScopedPointer<QMenu> menu(plot.createContextMenu({}));
        auto* save=menu->findChild<QAction*>("plot.exportPng"); QVERIFY(save);
        for (const auto& name:QStringList{"中文图", "Signal.PNG"}) {
            const QString path=dir.filePath(name);
            QTimer::singleShot(40,&plot,[path] {
                auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!dialog) return;
                auto* edit=dialog->findChild<QLineEdit*>("FilePickerName");
                if (!edit) { dialog->reject(); return; }
                edit->setText(path);
                dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
            });
            save->trigger();
            QImage image(name.endsWith(".PNG") ? path : path+".png");
            QVERIFY(!image.isNull()); QCOMPARE(image.size(),plot.size());
        }
    }
    void chartExportRetriesAfterDirectoryDisappears()
    {
        QTemporaryDir dir; QVERIFY(dir.isValid());
        const QString target=dir.filePath("gone"); QVERIFY(QDir().mkdir(target));
        StyledPlot plot; plot.resize(640,320); plot.show();
        QScopedPointer<QMenu> menu(plot.createContextMenu({}));
        auto* save=menu->findChild<QAction*>("plot.exportPng"); QVERIFY(save);
        int prompts=0, pickers=0; bool explained=false, removed=false;
        QTimer drive;
        connect(&drive,&QTimer::timeout,&plot,[&] {
            auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!dialog) return;
            if (auto* edit=dialog->findChild<QLineEdit*>("FilePickerName")) {
                if (++pickers>2) { dialog->reject(); return; }
                if (pickers==1) connect(dialog,&QDialog::accepted,&plot,[&]{ removed=QDir().rmdir(target); });
                edit->setText(pickers==1 ? target+"/bad" : dir.filePath("retry"));
                dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
            } else if (auto* message=dialog->findChild<QScrollArea*>("DialogMessageScroll")) {
                explained=message->accessibleName().contains("bad.png") && message->accessibleName().contains("目录");
                if (++prompts==1) dialog->accept(); else dialog->reject();
            } else dialog->reject();
        });
        drive.start(60); save->trigger(); drive.stop();
        QVERIFY(removed); QCOMPARE(prompts,1); QVERIFY(explained); QCOMPARE(pickers,2);
        QVERIFY(!QImage(dir.filePath("retry.png")).isNull());
        QPointer<StyledPlot> closing=new StyledPlot;
        QScopedPointer<QMenu> detached(closing->createContextMenu({},&plot));
        QTimer::singleShot(40,closing.data(),&QObject::deleteLater);
        detached->findChild<QAction*>("plot.exportPng")->trigger(); QVERIFY(!closing);
    }
    void menuExtensionCanClosePlotOrMenu()
    {
        struct CancelMenu : StyledPlot {
            void extendContextMenu(QMenu* menu,const QPointF&) override { delete menu; }
        } cancel;
        QSignalSpy prepared(&cancel,&StyledPlot::prepareContextMenu);
        QVERIFY(!cancel.createContextMenu({})); QCOMPARE(prepared.count(),0);
        cancel.customContextMenuRequested({}); QCOMPARE(prepared.count(),0);
        StyledPlot plot;
        connect(&plot,&StyledPlot::prepareContextMenu,&plot,[](QMenu* menu){ delete menu; });
        QVERIFY(!plot.createContextMenu({}));
        QWidget host;
        QPointer<StyledPlot> closing=new StyledPlot(&host);
        connect(closing.data(),&StyledPlot::prepareContextMenu,&host,[&closing]{ delete closing.data(); });
        QVERIFY(!closing->createContextMenu({},&host));
        QVERIFY(!closing); QVERIFY(!host.findChild<QMenu*>());
    }
    void plotRefreshRequestsAreCoalesced()
    {
        StyledPlot plot; plot.resize(600,300); plot.show(); QTest::qWait(60); plot.replot(QCustomPlot::rpImmediateRefresh);
        QVERIFY(plot.setMaximumFrameRate(10)); QVERIFY(!plot.setMaximumFrameRate(0)); QVERIFY(!plot.setMaximumFrameRate(121));
        QCOMPARE(plot.maximumFrameRate(),10); QSignalSpy frames(&plot,&QCustomPlot::afterReplot);
        for(int i=0;i<200;++i)plot.replot();
        QTest::qWait(20); QCOMPARE(frames.count(),0); QTest::qWait(130); QCOMPARE(frames.count(),1);
        const QPointF point=plot.axisRect()->rect().center();
        for(int i=0;i<50;++i) {
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
            QWheelEvent wheel(point,plot.mapToGlobal(point.toPoint()),QPoint(),QPoint(0,i%2?120:-120),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
#else
            QWheelEvent wheel(point,plot.mapToGlobal(point.toPoint()),QPoint(),QPoint(0,i%2?120:-120),0,Qt::Vertical,Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,Qt::MouseEventNotSynthesized,false);
#endif
            QApplication::sendEvent(&plot,&wheel);
        }
        QCOMPARE(frames.count(),1); QTest::qWait(130); QCOMPARE(frames.count(),2);
        plot.replot(QCustomPlot::rpImmediateRefresh); QCOMPARE(frames.count(),3);
        // The base queues dragging through SLOT(replot()); derived scheduling must
        // consume it once, rather than leaving mReplotQueued stuck or looping.
        QCustomPlot* base=&plot; base->replot(QCustomPlot::rpQueuedReplot); QTest::qWait(140); QCOMPARE(frames.count(),4);
        base->replot(QCustomPlot::rpQueuedReplot); QTest::qWait(140); QCOMPARE(frames.count(),5);
    }
    void clippedPlotsCatchUpOnExposureAndExport()
    {
        QScrollArea area;
        auto* page=new QWidget;
        page->resize(650,850);
        auto* plot=new BearingHistoryPlot(page);
        plot->setGeometry(0,520,600,300);
        QVERIFY(plot->configure(0,360,3,4,.125));
        area.setWidget(page); area.resize(700,400); area.show();
        QTest::qWait(80);
        QVERIFY(plot->isVisible());
        QVERIFY(plot->visibleRegion().isEmpty());
        QSignalSpy frames(plot,&QCustomPlot::afterReplot);
        QVERIFY(plot->appendFrame(0,{-20,-21,-22}));
        QTest::qWait(80);
        QVERIFY(plot->appendFrame(.25,{-30,-31,-32}));
        QTest::qWait(80);
        QCOMPARE(frames.count(),0);
        QCOMPARE(plot->storedFrameCount(),2);
        QVERIFY(std::isnan(plot->levelAt(1,2)));
        QCOMPARE(plot->levelAt(1,3),-31.);

        // Scrolling back must not require another incoming sample.
        area.verticalScrollBar()->setValue(area.verticalScrollBar()->maximum());
        QTRY_COMPARE(frames.count(),1);
        QCOMPARE(plot->colorMap()->data()->cell(1,3),-31.);
        area.verticalScrollBar()->setValue(0);
        QVERIFY(plot->appendFrame(.375,{-40,-41,-42}));
        QTest::qWait(80);
        QCOMPARE(frames.count(),1);
        QVERIFY(plot->saveSnapshot(output.filePath("clipped.png")));
        QCOMPARE(plot->colorMap()->data()->cell(1,3),-41.);

        // A parent change also exposes the most recent frame.
        QVERIFY(plot->appendFrame(.5,{-50,-51,-52}));
        QTest::qWait(80);
        QWidget host;
        host.resize(650,350);
        plot->setParent(&host); plot->move(0,0); plot->show(); host.show();
        QTRY_COMPARE(plot->colorMap()->data()->cell(1,3),-51.);
    }
    void heatmapDisplaySamplingPreservesSource()
    {
        BearingHistoryPlot plot; plot.resize(640,300); plot.show();
        QVERIFY(plot.configure(0,360,8192,128,1)); QVector<double> values(8192,-80.); values[4097]=-3.;
        for(int row=0;row<128;++row)QVERIFY(plot.appendFrame(row,values));
        plot.replot(QCustomPlot::rpImmediateRefresh);
        QVERIFY(plot.displayGridSize().width()<=1024); QVERIFY(plot.displayGridSize().height()<=512);
        QVERIFY(plot.displayGridSize().width()<plot.binCount()); QCOMPARE(plot.levelAt(4097,127),-3.);
        double peak=-100.; auto* data=plot.colorMap()->data();
        for(int x=0;x<data->keySize();++x)peak=qMax(peak,data->cell(x,data->valueSize()-1));
        QCOMPARE(peak,-3.);
        plot.notifyUserNavigation();
        QVERIFY(plot.setViewRanges(QCPRange(plot.coordinateAt(4090),plot.coordinateAt(4105)),QCPRange(120,127)));
        plot.replot(QCustomPlot::rpImmediateRefresh); QVERIFY(plot.displayGridSize().width()<32); QCOMPARE(plot.levelAt(4097,127),-3.);
        plot.setViewRanges(QCPRange(1000,1100),QCPRange(1000,1100)); plot.replot(QCustomPlot::rpImmediateRefresh); QVERIFY(!plot.colorMap()->visible());
        plot.resetView(); plot.replot(QCustomPlot::rpImmediateRefresh); QVERIFY(plot.colorMap()->visible()); QCOMPARE(plot.storedFrameCount(),128);
    }
    void spectrumHoldAndBandPower()
    {
        QVector<double> samples(1024); for(int i=0;i<1024;++i) samples[i]=.5*std::sin(2*std::acos(-1.)*64*i/1024);
        AcousticSpectrumFrame frame; QVERIFY(AcousticAnalysis::spectrum(samples,1024,&frame));
        AcousticSpectrumPlot plot; QVERIFY(plot.setFrame(frame)); QCOMPARE(plot.peakFrequencyHz(),64.);
        plot.setPeakHoldEnabled(true); const double high=plot.peakHoldLevels()[64];
        for(auto& value:samples) value*=.5; QVERIFY(AcousticAnalysis::spectrum(samples,1024,&frame)); QVERIFY(plot.setFrame(frame));
        QCOMPARE(plot.peakHoldLevels()[64],high); QVERIFY(frame.levelsDb[64]<high);
        plot.resetPeakHold(); QCOMPARE(plot.peakHoldLevels()[64],frame.levelsDb[64]);
        QVERIFY(plot.setLogFrequency(true)); QVERIFY(plot.xAxis->range().lower>0); QVERIFY(!plot.setFrequencyRange(0,100));
        QVERIFY(plot.setLogFrequency(false)); QVERIFY(plot.setFrequencyRange(0,512));
        QVERIFY(std::abs(plot.bandPowerDb(0,512)-10*std::log10(.03125))<1e-9);
        frame.scaling=SpectrumScaling::Power; QVERIFY(plot.setFrame(frame)); QVERIFY(std::isnan(plot.bandPowerDb(0,512)));
    }
    void spectrogramRingAndGaps()
    {
        AcousticSpectrumFrame frame; QVERIFY(AcousticAnalysis::spectrum(QVector<double>(16,.25),16,&frame));
        AcousticSpectrogramPlot plot; QVERIFY(plot.configure(frame,4,.5));
        QVERIFY(plot.appendFrame(1,frame)); QVERIFY(plot.appendFrame(1.5,frame)); QVERIFY(plot.appendFrame(2.5,frame));
        QCOMPARE(plot.storedFrameCount(),3); QCOMPARE(plot.timeAt(0),1.); QCOMPARE(plot.timeAt(3),2.5);
        QVERIFY(std::isnan(plot.levelAt(0,2))); QCOMPARE(plot.levelAt(0,3),frame.levelsDb[0]);
        plot.replot(QCustomPlot::rpImmediateRefresh);
        QCOMPARE(plot.colorMap()->data()->alpha(0,2),static_cast<unsigned char>(0));
        QCOMPARE(plot.colorMap()->data()->alpha(0,3),static_cast<unsigned char>(255));
        QVERIFY(!plot.appendFrame(2.5,frame)); QVERIFY(!plot.appendFrame(2.7,frame));
        AcousticSpectrumFrame other=frame; other.unit=AcousticUnit::MicroPascal; QVERIFY(!plot.appendFrame(3,other));
        QVERIFY(plot.appendFrame(20,frame)); QCOMPARE(plot.storedFrameCount(),1); QVERIFY(std::isnan(plot.levelAt(0,0)));
        QVERIFY(plot.setLevelRange(-100,-10)); plot.replot(QCustomPlot::rpImmediateRefresh);
        QCOMPARE(plot.colorMap()->dataRange().lower,-100.); QCOMPARE(plot.levelAt(0,3),frame.levelsDb[0]);
        plot.clearHistory(); QCOMPARE(plot.storedFrameCount(),0); QVERIFY(std::isnan(plot.timeAt(0)));
    }
    void recordingTimelineValidationAndSelection()
    {
        RecordingTimelinePlot plot;
        QVector<RecordingInterval> records{{"a","CH1","one.wav",0,10,RecordingState::Ready},{"b","CH2","two.wav",5,15,RecordingState::Flagged}};
        QVERIFY(plot.setRecords(records)); QVERIFY(plot.selectRecord("b")); QCOMPARE(plot.selectedRecordId(),QString("b"));
        auto invalid=records; invalid[1].id="a"; QVERIFY(!plot.setRecords(invalid)); QCOMPARE(plot.records().size(),2);
        plot.resize(700,300); plot.show(); plot.replot(QCustomPlot::rpImmediateRefresh);
        QSignalSpy selected(&plot,&RecordingTimelinePlot::recordSelected);
        QTest::mouseClick(&plot,Qt::LeftButton,Qt::NoModifier,QPoint(qRound(plot.xAxis->coordToPixel(7)),qRound(plot.yAxis->coordToPixel(1))));
        QCOMPARE(selected.count(),1); QCOMPARE(selected.first().first().toString(),QString("a"));
        plot.setUtcTimeAxis(true); QVERIFY(plot.xAxis->label().contains("UTC"));
        QVERIFY(plot.setRecords({})); QCOMPARE(plot.itemCount(),0); QVERIFY(plot.selectedRecordId().isEmpty());
    }
    void recordingTimelineRefreshesSelectedSnapshotAndHover()
    {
        RecordingTimelinePlot plot;
        QVERIFY(plot.setRecords({{"x","A","Old",0,3}}));
        QVERIFY(plot.selectRecord("x"));
        QSignalSpy selected(&plot,&RecordingTimelinePlot::recordSelected);
        QVERIFY(plot.setRecords({{"x","B","New",0,6},{"y","B","",2,4}}));
        QCOMPARE(plot.selectedRecordId(),QString("x"));
        QVERIFY(plot.toolTip().contains("New\nB\n6.000"));
        QCOMPARE(plot.accessibleDescription(),plot.toolTip());
        QCOMPARE(selected.count(),0);
        plot.resize(660,300); plot.show(); plot.replot(QCustomPlot::rpImmediateRefresh);
        const auto point=[&](double x,double y) {
            return QPoint(qRound(plot.xAxis->coordToPixel(x)),qRound(plot.yAxis->coordToPixel(y)));
        };
        const QPoint overlap=point(3,1);
        QHelpEvent hover(QEvent::ToolTip,overlap,plot.mapToGlobal(overlap));
        QApplication::sendEvent(&plot,&hover);
        QVERIFY(QToolTip::text().contains("y"));
        QTest::mouseClick(&plot,Qt::LeftButton,Qt::NoModifier,overlap);
        QCOMPARE(selected.count(),1);
        QCOMPARE(selected.first().first().toString(),QString("y"));
        QVERIFY(plot.setRecords({{"x","B","New",0,6}}));
        QVERIFY(plot.selectedRecordId().isEmpty());
        QVERIFY(plot.accessibleDescription().isEmpty());
        QCOMPARE(selected.count(),1);
        QToolTip::hideText();
    }
    void livePlotsOnlyPauseForEffectiveNavigation()
    {
        RateHistoryPlot rate;
        QVERIFY(rate.configure(16,10,"MiB/s",2)); rate.addSeries("rx");
        QVERIFY(rate.appendValues(10,{1})); QVERIFY(rate.appendValues(11,{2}));
        AcousticWaveformPlot wave; QVERIFY(wave.configure(4,32));
        QCOMPARE(wave.addChannel("wave"),0); QVERIFY(wave.appendSamples(0,10,{1,2,3,4}));
        BearingHistoryPlot heatmap; QVERIFY(heatmap.configure(-90,90,3,4,1));
        QVERIFY(heatmap.appendFrame(10,{-50,-20,-5})); QVERIFY(heatmap.appendFrame(11,{-50,-20,-5}));
        for(auto* plot:{static_cast<StyledPlot*>(&rate),static_cast<StyledPlot*>(&wave),static_cast<StyledPlot*>(&heatmap)}) {
            plot->resize(680,360); plot->show(); plot->activateWindow(); plot->setFocus();
            plot->replot(QCustomPlot::rpImmediateRefresh); QApplication::processEvents();
            const QPoint start=plot->axisRect()->rect().center()-QPoint(40,30);
            const QPoint finish=start+QPoint(80,60);
            QSignalSpy navigation(plot,&StyledPlot::userNavigationStarted);
            auto* window=plot->windowHandle();
            QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,start);
            QCOMPARE(navigation.count(),0);
            QTest::mousePress(window,Qt::LeftButton,Qt::ShiftModifier,start);
            QTest::mouseMove(window,finish);
            QTest::keyClick(plot,Qt::Key_Escape);
            QTest::mouseRelease(window,Qt::LeftButton,Qt::ShiftModifier,finish);
            QCOMPARE(navigation.count(),0);
            plot->setInteractionMode(StyledPlot::InteractionMode::RectangleSelect);
            QTest::mousePress(window,Qt::LeftButton,Qt::NoModifier,start);
            QTest::mouseMove(window,finish);
            QTest::mouseRelease(window,Qt::LeftButton,Qt::NoModifier,finish);
            QCOMPARE(navigation.count(),0);
            plot->setInteractionMode(StyledPlot::InteractionMode::Pan);
            QTest::mousePress(window,Qt::LeftButton,Qt::ShiftModifier,start);
            QTest::mouseMove(window,start+QPoint(2,2));
            QTest::mouseRelease(window,Qt::LeftButton,Qt::ShiftModifier,start+QPoint(2,2));
            QCOMPARE(navigation.count(),0);
        }
        QVERIFY(rate.followsLatest()); QVERIFY(wave.followsLatest());
        QVERIFY(rate.appendValues(12,{3})); QCOMPARE(rate.xAxis->range().upper,12.);
        QVERIFY(wave.appendSamples(0,11,{3,4,5,6})); QCOMPARE(wave.xAxis->range().upper,11.75);
        QVERIFY(heatmap.appendFrame(12,{-50,-20,-5})); QCOMPARE(heatmap.yAxis->range().upper,12.5);
        for(auto* plot:{static_cast<StyledPlot*>(&rate),static_cast<StyledPlot*>(&wave),static_cast<StyledPlot*>(&heatmap)}) {
            plot->replot(QCustomPlot::rpImmediateRefresh);
            const QPoint start=plot->axisRect()->rect().center()-QPoint(40,30);
            const QPoint finish=start+QPoint(80,60);
            QSignalSpy navigation(plot,&StyledPlot::userNavigationStarted);
            auto* window=plot->windowHandle();
            QTest::mousePress(window,Qt::LeftButton,Qt::ShiftModifier,start);
            QTest::mouseMove(window,finish);
            QTest::mouseRelease(window,Qt::LeftButton,Qt::ShiftModifier,finish);
            QCOMPARE(navigation.count(),1);
            QTest::keyClick(plot,Qt::Key_Home);
            navigation.clear();
            QTest::mousePress(window,Qt::LeftButton,Qt::NoModifier,start);
            QTest::mouseMove(window,start+QPoint(20,10));
            QTest::mouseMove(window,finish);
            QTest::mouseRelease(window,Qt::LeftButton,Qt::NoModifier,finish);
            QCOMPARE(navigation.count(),1);
            QTest::keyClick(plot,Qt::Key_Home);
        }
        QVERIFY(rate.followsLatest()); QVERIFY(wave.followsLatest());
        const QPoint at=rate.axisRect()->rect().center();
        auto wheel=[&](const QPoint& delta,Qt::ScrollPhase phase=Qt::NoScrollPhase,Qt::KeyboardModifiers mods=Qt::NoModifier) {
            QWheelEvent event(QPointF(at),QPointF(rate.mapToGlobal(at)),QPoint(),delta,Qt::NoButton,mods,phase,false);
            QApplication::sendEvent(&rate,&event);
            return event.isAccepted();
        };
        QSignalSpy navigation(&rate,&StyledPlot::userNavigationStarted);
        rate.setInteraction(QCP::iRangeZoom,false); QVERIFY(!wheel(QPoint(0,120)));
        rate.setInteraction(QCP::iRangeZoom,true); QVERIFY(!wheel(QPoint(120,0)));
        const auto axes=rate.navigationAxes();
        rate.setNavigationAxes({}); QVERIFY(!wheel(QPoint(0,120)));
        QCOMPARE(navigation.count(),0); QVERIFY(rate.followsLatest());
        rate.setNavigationAxes(axes); QVERIFY(wheel(QPoint(0,120)));
        QCOMPARE(navigation.count(),1); QVERIFY(!rate.followsLatest());
        rate.resetView(); navigation.clear();
        QCOMPARE(rate.wheelZoomModifiers(),Qt::KeyboardModifiers(Qt::NoModifier));
        rate.setWheelZoomModifiers(Qt::ControlModifier);
        QVERIFY(!wheel(QPoint(0,120))); QVERIFY(rate.followsLatest()); QCOMPARE(navigation.count(),0);
        QVERIFY(wheel(QPoint(0,120),Qt::ScrollBegin,Qt::ControlModifier));
        QVERIFY(wheel(QPoint(0,120),Qt::ScrollUpdate,Qt::ControlModifier));
        QVERIFY(!wheel(QPoint(),Qt::ScrollEnd));
        QCOMPARE(navigation.count(),1);
    }
    void sharedPlotNavigationAndMenu()
    {
        StyledPlot plot; plot.resize(680,360); plot.setPlotTitle("Navigation");
        plot.setViewRanges(QCPRange(0,10),QCPRange(0,10)); plot.captureResetView(); plot.show(); plot.setFocus();
        plot.replot(QCustomPlot::rpImmediateRefresh);
        auto point=[&](double x,double y) { return QPoint(qRound(plot.xAxis->coordToPixel(x)),qRound(plot.yAxis->coordToPixel(y))); };
        QSignalSpy selections(&plot,&StyledPlot::selectionMade);
        plot.setInteractionMode(StyledPlot::InteractionMode::RectangleZoom);
        QTest::mousePress(plot.windowHandle(),Qt::LeftButton,Qt::NoModifier,point(2,8));
        QTest::mouseMove(plot.windowHandle(),point(8,2));
        QTest::mouseRelease(plot.windowHandle(),Qt::LeftButton,Qt::NoModifier,point(8,2));
        QCOMPARE(selections.count(),1); QVERIFY(plot.xAxis->range().size()<7); QVERIFY(plot.yAxis->range().size()<7);
        plot.setInteractionMode(StyledPlot::InteractionMode::Pan);
        QTest::mouseDClick(plot.windowHandle(),Qt::LeftButton,Qt::NoModifier,point(5,5));
        QCOMPARE(plot.xAxis->range().lower,0.); QCOMPARE(plot.xAxis->range().upper,10.);
        plot.setInteractionMode(StyledPlot::InteractionMode::RectangleSelect);
        QTest::mousePress(plot.windowHandle(),Qt::LeftButton,Qt::NoModifier,point(1,9));
        QTest::mouseMove(plot.windowHandle(),point(4,6));
        QTest::mouseRelease(plot.windowHandle(),Qt::LeftButton,Qt::NoModifier,point(4,6));
        QCOMPARE(selections.count(),2); QCOMPARE(plot.xAxis->range().size(),10.);
        plot.setInteractionMode(StyledPlot::InteractionMode::Pan);
        QTest::mousePress(plot.windowHandle(),Qt::LeftButton,Qt::ShiftModifier,point(2,8));
        QTest::mouseMove(plot.windowHandle(),point(8,2));
        QTest::mouseRelease(plot.windowHandle(),Qt::LeftButton,Qt::ShiftModifier,point(8,2));
        QVERIFY(plot.xAxis->range().size()<7); QCOMPARE(plot.interactionMode(),StyledPlot::InteractionMode::Pan);
        QTest::keyClick(&plot,Qt::Key_Home); QCOMPARE(plot.xAxis->range().size(),10.);
        plot.setInteractionMode(StyledPlot::InteractionMode::RectangleZoom);
        QTest::mousePress(plot.windowHandle(),Qt::LeftButton,Qt::NoModifier,point(1,9)); QTest::mouseMove(plot.windowHandle(),point(4,6));
        QTest::keyClick(&plot,Qt::Key_Escape); QVERIFY(!plot.selectionRect()->isActive());
        QTest::mouseRelease(plot.windowHandle(),Qt::LeftButton,Qt::NoModifier,point(4,6)); QCOMPARE(plot.xAxis->range().size(),10.);
        bool actionTriggered=false; int clicks=0;
        connect(&plot,&StyledPlot::coordinateClicked,&plot,[&](double,double,Qt::KeyboardModifiers){ ++clicks; });
        connect(&plot,&StyledPlot::prepareContextMenu,&plot,[&](QMenu* menu,const QPointF& coordinate) {
            QVERIFY(coordinate.x()>0); auto* action=menu->addAction("Custom task"); action->setObjectName("custom.task");
            connect(action,&QAction::triggered,&plot,[&] { actionTriggered=true; });
        });
        QScopedPointer<QMenu> menu(plot.createContextMenu(point(5,5)));
        QVERIFY(menu->findChild<QAction*>("plot.reset")); QVERIFY(menu->findChild<QAction*>("plot.exportPng"));
        menu->findChild<QAction*>("custom.task")->trigger(); QVERIFY(actionTriggered);
        menu->findChild<QAction*>("plot.mode.3")->trigger(); QCOMPARE(plot.interactionMode(),StyledPlot::InteractionMode::Inspect);
        QTest::mouseClick(plot.windowHandle(),Qt::LeftButton,Qt::NoModifier,point(5,5)); QCOMPARE(clicks,1);
    }
    void plotPopupLifetime()
    {
        auto* plot=new StyledPlot; plot->resize(600,300); plot->show(); plot->replot(QCustomPlot::rpImmediateRefresh);
        plot->customContextMenuRequested(plot->axisRect()->rect().center()); QApplication::processEvents();
        QPointer<QMenu> menu=qobject_cast<QMenu*>(QApplication::activePopupWidget()); QVERIFY(menu);
        delete plot; QApplication::processEvents(); QVERIFY(menu.isNull());
    }
    void historyThresholdAndFrozenViewport()
    {
        BearingHistoryPlot plot; QVERIFY(plot.configure(-90,90,3,4,1));
        QVERIFY(!plot.setLevelRange(0,-60));
        QVERIFY(plot.appendFrame(10,{-50,-20,-5})); QVERIFY(plot.setLevelRange(-60,0)); QVERIFY(plot.setDisplayThreshold(-10));
        plot.replot(QCustomPlot::rpImmediateRefresh);
        QCOMPARE(plot.levelAt(0,3),-50.); QCOMPARE(plot.colorMap()->data()->alpha(0,3),static_cast<unsigned char>(0));
        QCOMPARE(plot.colorMap()->data()->alpha(2,3),static_cast<unsigned char>(255));
        plot.clearDisplayThreshold(); plot.replot(QCustomPlot::rpImmediateRefresh);
        QCOMPARE(plot.colorMap()->data()->alpha(0,3),static_cast<unsigned char>(255));
        plot.notifyUserNavigation(); QVERIFY(!plot.followsLatest());
        QVERIFY(plot.setViewRanges(QCPRange(-30,30),QCPRange(8,9))); QVERIFY(plot.appendFrame(11,{-45,-15,-3}));
        QCOMPARE(plot.yAxis->range().lower,8.); QCOMPARE(plot.xAxis->range().upper,30.);
        plot.resetView(); QVERIFY(plot.followsLatest()); QCOMPARE(plot.yAxis->range().upper,11.5); QCOMPARE(plot.xAxis->range().lower,-90.);
        QScopedPointer<QMenu> menu(plot.createContextMenu(QPoint(100,100)));
        QVERIFY(menu->findChild<QAction*>("history.colors")); QVERIFY(menu->findChild<QAction*>("history.follow"));
        QTemporaryDir capture; QVERIFY(plot.saveSnapshot(capture.filePath("history.png"),600,300));
        QVERIFY(QFileInfo(capture.filePath("history.png")).size()>0);
    }
    void multiBeamPickingAndVisibility()
    {
        BeamPatternPlot plot; const QVector<double> angles{0,90,180,270,360};
        QVERIFY(plot.setBeam("A","Array A",angles,{-50,-3,-40,-20,-50}));
        QVERIFY(plot.setBeam("B","Array B",angles,{-45,-12,-30,-8,-45})); QCOMPARE(plot.beamCount(),2);
        QVERIFY(!plot.setBeam("bad","bad",{0,90,80},{1,2,3})); QCOMPARE(plot.beamCount(),2);
        plot.resize(700,320); plot.show(); plot.replot(QCustomPlot::rpImmediateRefresh);
        QSignalSpy picked(&plot,&BeamPatternPlot::beamPicked);
        const QPoint at(qRound(plot.xAxis->coordToPixel(90)),qRound(plot.yAxis->coordToPixel(-3)));
        QTest::mouseClick(&plot,Qt::LeftButton,Qt::NoModifier,at); QCOMPARE(picked.count(),1); QCOMPARE(picked.first().at(0).toString(),QString("A"));
        QVERIFY(plot.setBeamVisible("A",false)); QVERIFY(!plot.graph(0)->visible());
        QVERIFY(plot.removeBeam("A")); QCOMPARE(plot.beamCount(),1);
        QVERIFY(!plot.setBearingRange(-90,90)); plot.clearBeams(); QVERIFY(plot.setBearingRange(-90,90));
    }
    void rateHistoryBoundsAndReset()
    {
        RateHistoryPlot plot; QVERIFY(plot.configure(4,10,"MiB/s",2)); plot.addSeries("rx"); plot.addSeries("tx");
        QVERIFY(plot.appendValues(1,{1,2})); QVERIFY(plot.appendValues(2,{2,3})); QVERIFY(plot.appendValues(3,{3,4})); QVERIFY(plot.appendValues(10,{10,20}));
        QCOMPARE(plot.storedPointCount(),4); bool gap=false;
        for(auto it=plot.graph(0)->data()->constBegin();it!=plot.graph(0)->data()->constEnd();++it) if(std::isnan(it->value))gap=true;
        QVERIFY(gap); QVERIFY(!plot.appendValues(10,{1,2}));
        plot.notifyUserNavigation(); plot.setViewRanges(QCPRange(2,3),QCPRange(0,10)); QVERIFY(plot.appendValues(11,{11,21}));
        QCOMPARE(plot.xAxis->range().lower,2.); plot.resetView(); QCOMPARE(plot.xAxis->range().upper,11.); QVERIFY(plot.followsLatest());
    }

};
int runChartsTests() { ChartsTests checks; char name[]="basewidgets.Charts"; char* args[]={name,nullptr}; return QTest::qExec(&checks,1,args); }
#include "TestCharts.moc"

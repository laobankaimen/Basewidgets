#include <basewidgets/Gauges/DashboardMetrics.h>
#include <basewidgets/Containers/DashboardRows.h>
#include <basewidgets/Core/UiScaleManager.h>
#include "../support/TestSupport.h"

class GaugesTests : public QObject {
    Q_OBJECT
    QTemporaryDir output;
    static QRect firstColorRun(const QImage& image,const QColor& color)
    {
        // The first matching row belongs to the bar, before the legend swatch.
        for(int y=0;y<image.height();++y) {
            int left=-1;
            for(int x=0;x<image.width();++x){
                if(image.pixelColor(x,y)==color && left<0) left=x;
                if(left>=0 && (image.pixelColor(x,y)!=color || x==image.width()-1)) {
                    if(x-left>20) return QRect(left,y,x-left,1);
                    left=-1;
                }
            }
        }
        return {};
    }
private slots:
    void distributionSnapshot()
    {
        DistributionRing ring;
        QVERIFY(ring.setDistribution(2000,{{"A",140},{"B",60.14}},"TB","Used"));
        QCOMPARE(ring.percent(),10.007);
        const auto description=ring.accessibleName();
        QVERIFY(!ring.setDistribution(100,{{"A",101}},"TB","Used"));
        QVERIFY(!ring.setDistribution(0,{},"TB","Used"));
        QVERIFY(!ring.setDistribution(100,{{"A",qQNaN()}},"TB","Used"));
        QCOMPARE(ring.accessibleName(),description);
        ShareRow row;
        QVERIFY(row.setShare("A","10 TB",10));
        QVERIFY(!row.setShare("A","0 TB",-1));
        QVERIFY(!row.setShare("A","0 TB",qQNaN()));
        QVERIFY(ring.setDistribution(100,{{"A",0}},"TB","Used"));
        QCOMPARE(ring.percent(),0.);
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
    void dashboardColorSeparation()
    {
        auto* manager=StyleManagerAdapter::instance();
        const auto previous=manager->currentTheme();
        StorageDonutMeter meter;
        meter.resize(400,240);
        MetricCard card;
        card.resize(400,200);
        auto snapshot=[](QWidget& widget) {
            QImage image(widget.size(),QImage::Format_RGB32);
            widget.render(&image);
            return image;
        };
        for(const auto& theme:QStringList{"dark","light"}) {
            manager->setCurrentTheme(theme);
            manager->updateTheme();
            QVERIFY(meter.setCapacity(0,100));
            const auto empty=snapshot(meter);
            QVERIFY(meter.setCapacity(10,100));
            const auto used=snapshot(meter);
            // The upper right arc changes, the lower half stays on the track.
            QVERIFY(empty.pixelColor(132,34)!=used.pixelColor(132,34));
            QCOMPARE(empty.pixelColor(104,210),used.pixelColor(104,210));
            const int x=399-qMin(399/14,3*UiMetrics::dp(&card,8))-99;
            card.setMetric("","","","",MetricCard::Symbol::Pie);
            const auto pie=snapshot(card);
            QVERIFY(pie.pixelColor(x+30,80)!=pie.pixelColor(x+70,80));
            card.setMetric("","","","",MetricCard::Symbol::Layers);
            const auto layers=snapshot(card);
            QVERIFY(layers.pixelColor(x+50,76)!=layers.pixelColor(x+50,102));
            QVERIFY(layers.pixelColor(x+50,102)!=layers.pixelColor(x+50,126));
        }
        manager->setCurrentTheme(previous);
        manager->updateTheme();
    }

    void dashboardStorageSnapshotAndUnits()
    {
        StorageDonutMeter meter;
        QVERIFY(!meter.capacityAvailable()); QVERIFY(std::isnan(meter.percent())); QCOMPARE(meter.usedText(),QString::fromUtf8("—"));
        meter.setUnitSystem(StorageDonutMeter::UnitSystem::SI);
        QVERIFY(meter.setCapacity(200000000000000ULL,2000000000000000ULL)); QCOMPARE(meter.percent(),10.);
        QVERIFY(meter.usedText().endsWith(" TB")); QVERIFY(meter.totalText().endsWith(" PB"));
        QVERIFY(!meter.setCapacity(3,2)); QCOMPARE(meter.usedBytes(),200000000000000ULL);
        meter.setUnitSystem(StorageDonutMeter::UnitSystem::IEC); QVERIFY(meter.usedText().endsWith(" TiB"));
        const auto maximum=std::numeric_limits<quint64>::max(); QVERIFY(meter.setCapacity(maximum,maximum)); QCOMPARE(meter.percent(),100.);
        QVERIFY(meter.setCapacity(0,100)); QCOMPARE(meter.percent(),0.); QVERIFY(meter.capacityAvailable());
        QVERIFY(meter.setCapacity(0,0)); QVERIFY(!meter.capacityAvailable()); QVERIFY(meter.accessibleName().contains("未知"));
    }
    void gaugeRangesAndMissingData()
    {
        CircularGauge gauge;
        QVERIFY(gauge.setRange(-20,120)); gauge.setValue(65.25); gauge.setLabelPrecision(2);
        QCOMPARE(gauge.value(),65.25);
        QVERIFY(!gauge.setRange(10,10)); QVERIFY(!gauge.setRange(50,10));
        QVERIFY(!gauge.setRange(-std::numeric_limits<double>::max(),std::numeric_limits<double>::max()));
        QCOMPARE(gauge.minimum(),-20.); QCOMPARE(gauge.maximum(),120.);
        QSignalSpy values(&gauge,&CircularGauge::valueChanged);
        QSignalSpy available(&gauge,&CircularGauge::availabilityChanged);
        gauge.setValue(200); QCOMPARE(gauge.value(),120.); QCOMPARE(values.count(),1);
        gauge.setValue(120); QCOMPARE(values.count(),1);
        gauge.setValue(std::numeric_limits<double>::quiet_NaN()); QVERIFY(!gauge.valueAvailable());
        QCOMPARE(gauge.value(),120.); QCOMPARE(gauge.formattedValue(),QString::fromUtf8("—"));
        QVERIFY(!gauge.statusText().isEmpty());
        gauge.setValue(40); QVERIFY(gauge.valueAvailable()); QCOMPARE(available.count(),2);
        gauge.setTargetValue(500); QCOMPARE(gauge.targetValue(),120.);
        QVERIFY(gauge.setRange(0,20)); QCOMPARE(gauge.value(),20.); QCOMPARE(gauge.targetValue(),20.);
        gauge.setTargetValue(std::numeric_limits<double>::infinity()); QVERIFY(!gauge.hasTargetValue());
        QVERIFY(gauge.setRange(0,100));
        QVERIFY(gauge.setRanges({{0,70,Qt::green,5,"normal"},{70,90,Qt::yellow,5,"warning"},{90,100,Qt::red,5,"danger"}}));
        gauge.setValue(69.9); QCOMPARE(gauge.statusText(),QString("normal"));
        gauge.setValue(70); QCOMPARE(gauge.statusText(),QString("warning"));
        gauge.setValue(100); QCOMPARE(gauge.statusText(),QString("danger"));
        QVERIFY(!gauge.setRanges({{0,80,Qt::green,5},{70,100,Qt::red,5}}));
        QCOMPARE(gauge.ranges().size(),3);
        gauge.useClassicThreeColorPercentPreset("legacy","%",0,50,50);
        QCOMPARE(gauge.ranges().size(),2);
        gauge.useCompletionRatePreset("completion","%");
        QVERIFY(gauge.ranges().isEmpty()); QCOMPARE(gauge.displayMode(),CircularGauge::DisplayMode::Arc);
        gauge.setMinorTicksPerMajor(0); gauge.resize(180,210); QVERIFY(!render(gauge).isNull());
        gauge.setMajorTickStep(std::numeric_limits<double>::denorm_min()); QVERIFY(!render(gauge).isNull());
        QVERIFY(gauge.setRange(0,std::numeric_limits<double>::denorm_min()));
        gauge.setValue(gauge.maximum()); QVERIFY(!render(gauge).isNull());
    }
    void gaugeAngleConsistency()
    {
        CircularGauge gauge;
        QCOMPARE(gauge.angleForValue(0),225.); QCOMPARE(gauge.angleForValue(50),90.); QCOMPARE(gauge.angleForValue(100),-45.);
        QVERIFY(gauge.setAngles(180,0));
        QCOMPARE(gauge.angleForValue(0),180.); QCOMPARE(gauge.angleForValue(100),0.);
        QVERIFY(!gauge.setAngles(0,0)); QVERIFY(!gauge.setAngles(10,45)); QVERIFY(!gauge.setAngles(360,0));
        QCOMPARE(gauge.angleForValue(0),180.);
        gauge.useClassicThreeColorPercentPreset();
        QCOMPARE(gauge.angleForValue(0),225.); QCOMPARE(gauge.angleForValue(100),-45.);
        gauge.useCompletionRatePreset();
        QCOMPARE(gauge.angleForValue(0),225.); QCOMPARE(gauge.angleForValue(100),-45.);
    }
    void compassAndAttitudeConventions()
    {
        CompassGauge heading;
        heading.setHeading(-90); QCOMPARE(heading.heading(),270.);
        heading.setHeading(450); QCOMPARE(heading.heading(),90.); const QString east=heading.directionText();
        heading.setHeading(360); QCOMPARE(heading.heading(),0.); QVERIFY(heading.directionText()!=east);
        heading.setHeading(std::numeric_limits<double>::infinity()); QVERIFY(!heading.valueAvailable());
        heading.setHeading(0); QVERIFY(heading.valueAvailable());
        AttitudeMeter attitude;
        attitude.setAttitude(120,450); QCOMPARE(attitude.pitch(),90.); QCOMPARE(attitude.roll(),90.);
        attitude.setAttitude(-120,-540); QCOMPARE(attitude.pitch(),-90.); QCOMPARE(attitude.roll(),-180.);
        attitude.setAttitude(0,0); attitude.resize(300,300);
        const QImage level=render(attitude);
        // Center is at (150,146), aperture radius=96. Sky is blue, ground is brown.
        QVERIFY(level.pixelColor(195,110).blue()>level.pixelColor(195,110).red());
        QVERIFY(level.pixelColor(195,180).red()>level.pixelColor(195,180).blue());
        attitude.setAttitude(30,0); const QImage noseUp=render(attitude);
        QVERIFY(noseUp.pixelColor(195,180).blue()>noseUp.pixelColor(195,180).red());
        attitude.setAttitude(std::numeric_limits<double>::quiet_NaN(),0); QVERIFY(!attitude.valueAvailable());
    }
    void gaugeRenderMatrix()
    {
        QWidget gallery; QGridLayout layout(&gallery);
        CircularGauge completion,temperature,needle,missing;
        CompassGauge heading; AttitudeMeter attitude;
        completion.useCompletionRatePreset("Completion","%"); completion.setValue(68); completion.setTargetValue(80);
        temperature.setTitle("Temperature"); temperature.setUnit("°C"); temperature.setRange(-20,120);
        temperature.setMajorTickStep(20); temperature.setLabelPrecision(1); temperature.setValue(76); temperature.setTargetValue(65);
        temperature.setRanges({{-20,70,QColor("#67C23A"),5,"Normal"},{70,90,QColor("#E6A23C"),5,"Warning"},{90,120,QColor("#F56C6C"),5,"High"}});
        needle.setTitle("Motor speed"); needle.setUnit("rpm"); needle.setRange(0,8000); needle.setValue(3200);
        needle.setDisplayMode(CircularGauge::DisplayMode::Needle); needle.setTickCount(4);
        needle.setRanges({{0,6000,QColor("#67C23A"),5,"Normal"},{6000,8000,QColor("#F56C6C"),5,"High"}});
        needle.setTargetValue(6000); heading.setHeading(72); attitude.setAttitude(8,18);
        missing.setTitle("No data / long sensor name"); missing.setUnit("bar"); missing.setValueAvailable(false);
        QWidget* widgets[]={&completion,&temperature,&needle,&heading,&attitude,&missing};
        for(int i=0;i<6;++i) layout.addWidget(widgets[i],i/3,i%3);
        const QString capture=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        auto* manager=StyleManagerAdapter::instance();
        for(const QString theme:{QString("dark"),QString("light")}) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            for (const QSize size : {QSize(300,300),QSize(180,210),QSize(420,240)}) {
                for(auto* widget:widgets) widget->setFixedSize(size);
                gallery.adjustSize(); gallery.show(); QApplication::processEvents();
                for(auto* widget:widgets) QVERIFY(!render(*widget).isNull());
                if(!capture.isEmpty()) {
                    QDir().mkpath(capture);
                    QVERIFY(gallery.grab().save(capture+QString("/gauges-%1-%2x%3.png").arg(theme).arg(size.width()).arg(size.height())));
                }
            }
            needle.setValue(0); QVERIFY(!render(needle).isNull()); needle.setValue(8000); QVERIFY(!render(needle).isNull());
            completion.setEnabled(false); QVERIFY(!render(completion).isNull()); completion.setEnabled(true);
        }
        QVERIFY(manager->setCurrentTheme("dark")); QVERIFY(manager->updateTheme());
    }
    void acquisitionAndQualityMetrics()
    {
        AcquisitionStatusPanel status; QVERIFY(std::isnan(status.lossPercent())); QVERIFY(std::isnan(status.remainingSeconds()));
        AcquisitionStatus value; value.state=AcquisitionState::Recording; value.sampleRate=48000; value.channels=4;
        value.receivedSamples=900; value.lostSamples=100; value.totalBytes=1000; value.freeBytes=250; value.writeBytesPerSecond=10;
        QVERIFY(status.setStatus(value)); QCOMPARE(status.lossPercent(),10.); QCOMPARE(status.remainingSeconds(),25.);
        value.freeBytes=2000; QVERIFY(!status.setStatus(value)); QCOMPARE(status.status().freeBytes,quint64(250));
        SignalQualityMeter quality; quality.setSamples({1,-1,.5,-.5,0,std::numeric_limits<double>::quiet_NaN()});
        QCOMPARE(quality.statistics().clippedCount,2); QCOMPARE(quality.statistics().invalidCount,1);
        auto invalid=quality.statistics(); invalid.validCount=100; QVERIFY(!quality.setStatistics(invalid));
        quality.setSamples({0,0}); QVERIFY(std::isinf(quality.statistics().rmsDb));
        quality.resize(360,230); QVERIFY(!render(quality).isNull());
    }
    void rateCounterResetAndUnits()
    {
        TransferRateMeter meter; QSignalSpy resets(&meter,&TransferRateMeter::baselineReset);
        QVERIFY(meter.addCounters(0,100,200)); QVERIFY(!meter.hasRates());
        QVERIFY(meter.addCounters(2,2100,1200)); QCOMPARE(meter.receiveBytesPerSecond(),1000.); QCOMPARE(meter.sendBytesPerSecond(),500.);
        QVERIFY(!meter.addCounters(1,2200,1300)); QCOMPARE(meter.receiveBytesPerSecond(),1000.);
        QVERIFY(meter.addCounters(3,5,7)); QVERIFY(!meter.hasRates()); QCOMPARE(resets.count(),2);
        QVERIFY(meter.addCounters(4,1005,507)); QCOMPARE(meter.receiveBytesPerSecond(),1000.);
        meter.setStale(true); QVERIFY(std::isnan(meter.receiveBytesPerSecond())); meter.setStale(false); QVERIFY(meter.hasRates());
        QVERIFY(meter.addCounters(40,9999,9999)); QVERIFY(!meter.hasRates());
        QVERIFY(meter.setRates(41,1048576,2097152)); QCOMPARE(meter.receiveBytesPerSecond(),1048576.);
        meter.setDisplayUnit(TransferRateMeter::DisplayUnit::BinaryMiBPerSecond); QCOMPARE(meter.displayUnit(),TransferRateMeter::DisplayUnit::BinaryMiBPerSecond);
        QVERIFY(!meter.setLinkCapacity(-1)); QVERIFY(meter.setLinkCapacity(1e9));
        QVERIFY(meter.addCounters(42,12000,12000)); QVERIFY(!meter.hasRates());
    }
    void storageCapacityValidationAndClicks()
    {
        StorageCapacityMeter meter; QVERIFY(meter.setCapacity(1024,{{"raw",256,QColor("#dc12ce")},{"processed",256,{}}})); QCOMPARE(meter.usedBytes(),quint64(512)); QCOMPARE(meter.freeBytes(),quint64(512));
        QVERIFY(!meter.setCapacity(100,{{"bad",101,{}}})); QCOMPARE(meter.totalBytes(),quint64(1024));
        const quint64 largest=std::numeric_limits<quint64>::max(); QVERIFY(!meter.setCapacity(largest,{{"a",largest-10,{}},{"b",11,{}}}));
        meter.resize(400,230); meter.show(); QSignalSpy selected(&meter,&StorageCapacityMeter::segmentSelected);
        // Use the actual painted segment geometry, which shifts with fonts.
        const auto image=render(meter);
        const auto segment=firstColorRun(image,QColor("#dc12ce"));
        QVERIFY(segment.isValid());
        const QPoint at=segment.center();
        QVERIFY(meter.rect().contains(at));
        QTest::mouseClick(&meter,Qt::LeftButton,Qt::NoModifier,at); QCOMPARE(selected.count(),1); QCOMPARE(selected.first().at(0).toInt(),0);
        QTest::mouseClick(&meter,Qt::LeftButton,Qt::NoModifier,QPoint(meter.width()-30,at.y())); QCOMPARE(selected.last().at(0).toInt(),-1);
        QVERIFY(!meter.setWarningPercent(101)); QVERIFY(meter.setWarningPercent(80));
    }
    void scaledDashboardHitRegions()
    {
        TaskQueueDashboard tasks;
        DataQualityDashboard quality;
        QVERIFY(tasks.setQueues({{"a","First",1,2,3,4}}));
        QVERIFY(quality.setSnapshot({100,1,2,3,4}));
        QSignalSpy states(&tasks,&TaskQueueDashboard::stateActivated);
        QSignalSpy categories(&quality,&DataQualityDashboard::categoryActivated);
        UiScaleManager::instance()->setScaleFactor(1.5);
        tasks.resize(tasks.sizeHint()); quality.resize(quality.sizeHint());
        tasks.show(); quality.show();
        QTest::mouseClick(&tasks,Qt::LeftButton,Qt::NoModifier,QPoint(540,158));
        QTest::mouseClick(&quality,Qt::LeftButton,Qt::NoModifier,QPoint(75,263));
        UiScaleManager::instance()->resetScale();
        QCOMPARE(states.count(),1);
        QCOMPARE(categories.count(),1);
        QCOMPARE(qvariant_cast<TaskQueueDashboard::State>(states.first().at(1)),TaskQueueDashboard::State::Failed);
    }
    void taskQueueDashboardValidationAndInteraction()
    {
        TaskQueueDashboard tasks; tasks.resize(420,380);
        QVERIFY(tasks.setQueues({{"import","导入",10,2,90,3},{"index","索引",20,4,70,1}}));
        QVERIFY(!tasks.setQueues({{"dup","A",0,0,0,0},{"dup","B",0,0,0,0}}));
        QVERIFY(!tasks.setQueues({{"overflow","Overflow",std::numeric_limits<quint64>::max(),1,0,0}}));
        QCOMPARE(tasks.queues().size(),2); QCOMPARE(tasks.queues().first().id,QString("import"));
        QSignalSpy activated(&tasks,&TaskQueueDashboard::stateActivated);
        tasks.show(); tasks.activateWindow(); tasks.setFocus(); QTest::qWait(10);
        QTest::mouseClick(&tasks,Qt::LeftButton,Qt::NoModifier,QPoint(tasks.width()*7/8,UiMetrics::dp(&tasks,110)));
        QCOMPARE(activated.count(),1); QCOMPARE(activated.last().at(0).toString(),QString("import"));
        QCOMPARE(qvariant_cast<TaskQueueDashboard::State>(activated.last().at(1)),TaskQueueDashboard::State::Failed);
        // Reordering a snapshot preserves keyboard focus on the stable business ID.
        QVERIFY(tasks.setQueues({{"index","索引",20,4,70,1},{"import","导入",10,2,90,3}}));
        QTest::keyClick(&tasks,Qt::Key_Left); QTest::keyClick(&tasks,Qt::Key_Return);
        QCOMPARE(activated.last().at(0).toString(),QString("import"));
        QCOMPARE(qvariant_cast<TaskQueueDashboard::State>(activated.last().at(1)),TaskQueueDashboard::State::Succeeded);
        QPointer<QMenu> opened;
        connect(&tasks,&TaskQueueDashboard::prepareContextMenu,&tasks,[&](QMenu* menu,const QString& id,TaskQueueDashboard::State state) {
            opened=menu; QCOMPARE(id,QString("import")); QCOMPARE(state,TaskQueueDashboard::State::Succeeded); menu->addAction("Inspect task");
        });
        QContextMenuEvent event(QContextMenuEvent::Keyboard,QPoint(),QPoint()); QApplication::sendEvent(&tasks,&event);
        QVERIFY(opened); opened->close();
        QVERIFY(tasks.setQueues({})); QCOMPARE(tasks.sizeHint().height(),UiMetrics::dp(&tasks,150));
    }
    void qualityDashboardValidationAndInteraction()
    {
        DataQualityDashboard quality; quality.resize(420,380);
        QVERIFY(!quality.hasSnapshot()); QVERIFY(std::isnan(quality.coveragePercent())); QVERIFY(std::isnan(quality.passPercent()));
        DataQualitySnapshot snapshot; snapshot.total=1000; snapshot.valid=700; snapshot.missing=20; snapshot.corrupt=10; snapshot.duplicate=30;
        QVERIFY(quality.setSnapshot(snapshot)); QCOMPARE(quality.checkedRecords(),quint64(760)); QCOMPARE(quality.uncheckedRecords(),quint64(240));
        QCOMPARE(quality.coveragePercent(),76.); QVERIFY(qAbs(quality.passPercent()-70000./760)<1e-10);
        auto invalid=snapshot; invalid.valid=1000; QVERIFY(!quality.setSnapshot(invalid)); QCOMPARE(quality.snapshot().valid,quint64(700));
        QSignalSpy activated(&quality,&DataQualityDashboard::categoryActivated);
        quality.show(); quality.activateWindow(); quality.setFocus(); QTest::qWait(10);
        QTest::mouseClick(&quality,Qt::LeftButton,Qt::NoModifier,QPoint(quality.width()/2,UiMetrics::dp(&quality,253)));
        QCOMPARE(activated.count(),1); QCOMPARE(qvariant_cast<DataQualityDashboard::Category>(activated.last().first()),DataQualityDashboard::Category::Corrupt);
        QTest::keyClick(&quality,Qt::Key_Down); QTest::keyClick(&quality,Qt::Key_Space);
        QCOMPARE(qvariant_cast<DataQualityDashboard::Category>(activated.last().first()),DataQualityDashboard::Category::Duplicate);
        QPointer<QMenu> opened;
        connect(&quality,&DataQualityDashboard::prepareContextMenu,&quality,[&](QMenu* menu,DataQualityDashboard::Category category) {
            opened=menu; QCOMPARE(category,DataQualityDashboard::Category::Duplicate); menu->addAction("Inspect records");
        });
        QContextMenuEvent event(QContextMenuEvent::Keyboard,QPoint(),QPoint()); QApplication::sendEvent(&quality,&event);
        QVERIFY(opened); opened->close();
        snapshot={}; snapshot.total=std::numeric_limits<quint64>::max(); snapshot.valid=snapshot.total-2; snapshot.corrupt=2;
        QVERIFY(quality.setSnapshot(snapshot)); QCOMPARE(quality.uncheckedRecords(),quint64(0)); QCOMPARE(quality.coveragePercent(),100.);
        snapshot.missing=1; QVERIFY(!quality.setSnapshot(snapshot));
        QVERIFY(quality.setSnapshot({})); QVERIFY(quality.hasSnapshot()); QVERIFY(std::isnan(quality.passPercent()));
        quality.clear(); QVERIFY(!quality.hasSnapshot());
    }
    void clickableGaugesCancelWhenTargetChanges()
    {
        StorageCapacityMeter meter; QVERIFY(meter.setCapacity(100,{{"A",30,QColor("#dc12ce")},{"B",30,{}}}));
        meter.resize(400,230); meter.show(); QSignalSpy storage(&meter,&StorageCapacityMeter::segmentSelected);
        QTest::keyClick(&meter,Qt::Key_Home);
        const auto barSegment=firstColorRun(render(meter),QColor("#dc12ce")); QVERIFY(barSegment.isValid());
        const auto at=barSegment.center();
        QTest::mousePress(&meter,Qt::LeftButton,Qt::NoModifier,at); QCOMPARE(storage.count(),0);
        QTest::mouseRelease(&meter,Qt::LeftButton,Qt::NoModifier,QPoint(10,10)); QCOMPARE(storage.count(),0);
        QTest::mouseClick(&meter,Qt::LeftButton,Qt::NoModifier,at); QCOMPARE(storage.count(),1);
        TaskQueueDashboard tasks; tasks.resize(420,380);
        QVERIFY(tasks.setQueues({{"a","First",1,2,3,4},{"b","Second",5,6,7,8}})); tasks.show();
        QSignalSpy states(&tasks,&TaskQueueDashboard::stateActivated);
        const QPoint first(tasks.width()/8,UiMetrics::dp(&tasks,110));
        QTest::mousePress(&tasks,Qt::LeftButton,Qt::NoModifier,first); QCOMPARE(states.count(),0);
        QVERIFY(tasks.setQueues({{"b","Second",5,6,7,8},{"a","First",1,2,3,4}}));
        QTest::mouseRelease(&tasks,Qt::LeftButton,Qt::NoModifier,first); QCOMPARE(states.count(),0);
        QTest::mousePress(&tasks,Qt::LeftButton,Qt::NoModifier,first);
        QTest::mouseRelease(&tasks,Qt::LeftButton,Qt::NoModifier,QPoint(10,10)); QCOMPARE(states.count(),0);
        QTest::mouseClick(&tasks,Qt::RightButton,Qt::NoModifier,first); QCOMPARE(states.count(),0);
        QTest::mouseClick(&tasks,Qt::LeftButton,Qt::NoModifier,first); QCOMPARE(states.count(),1);
        QCOMPARE(states.first().first().toString(),QString("b"));
        DataQualityDashboard quality; quality.resize(420,380); QVERIFY(quality.setSnapshot({100,1,2,3,4})); quality.show();
        QSignalSpy categories(&quality,&DataQualityDashboard::categoryActivated);
        const QPoint valid(quality.width()/2,UiMetrics::dp(&quality,185));
        QTest::mousePress(&quality,Qt::LeftButton,Qt::NoModifier,valid); QCOMPARE(categories.count(),0);
        quality.clear();
        QTest::mouseRelease(&quality,Qt::LeftButton,Qt::NoModifier,valid); QCOMPARE(categories.count(),0);
        QVERIFY(quality.setSnapshot({100,1,2,3,4}));
        QTest::mousePress(&quality,Qt::LeftButton,Qt::NoModifier,valid);
        quality.setEnabled(false); quality.setEnabled(true);
        QTest::mouseRelease(&quality,Qt::LeftButton,Qt::NoModifier,valid); QCOMPARE(categories.count(),0);
        QTest::mouseClick(&quality,Qt::LeftButton,Qt::NoModifier,valid); QCOMPARE(categories.count(),1);
    }
    void storageLegendKeepsSmallSegmentsReachable()
    {
        StorageCapacityMeter meter;
        QVector<StorageSegment> segments;
        for(int i=0;i<16;++i) segments.append({QStringLiteral("Very long common prefix category %1").arg(i),quint64(i),{}});
        QVERIFY(meter.setCapacity(1000000,segments));
        meter.resize(260,210); meter.show(); meter.activateWindow(); meter.setFocus();
        QApplication::processEvents();
        auto* scrollbar=meter.findChild<QScrollBar*>(); QVERIFY(scrollbar&&scrollbar->isVisible());
        QSignalSpy selected(&meter,&StorageCapacityMeter::segmentSelected);
        QTest::keyClick(&meter,Qt::Key_Home); QTest::keyClick(&meter,Qt::Key_Space);
        QCOMPARE(selected.last().at(0).toInt(),0); QCOMPARE(selected.last().at(2).toULongLong(),quint64(0));
        QTest::keyClick(&meter,Qt::Key_End); QTest::keyClick(&meter,Qt::Key_Up); QTest::keyClick(&meter,Qt::Key_Return);
        QCOMPARE(selected.last().at(0).toInt(),15); QCOMPARE(selected.last().at(1).toString(),segments.last().name);
        QVERIFY(scrollbar->value()>0);
        QTest::keyClick(&meter,Qt::Key_End); QTest::keyClick(&meter,Qt::Key_Space);
        QCOMPARE(selected.last().at(0).toInt(),-1); QCOMPARE(selected.last().at(2).toULongLong(),meter.freeBytes());
        QCOMPARE(scrollbar->value(),scrollbar->maximum());
        const int beforeClick=selected.count();
        QTest::mouseClick(&meter,Qt::LeftButton,Qt::NoModifier,QPoint(meter.width()/2,scrollbar->geometry().bottom()-6));
        QCOMPARE(selected.count(),beforeClick+1); QCOMPARE(selected.last().at(0).toInt(),-1);
        QFont large=meter.font(); large.setPixelSize(22); meter.setFont(large); meter.setLayoutDirection(Qt::RightToLeft);
        QApplication::processEvents();
        QTest::keyClick(&meter,Qt::Key_Home); QTest::keyClick(&meter,Qt::Key_Space);
        QCOMPARE(selected.last().at(0).toInt(),0); QCOMPARE(scrollbar->value(),0);
        QVERIFY(meter.accessibleDescription().contains(segments.first().name));
        QTest::keyClick(&meter,Qt::Key_End); QTest::keyClick(&meter,Qt::Key_Return);
        QCOMPARE(selected.last().at(0).toInt(),-1);
        QVERIFY(meter.setCapacity(0,{})); const int count=selected.count();
        QTest::keyClick(&meter,Qt::Key_Return); QCOMPARE(selected.count(),count);
    }
    void dashboardRendering()
    {
        auto* manager=StyleManagerAdapter::instance();
        TaskQueueDashboard queues; DataQualityDashboard quality;
        queues.setQueues({{"import","录音导入",12,3,280,5},{"index","索引构建",24,4,240,2},{"archive","归档迁移",60,2,120,0}});
        DataQualitySnapshot snapshot; snapshot.total=10000; snapshot.valid=7800; snapshot.missing=12; snapshot.corrupt=5; snapshot.duplicate=80;
        quality.setSnapshot(snapshot);
        const QString directory=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        for(const QString theme:{QString("dark"),QString("light")}) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            for(int width:{280,440}) {
                queues.resize(width,queues.sizeHint().height()); quality.resize(width,quality.sizeHint().height());
                const auto a=render(queues),b=render(quality); QVERIFY(!a.isNull()); QVERIFY(!b.isNull());
                if(!directory.isEmpty()) {
                    QDir().mkpath(directory);
                    QVERIFY(a.save(QString("%1/TaskQueues-%2-%3.png").arg(directory,theme).arg(width)));
                    QVERIFY(b.save(QString("%1/DataQuality-%2-%3.png").arg(directory,theme).arg(width)));
                }
            }
        }
        queues.setEnabled(false); quality.setEnabled(false); QVERIFY(!render(queues).isNull()); QVERIFY(!render(quality).isNull());
    }

};
int runGaugesTests() { GaugesTests checks; char name[]="basewidgets.Gauges"; char* args[]={name,nullptr}; return QTest::qExec(&checks,1,args); }
#include "TestGauges.moc"

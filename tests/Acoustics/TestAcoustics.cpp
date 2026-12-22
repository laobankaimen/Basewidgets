#include "../support/TestSupport.h"

class AcousticsTests : public QObject {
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
    void acousticFftNormalization()
    {
        constexpr int n=1024; const double pi=std::acos(-1.);
        QVector<double> samples(n);
        for(int i=0;i<n;++i) samples[i]=.5*std::sin(2*pi*64*i/n);
        AcousticSpectrumFrame frame;
        QVERIFY(AcousticAnalysis::spectrum(samples,1024,&frame,AcousticUnit::FullScale,SpectrumScaling::Power,AcousticWindow::Rectangular));
        QVERIFY(frame.isValid()); QCOMPARE(frame.levelsDb.size(),513);
        QVERIFY(std::abs(frame.linearPower[64]-.125)<1e-12);
        QVERIFY(std::abs(frame.levelsDb[64]-10*std::log10(.125))<1e-9);
        for(auto window:{AcousticWindow::Rectangular,AcousticWindow::Hann}) {
            QVERIFY(AcousticAnalysis::spectrum(samples,1024,&frame,AcousticUnit::FullScale,SpectrumScaling::PowerSpectralDensity,window));
            QVERIFY(std::abs(AcousticAnalysis::bandPowerDb(frame,0,512)-10*std::log10(.125))<1e-9);
        }
        // A different FFT/bin width changes PSD bin heights but not integrated tone power.
        samples.resize(512); for(int i=0;i<512;++i) samples[i]=.5*std::sin(2*pi*64*i/1024);
        QVERIFY(AcousticAnalysis::spectrum(samples,1024,&frame));
        QVERIFY(std::abs(AcousticAnalysis::bandPowerDb(frame,0,512)-10*std::log10(.125))<1e-9);
        samples.fill(.5,1024);
        QVERIFY(AcousticAnalysis::spectrum(samples,1024,&frame,AcousticUnit::FullScale,SpectrumScaling::Power,AcousticWindow::Rectangular,false));
        QVERIFY(std::abs(frame.linearPower[0]-.25)<1e-12); // DC is not doubled
        for(int i=0;i<1024;++i) samples[i]=(i%2 ? -.5 : .5);
        QVERIFY(AcousticAnalysis::spectrum(samples,1024,&frame,AcousticUnit::FullScale,SpectrumScaling::Power,AcousticWindow::Rectangular,false));
        QVERIFY(std::abs(frame.linearPower[512]-.25)<1e-12); // Nyquist is not doubled
        const AcousticSpectrumFrame saved=frame;
        samples[0]=std::numeric_limits<double>::quiet_NaN(); QString error;
        QVERIFY(!AcousticAnalysis::spectrum(samples,1024,&frame,AcousticUnit::FullScale,SpectrumScaling::Power,AcousticWindow::Hann,true,-160,&error));
        QVERIFY(!error.isEmpty()); QCOMPARE(frame.linearPower,saved.linearPower);
        QVERIFY(!AcousticAnalysis::spectrum(QVector<double>(1000,0),1024,&frame));
        QVERIFY(!AcousticAnalysis::spectrum(QVector<double>(1024,0),0,&frame));
    }
    void acousticCalibrationAndStatistics()
    {
        QVector<double> samples(1024); const double pi=std::acos(-1.);
        for(int i=0;i<samples.size();++i) samples[i]=.5*std::sin(2*pi*64*i/1024);
        QVector<double> pressure;
        QVERIFY(AcousticAnalysis::scaleToMicroPascals(samples,100000,&pressure));
        AcousticSpectrumFrame normalized,calibrated;
        QVERIFY(AcousticAnalysis::spectrum(samples,1024,&normalized));
        QVERIFY(AcousticAnalysis::spectrum(pressure,1024,&calibrated,AcousticUnit::MicroPascal));
        QVERIFY(std::abs(AcousticAnalysis::bandPowerDb(calibrated,0,512)-AcousticAnalysis::bandPowerDb(normalized,0,512)-100)<1e-9);
        QVERIFY(calibrated.levelLabel().contains("μPa²/Hz")); QVERIFY(normalized.levelLabel().contains("dBFS/Hz"));
        const auto prior=pressure; QVERIFY(!AcousticAnalysis::scaleToMicroPascals(samples,0,&pressure)); QCOMPARE(pressure,prior);
        const auto stats=AcousticAnalysis::statistics({-1,-.5,0,.5,1,std::numeric_limits<double>::quiet_NaN()});
        QCOMPARE(stats.validCount,5); QCOMPARE(stats.invalidCount,1); QCOMPARE(stats.clippedCount,2);
        QCOMPARE(stats.mean,0.); QVERIFY(std::abs(stats.rms-std::sqrt(.5))<1e-12);
        const auto silence=AcousticAnalysis::statistics({0,0,0}); QVERIFY(silence.valid()); QVERIFY(std::isinf(silence.rmsDb) && silence.rmsDb<0);
        QVERIFY(!AcousticAnalysis::statistics({std::numeric_limits<double>::infinity()}).valid());
        const auto huge=AcousticAnalysis::statistics({1e300,-1e300}); QVERIFY(std::isfinite(huge.rms)); QCOMPARE(huge.mean,0.);
    }

};
int runAcousticsTests() { AcousticsTests checks; char name[]="basewidgets.Acoustics"; char* args[]={name,nullptr}; return QTest::qExec(&checks,1,args); }
#include "TestAcoustics.moc"

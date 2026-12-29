#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Core/MultiScreenWorkspace.h>
#include <basewidgets/Core/WindowPlacement.h>
#include <QApplication>
#include <QEvent>
#include <QLayout>
#include <QScreen>
#include <QSettings>
#include <QTimer>
#include <QWidget>
#include <QWindow>

namespace basewidgets {
QScreen* UiScaleManager::screenFor(const QWidget* widget)
{
    if (widget) {
        const auto* top=widget->window();
        if (auto* handle=top->windowHandle())
            if (handle->screen()) return handle->screen();
        if (top->testAttribute(Qt::WA_Moved)) return WindowPlacement::screenFor(top);
        if (top->parentWidget()) return screenFor(top->parentWidget());
    }
    return QGuiApplication::primaryScreen();
}

namespace {
QFont scaledFont(QFont font,qreal factor)
{
    if (factor==1.) return font;
    if (font.pixelSize()>0) font.setPixelSize(qMax(1,qRound(font.pixelSize()*factor)));
    else if (font.pointSizeF()>0) font.setPointSizeF(font.pointSizeF()*factor);
    return font;
}

QString preference(const QString& key) { return QStringLiteral("UiScale/screens/")+key; }
}

UiScaleManager* UiScaleManager::instance()
{
    static QPointer<UiScaleManager> manager;
    if (!manager) {
        manager=new UiScaleManager(qApp);
        manager->refresh();
    }
    return manager;
}

UiScaleManager::UiScaleManager(QObject* parent) : QObject(parent),m_baseFont(QApplication::font())
{
    for (auto* screen : qApp->screens()) watch(screen);
    connect(qApp,&QGuiApplication::screenAdded,this,[this](QScreen* screen) {
        watch(screen);
        scheduleRefresh();
    });
    connect(qApp,&QGuiApplication::screenRemoved,this,&UiScaleManager::scheduleRefresh);
    connect(qApp,&QGuiApplication::primaryScreenChanged,this,&UiScaleManager::scheduleRefresh);
    qApp->installEventFilter(this);
}

void UiScaleManager::watch(QScreen* screen)
{
    if (m_keys.contains(screen)) return;
    m_keys.insert(screen,MultiScreenWorkspace::screenKey(screen));
    // screenRemoved 在窗口迁移前发出，保留身份直到 QScreen 真正销毁。
    connect(screen,&QObject::destroyed,this,[this,screen] { m_keys.remove(screen); });
    connect(screen,&QScreen::geometryChanged,this,&UiScaleManager::scheduleRefresh);
    connect(screen,&QScreen::availableGeometryChanged,this,&UiScaleManager::scheduleRefresh);
    connect(screen,&QScreen::logicalDotsPerInchChanged,this,&UiScaleManager::scheduleRefresh);
}

qreal UiScaleManager::recommendedScale(const QSize& logical)
{
    const int longer=qMax(logical.width(),logical.height());
    const int shorter=qMin(logical.width(),logical.height());
    return qBound(1.,qMin(longer/2560.,shorter/1440.),2.);
}

QString UiScaleManager::key(const QWidget* widget) const
{
    return m_keys.value(screenFor(widget));
}

qreal UiScaleManager::factorFor(QScreen* screen) const
{
    if (!screen) return 1.;
    const auto it=m_overrides.constFind(m_keys.value(screen));
    return it==m_overrides.cend() ? recommendedScale(screen->size()) : it.value();
}

qreal UiScaleManager::scaleFactor(const QWidget* widget) const
{
    return widget ? factorFor(screenFor(widget)) : m_factor;
}

void UiScaleManager::setSettings(QSettings* settings)
{
    m_settings=settings;
    m_overrides.clear();
    if (settings) {
        settings->beginGroup(QStringLiteral("UiScale/screens"));
        for (const auto& id : settings->childKeys()) {
            const auto factor=settings->value(id).toDouble();
            if (factor>=0.9 && factor<=2.) m_overrides.insert(id,factor);
        }
        settings->endGroup();
    }
    refresh();
}

bool UiScaleManager::isAutoScaleEnabled(const QWidget* widget) const
{
    return !m_overrides.contains(key(widget));
}

bool UiScaleManager::setScaleFactor(qreal factor)
{
    return setScaleFactor(factor,nullptr);
}

bool UiScaleManager::setScaleFactor(qreal factor,const QWidget* widget)
{
    const auto id=key(widget);
    if (id.isEmpty() || !(factor>=0.9 && factor<=2.)) return false;
    if (qFuzzyCompare(m_overrides.value(id),factor)) return true;
    m_overrides.insert(id,factor);
    if (m_settings) m_settings->setValue(preference(id),factor);
    refresh();
    return true;
}

void UiScaleManager::setAutoScaleEnabled(bool enabled,const QWidget* widget)
{
    if (enabled) resetScale(widget);
    else setScaleFactor(scaleFactor(widget),widget);
}

void UiScaleManager::resetScale(const QWidget* widget)
{
    const auto id=key(widget);
    if (!m_overrides.remove(id)) return;
    if (m_settings) m_settings->remove(preference(id));
    refresh();
}

bool UiScaleManager::eventFilter(QObject* object,QEvent* event)
{
    if (event->type()==QEvent::Show || event->type()==QEvent::ScreenChangeInternal) {
        auto* widget=qobject_cast<QWidget*>(object);
        if (widget && widget->isWindow()) {
            if (auto* handle=widget->windowHandle())
                connect(handle,&QWindow::screenChanged,this,&UiScaleManager::scheduleRefresh,Qt::UniqueConnection);
            if (event->type()==QEvent::ScreenChangeInternal || scaleFactor(widget)!=m_factor ||
                m_originalFonts.contains(widget)) scheduleRefresh();
        }
    }
    return false;
}

void UiScaleManager::forgetWindow(QObject* object)
{
    m_originalFonts.remove(object);
}

void UiScaleManager::scheduleRefresh()
{
    if (m_pending) return;
    m_pending=true;
    QTimer::singleShot(0,this,[this] { m_pending=false; refresh(); });
}

void UiScaleManager::refresh()
{
    const qreal next=factorFor(qApp->primaryScreen());
    const bool changed=!qFuzzyCompare(next,m_factor);
    if (m_factor==1.) m_baseFont=QApplication::font();
    m_factor=next;
    if (changed) QApplication::setFont(scaledFont(m_baseFont,next));

    // 主屏沿用应用字体。仅为比例不同的窗口覆盖字号，移回后恢复原有继承关系。
    for (auto* top : QApplication::topLevelWidgets()) {
        const qreal factor=scaleFactor(top);
        if (qFuzzyCompare(factor,next)) {
            if (m_originalFonts.contains(top)) {
                disconnect(top,&QObject::destroyed,this,&UiScaleManager::forgetWindow);
                top->setFont(m_originalFonts.take(top));
            }
            continue;
        }
        if (!m_originalFonts.contains(top)) {
            m_originalFonts.insert(top,top->font());
            connect(top,&QObject::destroyed,this,&UiScaleManager::forgetWindow);
        }
        QFont font=m_originalFonts.value(top);
        const auto scaled=scaledFont(m_baseFont,factor);
        if (scaled.pixelSize()>0) font.setPixelSize(scaled.pixelSize());
        else font.setPointSizeF(scaled.pointSizeF());
        top->setFont(font);
    }
    if (changed) emit scaleFactorChanged(next);
    emit metricsChanged();
    for (auto* widget : QApplication::allWidgets()) {
        if (auto* layout=widget->layout()) layout->invalidate();
        widget->updateGeometry();
        widget->update();
    }
}
}

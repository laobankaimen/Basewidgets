/*
 * Author: zhoutao@zkhx.com
 * Date: 2025-12-25
 */
#include <basewidgets/Inputs/DateRangePicker.h>
#include <basewidgets/Inputs/DatePicker.h>
#include <basewidgets/Inputs/TimePicker.h>
#include <basewidgets/Inputs/ComboBox.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <QGridLayout>
#include <QCalendarWidget>
#include <QSignalBlocker>
#include <QEvent>
#include <QLabel>
#include <basewidgets/Core/ThemeTokens.h>

using namespace acss;

namespace basewidgets {
namespace {
enum Preset { Today, Yesterday, LastWeek, LastMonth, ThisWeek, ThisMonth, PreviousMonth, ThisQuarter, Custom };

QDateTime wallClock(const QDate& date, const QTime& time, const QTimeZone& zone)
{
    const QDateTime result(date,time,zone);
    if (!result.isValid() || result.date()!=date || result.time()!=time) return {};
    // 手动输入没有 UTC 偏移。检查切换前后是否有另一个时刻对应相同当地时间。
    for (int day:{-1,1}) {
        const int other=zone.offsetFromUtc(result.toUTC().addDays(day));
        const int delta=result.offsetFromUtc()-other;
        if (!delta) continue;
        const auto alternate=result.addSecs(delta);
        if (alternate.date()==date && alternate.time()==time) return {};
    }
    return result;
}

bool validRange(const QPair<QDateTime,QDateTime>& range)
{
    return range.first.isValid() && range.second.isValid();
}
}


DateRangePicker::DateRangePicker(QWidget* parent)
    : StyledWidget(parent)
{
    setStyleManager(StyleManagerAdapter::instance());
    m_layout = new QGridLayout(this);
    m_start = new DatePicker(this);
    m_end = new DatePicker(this);
    m_presets = new ComboBox(this);
    m_zoneCombo = new ComboBox(this);
    m_startTime = new TimePicker(this);
    m_endTime = new TimePicker(this);

    m_layout->setContentsMargins(0,0,0,0);
    m_layout->addWidget(m_start,0,0); m_layout->addWidget(m_end,0,1);
    m_layout->addWidget(m_startTime,1,0); m_layout->addWidget(m_endTime,1,1);
    m_layout->addWidget(m_presets,2,0); m_layout->addWidget(m_zoneCombo,2,1);
    m_error = new QLabel(this);
    m_error->setWordWrap(true);
    m_error->setTextFormat(Qt::PlainText);
    m_error->hide();
    m_layout->addWidget(m_error,3,0,1,2);
    setTabOrder(m_start,m_end);
    setTabOrder(m_end,m_startTime);
    setTabOrder(m_startTime,m_endTime);
    setTabOrder(m_endTime,m_presets);
    setTabOrder(m_presets,m_zoneCombo);
    updateAccessibleNames();
    connect(ThemeTokens::instance(),&ThemeTokens::tokensChanged,this,[this] {
        QPalette palette=m_error->palette();
        palette.setColor(QPalette::WindowText,ThemeTokens::instance()->danger());
        m_error->setPalette(palette);
    });
    QPalette palette=m_error->palette();
    palette.setColor(QPalette::WindowText,ThemeTokens::instance()->danger());
    m_error->setPalette(palette);

    rebuildPresets();
    // 默认时区列表（常用 + 示例）
    updateTimeZoneCombo({"本地时区", "UTC", "Asia/Shanghai", "Asia/Tokyo", "Europe/London", "Europe/Berlin", "America/Los_Angeles", "America/New_York"});
    connect(m_presets, QOverload<int>::of(&ComboBox::currentIndexChanged), this, [this](int index){
        if (index>=0) applyPreset(m_presets->itemData(index).toInt());
    });
    connect(m_start,&QDateEdit::dateChanged,this,[this] { notifyRangeChanged(true); });
    connect(m_end,&QDateEdit::dateChanged,this,[this] { notifyRangeChanged(false); });
    connect(m_startTime,&QTimeEdit::timeChanged,this,[this] { if (m_includeTime) notifyRangeChanged(true); });
    connect(m_endTime,&QTimeEdit::timeChanged,this,[this] { if (m_includeTime) notifyRangeChanged(false); });
    connect(m_zoneCombo,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int index) {
        setTimeZone(QTimeZone(m_zoneCombo->itemData(index).toByteArray()));
    });
    setIncludeTime(false);
    setFirstDayOfWeek(m_firstDay);
    applyPreset(Today);
}

DateRangePicker::DateRangePicker(acss::QtAdvancedStylesheet* manager, QWidget* parent)
    : DateRangePicker(parent)
{
    setStyleManager(manager ? manager : StyleManagerAdapter::instance());
}

DateRangePicker::~DateRangePicker() = default;

void DateRangePicker::setStyleManager(acss::QtAdvancedStylesheet* manager)
{
    if (m_manager == manager) return;
    m_manager = manager;
    attachToManager();
}

void DateRangePicker::attachToManager()
{
    if (!m_manager) return;
    // 组件级不再连接样式变更信号；应用级统一管理
}

void DateRangePicker::onStylesheetChanged()
{
    // 统一在应用级进行样式更新；此处不再单独处理
}

void DateRangePicker::applyStylesheet()
{
    // 清空组件级样式应用，改为应用级统一管理
}

void DateRangePicker::setPresetRangesEnabled(bool enabled)
{
    m_presetsEnabled = enabled;
    m_presets->setVisible(enabled);
    if (enabled && m_presets->count() == 0) rebuildPresets();
}

void DateRangePicker::setTimeZone(const QTimeZone& zone)
{
    if (!zone.isValid() || m_zone==zone) {
        syncZoneCombo();
        return;
    }
    const auto selected = rangeInZone(zone);
    if (!validRange(selected) || selected.second<selected.first) {
        syncZoneCombo();
        setRangeError(true);
        return;
    }
    m_zone = zone;
    m_committed=selected;
    syncZoneCombo();
    setRangeError(false);
    emit rangeChanged(selected.first,selected.second);
}

QPair<QDateTime,QDateTime> DateRangePicker::rangeInZone(const QTimeZone& zone) const
{
    auto endpoint=[&](const QDate& date,const QTime& time,const QDateTime& previous) {
        const auto local=m_includeTime ? time : QTime(0,0);
        if (previous.isValid() && zone==previous.timeZone() && date==previous.date() && local==previous.time())
            return previous;
        return wallClock(date,local,zone);
    };
    return {endpoint(m_start->date(),m_startTime->time(),m_committed.first),
            endpoint(m_end->date(),m_endTime->time(),m_committed.second)};
}

QPair<QDateTime,QDateTime> DateRangePicker::range() const
{
    return m_committed;
}

void DateRangePicker::rememberRange(int preset)
{
    m_validStartDate=m_start->date(); m_validEndDate=m_end->date();
    m_validStartTime=m_startTime->time(); m_validEndTime=m_endTime->time();
    m_validPreset=preset;
    const QSignalBlocker block(m_presets);
    m_presets->setCurrentIndex(m_presets->findData(preset));
    setRangeError(false);
}

void DateRangePicker::restoreEditors()
{
    const QSignalBlocker a(m_start), b(m_end), c(m_startTime), d(m_endTime), preset(m_presets);
    m_start->setDate(m_validStartDate); m_end->setDate(m_validEndDate);
    m_startTime->setTime(m_validStartTime); m_endTime->setTime(m_validEndTime);
    m_presets->setCurrentIndex(m_presets->findData(m_validPreset));
    setRangeError(true);
}

void DateRangePicker::setRange(const QDateTime& start, const QDateTime& end)
{
    if (!start.isValid() || !end.isValid()) return;
    QDateTime first = start.toTimeZone(m_zone), last = end.toTimeZone(m_zone);
    if (last<first) qSwap(first,last);
    const QSignalBlocker a(m_start), b(m_end), c(m_startTime), d(m_endTime);
    m_start->setDate(first.date()); m_end->setDate(last.date());
    m_startTime->setTime(first.time()); m_endTime->setTime(last.time());
    const auto selected=m_includeTime ? qMakePair(first,last) : rangeInZone(m_zone);
    if (!validRange(selected) || selected.second<selected.first
        || (m_includeTime && (m_startTime->time()!=first.time() || m_endTime->time()!=last.time()))
        || m_start->date()!=first.date() || m_end->date()!=last.date()) {
        restoreEditors();
        return;
    }
    m_committed=selected;
    rememberRange(Custom);
    emit rangeChanged(selected.first,selected.second);
}

void DateRangePicker::notifyRangeChanged(bool startEdited)
{
    const auto selected = rangeInZone(m_zone);
    if (!validRange(selected)) {
        restoreEditors();
        return;
    }
    if (selected.second<selected.first) {
        const auto endpoint = startEdited ? selected.first : selected.second;
        setRange(endpoint,endpoint);
    } else {
        m_committed=selected;
        rememberRange(Custom);
        emit rangeChanged(selected.first,selected.second);
    }
}

void DateRangePicker::rebuildPresets()
{
    const QSignalBlocker block(m_presets);
    m_presets->clear();
    const QStringList labels={tr("今天"),tr("昨天"),tr("近7天"),tr("近30天"),tr("本周"),tr("本月"),tr("上月"),tr("本季度"),tr("自定义")};
    for (int i=0;i<labels.size();++i) m_presets->addItem(labels.at(i),i);
    m_presets->setCurrentIndex(m_presets->findData(m_validPreset));
}

void DateRangePicker::applyPreset(int presetKey)
{
    if (presetKey==Custom) {
        m_validPreset=Custom;
        return;
    }
    const QDate today = QDateTime::currentDateTimeUtc().toTimeZone(m_zone).date();
    QDate startDate = today;
    QDate endDate = today;
    switch (presetKey) {
    case Yesterday: startDate=endDate=today.addDays(-1); break;
    case LastWeek: startDate=today.addDays(-6); break;
    case LastMonth: startDate=today.addDays(-29); break;
    case ThisWeek: {
        int delta = static_cast<int>(m_firstDay) - today.dayOfWeek();
        if (delta>0) delta-=7;
        startDate=today.addDays(delta);
        endDate=startDate.addDays(6);
        break;
    }
    case ThisMonth:
        startDate=QDate(today.year(),today.month(),1);
        endDate=startDate.addMonths(1).addDays(-1);
        break;
    case PreviousMonth:
        endDate=QDate(today.year(),today.month(),1).addDays(-1);
        startDate=QDate(endDate.year(),endDate.month(),1);
        break;
    case ThisQuarter:
        startDate=QDate(today.year(),((today.month()-1)/3)*3+1,1);
        endDate=startDate.addMonths(3).addDays(-1);
        break;
    default: break;
    }
    const auto first=wallClock(startDate,QTime(0,0),m_zone);
    const auto last=wallClock(endDate,QTime(0,0),m_zone);
    if (!first.isValid() || !last.isValid()) {
        restoreEditors();
        return;
    }
    const QSignalBlocker a(m_start), b(m_end), c(m_startTime), d(m_endTime);
    m_start->setDate(startDate); m_end->setDate(endDate);
    m_startTime->setTime(QTime(0,0)); m_endTime->setTime(QTime(0,0));
    m_committed={first,last};
    rememberRange(presetKey);
    const auto selected=range();
    emit rangeChanged(selected.first,selected.second);
}

void DateRangePicker::setIncludeTime(bool enabled)
{
    if (m_includeTime==enabled) {
        m_startTime->setVisible(enabled);
        m_endTime->setVisible(enabled);
        return;
    }
    m_includeTime=enabled;
    const auto selected=rangeInZone(m_zone);
    if (!validRange(selected) || selected.second<selected.first) {
        m_includeTime=!enabled;
        setRangeError(true);
        return;
    }
    m_startTime->setVisible(enabled);
    m_endTime->setVisible(enabled);
    notifyRangeChanged(true);
}

void DateRangePicker::setRangeError(bool error)
{
    const QString text=error ? tr("当地时间不存在、重复或范围无效，请调整日期或时间。") : QString();
    m_error->setText(text);
    m_error->setVisible(error);
    m_start->setAccessibleDescription(text); m_end->setAccessibleDescription(text);
    m_startTime->setAccessibleDescription(text); m_endTime->setAccessibleDescription(text);
    m_zoneCombo->setAccessibleDescription(text);
}

void DateRangePicker::updateAccessibleNames()
{
    m_start->setAccessibleName(tr("开始日期")); m_end->setAccessibleName(tr("结束日期"));
    m_startTime->setAccessibleName(tr("开始时间")); m_endTime->setAccessibleName(tr("结束时间"));
    m_presets->setAccessibleName(tr("日期范围预设")); m_zoneCombo->setAccessibleName(tr("时区"));
}

void DateRangePicker::changeEvent(QEvent* event)
{
    StyledWidget::changeEvent(event);
    if (event->type()==QEvent::LanguageChange && m_error) {
        rebuildPresets();
        updateTimeZoneCombo(m_zoneIds);
        updateAccessibleNames();
        setRangeError(!m_error->isHidden());
    }
}

void DateRangePicker::setFirstDayOfWeek(Qt::DayOfWeek day)
{
    m_firstDay = day;
    if (m_start->calendarWidget()) m_start->calendarWidget()->setFirstDayOfWeek(day);
    if (m_end->calendarWidget()) m_end->calendarWidget()->setFirstDayOfWeek(day);
}

void DateRangePicker::setTimeZones(const QStringList& ids)
{
    updateTimeZoneCombo(ids);
}

void DateRangePicker::updateTimeZoneCombo(const QStringList& ids)
{
    m_zoneIds=ids;
    const QSignalBlocker block(m_zoneCombo);
    m_zoneCombo->clear();
    for (const QString& id : m_zoneIds) {
        const bool local=id==QStringLiteral("本地时区");
        const QTimeZone zone=local?QTimeZone::systemTimeZone():QTimeZone(id.toUtf8());
        if (zone.isValid()) m_zoneCombo->addItem(local?tr("本地时区"):id,zone.id());
    }
    syncZoneCombo();
}

void DateRangePicker::syncZoneCombo()
{
    const QSignalBlocker block(m_zoneCombo);
    int index=m_zoneCombo->findData(m_zone.id());
    if (index<0) {
        m_zoneCombo->addItem(QString::fromUtf8(m_zone.id()),m_zone.id());
        index=m_zoneCombo->count()-1;
    }
    m_zoneCombo->setCurrentIndex(index);
}

} // namespace basewidgets

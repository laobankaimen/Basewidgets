#pragma once
#include <basewidgets/Core/StyledWidget.h>
#include <QVector>

namespace basewidgets {
class ACSS_UI_EXPORT MetricCard : public StyledWidget {
    Q_OBJECT
public:
    enum class Symbol { Documents, Pie, Pulse, Layers };
    Q_ENUM(Symbol)
    explicit MetricCard(QWidget* parent=nullptr);
    void setMetric(const QString& title, const QString& value, const QString& unit,
                   const QString& detail, Symbol symbol);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
protected:
    void paintEvent(QPaintEvent*) override;
private:
    QString m_title, m_value, m_unit, m_detail;
    Symbol m_symbol=Symbol::Documents;
};

class ACSS_UI_EXPORT DistributionRing : public StyledWidget {
    Q_OBJECT
public:
    struct Slice { QString label; double value; };
    explicit DistributionRing(QWidget* parent=nullptr);
    // Reject invalid values and over-allocation without changing the current snapshot.
    bool setDistribution(double total, const QVector<Slice>& slices, const QString& unit,
                         const QString& caption);
    double percent() const { return m_percent; }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
protected:
    void paintEvent(QPaintEvent*) override;
private:
    QVector<Slice> m_slices;
    QString m_unit, m_caption;
    double m_total=0, m_percent=0;
};
}

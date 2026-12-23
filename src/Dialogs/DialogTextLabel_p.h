#pragma once
#include <QLabel>
#include <QPainter>
#include <QStyle>
#include <QScrollArea>
#include <QScrollBar>
#include <QKeyEvent>
#include <QLayout>

namespace basewidgets {

// Plain-text prompt with wrapping even within a single long identifier.
// Keep QLabel's buddy/shortcut and text accessibility contracts.
class DialogTextLabel : public QLabel {
public:
    explicit DialogTextLabel(const QString& text, QWidget* parent=nullptr)
        : QLabel(text,parent)
    {
        setTextFormat(Qt::PlainText);
        setWordWrap(true);
        setAlignment(Qt::AlignLeading | Qt::AlignTop);
        auto policy=sizePolicy();
        policy.setHorizontalPolicy(QSizePolicy::Ignored);
        policy.setHeightForWidth(true);
        setSizePolicy(policy);
    }

    int heightForWidth(int width) const override
    {
        return qMax(fontMetrics().height(),fontMetrics().boundingRect(
                    QRect(0,0,qMax(1,width),QWIDGETSIZE_MAX),textFlags(),text()).height());
    }
    QSize sizeHint() const override { return QSize(360,heightForWidth(360)); }
    QSize minimumSizeHint() const override { return QSize(0,fontMetrics().height()); }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setPen(palette().color(isEnabled()?QPalette::Active:QPalette::Disabled,QPalette::WindowText));
        painter.drawText(contentsRect(),textFlags(),text());
    }
private:
    int textFlags() const
    {
        const int mnemonic = buddy() ? Qt::TextShowMnemonic : 0;
        return int(QStyle::visualAlignment(layoutDirection(),alignment())) | Qt::TextWrapAnywhere | mnemonic;
    }
};

class DialogPromptScrollArea : public QScrollArea {
public:
    explicit DialogPromptScrollArea(QWidget* parent=nullptr) : QScrollArea(parent) {}

    QSize sizeHint() const override
    {
        if (!widget()) return QScrollArea::sizeHint();
        // Ignored-width labels may provide a tiny layout hint. Measure at a
        // readable prompt width, otherwise short text is measured as many lines.
        const int width = qMax(360, widget()->sizeHint().width());
        const int height = widget()->hasHeightForWidth()
            ? widget()->heightForWidth(width) : widget()->sizeHint().height();
        return QSize(width + frameWidth()*2,
                     qBound(minimumHeight(), height + frameWidth()*2, maximumHeight()));
    }
protected:
    void keyPressEvent(QKeyEvent* event) override
    {
        if (event->key()==Qt::Key_Home || event->key()==Qt::Key_End) {
            auto* bar=verticalScrollBar();
            bar->setValue(event->key()==Qt::Key_Home ? bar->minimum() : bar->maximum());
            event->accept();
            return;
        }
        QScrollArea::keyPressEvent(event);
    }
};
}

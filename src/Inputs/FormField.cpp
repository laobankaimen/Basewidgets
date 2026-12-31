#include <basewidgets/Inputs/FormField.h>
#include <basewidgets/Inputs/Label.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <QEvent>
#include <QHBoxLayout>
#include <QPalette>
#include <QVBoxLayout>
#include <QPainter>
#include <QStyle>
#include <QTextLayout>
#include <QMouseEvent>
#include <QtMath>

namespace basewidgets {
namespace {
// QLabel 的 WordWrap 会以最长单词为最小宽度。保留其原始文本、buddy 和复制接口，
// 在宽度不足时用同一份行布局计算高度、绘制和定位鼠标选区。
class FieldLabel final : public Label {
public:
    explicit FieldLabel(QWidget* parent) : Label(parent) {}
    QSize minimumSizeHint() const override { return {0,fontMetrics().height()}; }
    QSize sizeHint() const override {
        const int w=qMin(Label::sizeHint().width(),fontMetrics().averageCharWidth()*48);
        return {w,heightForWidth(w)};
    }
    int heightForWidth(int w) const override {
        if (!needsWrap(w)) return Label::heightForWidth(w);
        QTextLayout lines;
        return layoutText(lines,w);
    }
protected:
    void paintEvent(QPaintEvent* event) override {
        if (!needsWrap(width())) { Label::paintEvent(event); return; }
        QPainter painter(this);
        painter.setPen(palette().color(QPalette::WindowText));
        QTextLayout lines;
        layoutText(lines,width());
        QVector<QTextLayout::FormatRange> selection;
        if (hasSelectedText()) {
            QTextCharFormat format;
            format.setForeground(palette().highlightedText()); format.setBackground(palette().highlight());
            selection.append({selectionStart(),selectedText().size(),format});
        }
        lines.draw(&painter,{},selection);
    }
    void mousePressEvent(QMouseEvent* e) override {
        if (!needsWrap(width()) || e->button()!=Qt::LeftButton || !(textInteractionFlags()&Qt::TextSelectableByMouse)) {
            Label::mousePressEvent(e); return;
        }
        m_anchor=cursorAt(e->pos()); setSelection(m_anchor,0);
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        if (m_anchor<0) { Label::mouseMoveEvent(e); return; }
        const int pos=cursorAt(e->pos()); setSelection(qMin(m_anchor,pos),qAbs(pos-m_anchor));
    }
    void mouseReleaseEvent(QMouseEvent* e) override {
        if (m_anchor<0) Label::mouseReleaseEvent(e);
        m_anchor=-1;
    }
private:
    bool needsWrap(int w) const { return w<Label::minimumSizeHint().width(); }
    int layoutText(QTextLayout& lines,int w) const {
        QString value=text(); value.replace('\n',QChar::LineSeparator);
        if (buddy()) {
            // 显示文本去掉助记键标记，QLabel 仍负责注册快捷键。
            QVector<QTextLayout::FormatRange> shortcuts;
            for (int i=0;i+1<value.size();++i) {
                if (value[i]!='&') continue;
                value.remove(i,1);
                if (value[i]=='&' || !style()->styleHint(QStyle::SH_UnderlineShortcut,nullptr,this)) continue;
                QTextCharFormat underline; underline.setFontUnderline(true);
                shortcuts.append({i,1,underline});
            }
            lines.setFormats(shortcuts);
        }
        lines.setText(value); lines.setFont(font());
        QTextOption option; option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        option.setTextDirection(layoutDirection()); option.setAlignment(Qt::AlignLeading);
        lines.setTextOption(option);
        qreal y=0;
        lines.beginLayout();
        for (;;) {
            auto line=lines.createLine(); if (!line.isValid()) break;
            line.setLineWidth(qMax(1,w)); line.setPosition({0,y}); y+=line.height();
        }
        lines.endLayout();
        return qMax(fontMetrics().height(),qCeil(y));
    }
    int cursorAt(const QPoint& point) const {
        QTextLayout lines; layoutText(lines,width());
        for (int i=0;i<lines.lineCount();++i) {
            const auto line=lines.lineAt(i);
            if (point.y()<line.y()+line.height()) return line.xToCursor(point.x());
        }
        return text().size();
    }
    int m_anchor=-1;
};

void setTextColor(QWidget* widget, const QColor& color)
{
    if (!widget) return;
    QPalette palette = widget->palette();
    palette.setColor(QPalette::Active, QPalette::WindowText, color);
    palette.setColor(QPalette::Inactive, QPalette::WindowText, color);
    palette.setColor(QPalette::Disabled, QPalette::WindowText, color);
    widget->setPalette(palette);
}
}

FormField::FormField(QWidget* parent) : QWidget(parent)
{
    init();
}

FormField::FormField(const QString& label, QWidget* field, QWidget* parent) : QWidget(parent)
{
    init();
    setLabel(label);
    setField(field);
}

FormField::~FormField() = default;

void FormField::init()
{
    setObjectName("FormField");
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(4);

    auto* header = new QHBoxLayout;
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(4);
    m_label = new FieldLabel(this);
    m_label->setObjectName("FormFieldLabel");
    m_label->setTextFormat(Qt::PlainText);
    m_label->setWordWrap(true);
    m_required = new Label(QStringLiteral("*"), this);
    m_required->setObjectName("FormFieldRequired");
    m_required->setAccessibleName(tr("必填"));
    m_required->hide();
    header->addWidget(m_label);
    header->addWidget(m_required);
    header->addStretch();
    root->addLayout(header);

    m_fieldHost = new QWidget(this);
    m_fieldHost->setObjectName("FormFieldHost");
    auto* fieldLayout = new QVBoxLayout(m_fieldHost);
    fieldLayout->setContentsMargins(0, 0, 0, 0);
    fieldLayout->setSpacing(0);
    root->addWidget(m_fieldHost);

    m_hint = new FieldLabel(this);
    m_hint->setObjectName("FormFieldHint");
    m_hint->setTextFormat(Qt::PlainText);
    m_hint->setWordWrap(true);
    m_hint->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    m_hint->hide();
    root->addWidget(m_hint);

    connect(ThemeTokens::instance(), &ThemeTokens::tokensChanged, this, &FormField::updateColors);
    updateColors();
    updateHint();
}

void FormField::setField(QWidget* field)
{
    if (m_field == field) return;
    if (m_field) {
        if (auto* layout = m_fieldHost->layout()) layout->removeWidget(m_field);
        m_field->hide();
        m_field->deleteLater();
    }
    m_field = field;
    m_appliedAccessibleName.clear();
    m_errorDescriptionActive = false;
    m_previousDescription.clear();
    if (m_field) {
        m_field->setParent(m_fieldHost);
        m_fieldHost->layout()->addWidget(m_field);
        m_field->show();
        if (!m_error.isEmpty()) {
            m_previousDescription = m_field->accessibleDescription();
            m_field->setAccessibleDescription(m_error);
            m_errorDescriptionActive = true;
        }
    }
    updateAccessibility();
}

QWidget* FormField::field() const
{
    return m_field;
}

void FormField::setLabel(const QString& text)
{
    if (m_label->text() == text) return;
    m_label->setText(text);
    m_required->setVisible(isRequired() && !text.isEmpty() && !m_label->isHidden());
    updateAccessibility();
    emit labelChanged(text);
}

QString FormField::label() const
{
    return m_label->text();
}

void FormField::setLabelVisible(bool visible)
{
    m_label->setVisible(visible);
    m_required->setVisible(isRequired() && visible && !m_label->text().isEmpty());
    updateAccessibility();
}

bool FormField::isLabelVisible() const
{
    return !m_label->isHidden();
}

void FormField::setHelpText(const QString& text)
{
    if (m_helpText == text) return;
    m_helpText = text;
    updateHint();
    emit helpTextChanged(text);
}

QString FormField::helpText() const
{
    return m_helpText;
}

void FormField::setError(const QString& message)
{
    if (m_error == message) return;
    const QString previousError = m_error;
    const bool hadError = !m_error.isEmpty();
    m_error = message;
    if (m_field) {
        if (!hadError && !m_error.isEmpty()) {
            m_previousDescription = m_field->accessibleDescription();
            m_field->setAccessibleDescription(m_error);
            m_errorDescriptionActive = true;
        } else if (hadError && m_error.isEmpty()) {
            if (m_field->accessibleDescription() == previousError)
                m_field->setAccessibleDescription(m_previousDescription);
            m_previousDescription.clear();
            m_errorDescriptionActive = false;
        } else if (m_errorDescriptionActive) {
            if (m_field->accessibleDescription() != previousError)
                m_previousDescription = m_field->accessibleDescription();
            m_field->setAccessibleDescription(m_error);
        }
    }
    updateHint();
    emit errorChanged(m_error);
}

void FormField::clearError()
{
    setError(QString());
}

QString FormField::error() const
{
    return m_error;
}

bool FormField::hasError() const
{
    return !m_error.isEmpty();
}

void FormField::setRequired(bool required)
{
    if (m_required->property("required").toBool() == required) return;
    m_required->setProperty("required", required);
    m_required->setVisible(required && !m_label->text().isEmpty() && !m_label->isHidden());
    updateAccessibility();
    emit requiredChanged(required);
}

bool FormField::isRequired() const
{
    return m_required->property("required").toBool();
}

void FormField::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::EnabledChange) updateColors();
}

void FormField::updateHint()
{
    const QString text = m_error.isEmpty() ? m_helpText : m_error;
    m_hint->setText(text);
    m_hint->setVisible(!text.isEmpty());
    m_hint->setProperty("error", !m_error.isEmpty());
    m_hint->setAccessibleName(m_error.isEmpty() ? tr("帮助") : tr("错误"));
    updateColors();
}

void FormField::updateColors()
{
    auto* tokens = ThemeTokens::instance();
    const QColor labelColor = isEnabled() ? tokens->textPrimary() : tokens->textDisabled();
    setTextColor(m_label, labelColor);
    setTextColor(m_required, isEnabled() ? tokens->danger() : tokens->textDisabled());
    const QColor hintColor = !m_error.isEmpty() ? tokens->danger()
        : isEnabled() ? tokens->textSecondary() : tokens->textDisabled();
    setTextColor(m_hint, hintColor);
}

void FormField::updateAccessibility()
{
    m_label->setBuddy(m_field);
    if (!m_field) return;
    QString name;
    const QString text = m_label->text();
    for (int i=0; i<text.size(); ++i) {
        if (text.at(i) == QLatin1Char('&') && i+1 < text.size()) {
            if (text.at(i+1) == QLatin1Char('&')) name += text.at(++i);
        } else {
            name += text.at(i);
        }
    }
    if (!name.isEmpty() && isRequired()) name += tr("，必填");
    if (m_field->accessibleName().isEmpty() || m_field->accessibleName() == m_appliedAccessibleName) {
        m_field->setAccessibleName(name);
        m_appliedAccessibleName = name;
    }
}
} // namespace basewidgets

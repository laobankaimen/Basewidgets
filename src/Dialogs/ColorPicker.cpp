/*
 * Author: zhoutao@zkhx.com
 * Date: 2025-12-25
 */

#include "ColorPicker.h"
#include "ColorPickerControls_p.h"
#include <basewidgets/Dialogs/ColorPicker.h>

#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Containers/ResponsiveGridLayout.h>

#include <QColor>
#include <QPainterPath>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QButtonGroup>
#include <QPainter>
#include <QIcon>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QToolButton>
#include <QScreen>
#include <QCursor>
#include <QStyleOptionSlider>
#include <QWindow>
#include <QApplication>
#include <QTimer>
#include <QKeyEvent>
#include <QDebug>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

using namespace acss;

namespace basewidgets
{

QVector<QColor> ColorPickerWidget::s_customColors;

ColorPickerWidget::ColorPickerWidget(QWidget* parent, const QColor& initial)
    : QWidget(parent), m_color(initial)
{
    // Initialize custom colors if empty
    if (s_customColors.isEmpty()) {
        s_customColors = {
            QColor("#F44336"), QColor("#E91E63"), QColor("#9C27B0"), QColor("#673AB7"),
            QColor("#3F51B5"), QColor("#2196F3"), QColor("#03A9F4"), QColor("#00BCD4"),
            QColor("#009688"), QColor("#4CAF50"), QColor("#8BC34A"), QColor("#CDDC39"),
            QColor("#FFEB3B"), QColor("#FFC107"), QColor("#FF9800"), QColor("#FF5722")
        };
    }
    
    m_colorGroup = new QButtonGroup(this);
    m_colorGroup->setExclusive(true);

    setupUi(initial);
}

QColor ColorPickerWidget::currentColor() const
{
    return m_color;
}

void ColorPickerWidget::setupUi(const QColor& initial)
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->setSpacing(10);


    // 1. Color Area (S-V)
    m_svArea = new ColorArea(this);
    mainLayout->addWidget(m_svArea);

    // 2. Hue Slider
    m_hueSlider = new HueSlider(this);
    mainLayout->addWidget(m_hueSlider);

    // 3. Mode & Inputs
    m_inputContainer = new QWidget(this);
    auto* inputLayout = new QVBoxLayout(m_inputContainer);
    auto* modeLayout = new QHBoxLayout;
    inputLayout->addLayout(modeLayout);
    inputLayout->setContentsMargins(0, 0, 0, 0);
    inputLayout->setSpacing(8);

    m_modeCombo = new QComboBox(this);
    m_modeCombo->addItems({"RGB", "HEX"});
    m_modeCombo->setAccessibleName(tr("颜色输入格式"));
    modeLayout->addWidget(m_modeCombo);

    // RGB Inputs - Fix stretch
    m_rgbWidget = new QWidget(this);
    auto* rgbLayout = new ResponsiveGridLayout(m_rgbWidget,80,3);
    rgbLayout->setContentsMargins(0, 0, 0, 0);
    rgbLayout->setSpacing(5);
    
    auto createSpin = [&](QSpinBox** sp,const QString& channel,const QString& name) {
        *sp = new QSpinBox(this);
        (*sp)->setRange(0, 255);
        (*sp)->setAlignment(Qt::AlignCenter);
        (*sp)->setProperty("hideButton", QVariant(true));
        (*sp)->setButtonSymbols(QAbstractSpinBox::NoButtons);
        (*sp)->setPrefix(channel+QStringLiteral(" "));
        (*sp)->setAccessibleName(name);
        rgbLayout->addWidget(*sp);
    };
    createSpin(&m_rSpin,"R",tr("红色通道"));
    createSpin(&m_gSpin,"G",tr("绿色通道"));
    createSpin(&m_bSpin,"B",tr("蓝色通道"));
    
    inputLayout->addWidget(m_rgbWidget);

    // Hex Input - Fix stretch
    m_hexWidget = new QWidget(this);
    auto* hexLayout = new QHBoxLayout(m_hexWidget);
    hexLayout->setContentsMargins(0, 0, 0, 0);
    m_hexEdit = new QLineEdit(this);
    m_hexEdit->setAlignment(Qt::AlignCenter);
    m_hexEdit->setAccessibleName(tr("十六进制颜色"));
    hexLayout->addWidget(m_hexEdit);

    
    m_hexEdit->setObjectName("ColorPickerHex");
    inputLayout->addWidget(m_hexWidget);
    m_hexError=new QLabel(tr("请输入有效的十六进制颜色，例如 #26A69A。"),this);
    m_hexError->setWordWrap(true);
    m_hexError->hide();
    inputLayout->addWidget(m_hexError);
    m_hexWidget->setVisible(false);

    modeLayout->addStretch();

    // Screen Pick Button
    QPushButton* screenPickBtn = new QPushButton(this);
    //screenPickBtn->setIcon(QIcon::fromTheme("color-picker"));
    screenPickBtn->setText(tr("取色"));
    modeLayout->addWidget(screenPickBtn);

    mainLayout->addWidget(m_inputContainer);

    // 4. Recent Colors - Fix Vertical Alignment
    auto* recentLblRow = new QHBoxLayout();
    auto* recentLbl = new QLabel(tr("最近使用颜色"), this);
    recentLblRow->addWidget(recentLbl);
    recentLblRow->addStretch();
    
    auto* btnAdd = new QToolButton(this);
    btnAdd->setToolTip(tr("添加当前颜色"));
    btnAdd->setAccessibleName(btnAdd->toolTip());
    btnAdd->setAutoRaise(true);
    // Make button larger and text larger
    btnAdd->setFixedSize(30, 30);
    btnAdd->setIcon(QIcon("bwicon:buttons/square_plus.svg"));
    btnAdd->setProperty("iconOnly", QVariant(true));
    recentLblRow->addWidget(btnAdd);
    
    // Align text and button vertically center
    recentLblRow->setAlignment(Qt::AlignVCenter);
    mainLayout->addLayout(recentLblRow);

    m_recentColorsWidget = new QWidget(this);
    m_recentLayout = new ResponsiveGridLayout(m_recentColorsWidget,30,16);
    m_recentLayout->setContentsMargins(0, 0, 0, 0);
    m_recentLayout->setSpacing(4);
    // Align Center to center the color blocks

    mainLayout->addWidget(m_recentColorsWidget);

    rebuildRecentColors();

    // 5. Preset Colors - Fix Vertical Alignment
    auto* presetLbl = new QLabel(tr("系统预设颜色"), this);
    mainLayout->addWidget(presetLbl); // Default alignment usually fine, but can ensure
    
    auto* presetWidget = new QWidget(this);
    auto* presetLayout = new QVBoxLayout(presetWidget);
    presetLayout->setContentsMargins(0, 0, 0, 0);
    presetLayout->setSpacing(2);
    // Align Center to center the grid
    presetLayout->setAlignment(Qt::AlignHCenter | Qt::AlignTop); 
    createPresetColors(presetWidget, presetLayout);
    mainLayout->addWidget(presetWidget);
    

    // Connections
    connect(m_hueSlider, &QSlider::valueChanged, this, &ColorPickerWidget::updateFromHue);
    connect(m_svArea, &ColorArea::svChanged, this, &ColorPickerWidget::updateFromSV);
    
    connect(m_rSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ColorPickerWidget::updateFromRGB);
    connect(m_gSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ColorPickerWidget::updateFromRGB);
    connect(m_bSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ColorPickerWidget::updateFromRGB);
    
    connect(m_hexEdit, &QLineEdit::editingFinished, this, &ColorPickerWidget::updateFromHex);

    connect(m_modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int index){
        m_rgbWidget->setVisible(index == 0);
        m_hexWidget->setVisible(index == 1);
        updateInputs();
    });

    connect(btnAdd, &QToolButton::clicked, [this](){
        if (validateInput()) addRecentColor(m_color);
    });

    // Screen pick logic - System API Based
    auto* picker=new ScreenPicker(this);
    screenPickBtn->setObjectName("ColorPickerScreen");
    screenPickBtn->setAutoDefault(false);
    connect(screenPickBtn,&QPushButton::clicked,picker,&ScreenPicker::start);
    connect(picker,&ScreenPicker::colorPicked,this,[this](const QColor& c) {
        m_color=c;
        m_h=qMax(0,c.hue()); m_s=c.saturation(); m_v=c.value();
        QSignalBlocker b1(m_hueSlider), b2(m_svArea);
        m_hueSlider->setValue(m_h);
        m_svArea->setHue(m_h);
        m_svArea->setSV(m_s,m_v);
        updateInputs();
        emit colorChanged(m_color);
    });

    // 初始化滑块时不能把原色经 HSV 取整后写回。
    const QSignalBlocker hue(m_hueSlider), area(m_svArea);
    m_h = initial.hue(); if(m_h < 0) m_h = 0;
    m_s = initial.saturation();
    m_v = initial.value();
    
    m_hueSlider->setValue(m_h);
    m_svArea->setHue(m_h);
    m_svArea->setSV(m_s, m_v);
    
    updateInputs();
}

void ColorPickerWidget::updateFromHue(int h)
{
    m_h = h;
    m_svArea->setHue(h);
    m_color.setHsv(m_h, m_s, m_v);
    
    // Clear selection from presets
    if (m_colorGroup) {
        if (QAbstractButton* b = m_colorGroup->checkedButton()) {
            m_colorGroup->setExclusive(false);
            b->setChecked(false);
            m_colorGroup->setExclusive(true);
        }
    }

    updateInputs();
    emit colorChanged(m_color);
}

void ColorPickerWidget::updateFromSV(int s, int v)
{
    m_s = s;
    m_v = v;
    m_color.setHsv(m_h, m_s, m_v);
    
    // Clear selection
    if (m_colorGroup) {
        if (QAbstractButton* b = m_colorGroup->checkedButton()) {
            m_colorGroup->setExclusive(false);
            b->setChecked(false);
            m_colorGroup->setExclusive(true);
        }
    }

    updateInputs();
    emit colorChanged(m_color);
}

void ColorPickerWidget::updateFromRGB()
{
    QColor c(m_rSpin->value(), m_gSpin->value(), m_bSpin->value());
    if (c.isValid()) {
        m_color = c;
        m_h = c.hue(); if(m_h < 0) m_h = 0;
        m_s = c.saturation();
        m_v = c.value();
        
        // Block signals to prevent loop
        QSignalBlocker b1(m_hueSlider), b2(m_svArea);
        m_hueSlider->setValue(m_h);
        m_svArea->setHue(m_h);
        m_svArea->setSV(m_s, m_v);
        
        // Clear selection
        if (m_colorGroup) {
            if (QAbstractButton* b = m_colorGroup->checkedButton()) {
                m_colorGroup->setExclusive(false);
                b->setChecked(false);
                m_colorGroup->setExclusive(true);
            }
        }
        
        if (m_modeCombo->currentIndex() == 1) {
             m_hexEdit->setText(m_color.name(m_color.alpha()==255 ? QColor::HexRgb : QColor::HexArgb).toUpper());
        }
        
        emit colorChanged(m_color);
    }
}

bool ColorPickerWidget::validateInput()
{
    if (m_modeCombo->currentIndex()!=1) return true;
    updateFromHex();
    if (m_hexError->isHidden()) return true;
    m_hexEdit->setFocus();
    return false;
}

void ColorPickerWidget::updateFromHex()
{
    const QString text=m_hexEdit->text();
    const QColor c(text);
    const bool valid=text.startsWith('#') && c.isValid();
    m_hexError->setVisible(!valid);
    m_hexEdit->setAccessibleDescription(valid ? QString() : m_hexError->text());
    if (valid && c.rgba()!=m_color.rgba()) {
        m_color = c;
        m_h = c.hue(); if(m_h < 0) m_h = 0;
        m_s = c.saturation();
        m_v = c.value();
        
        QSignalBlocker b1(m_hueSlider), b2(m_svArea);
        m_hueSlider->setValue(m_h);
        m_svArea->setHue(m_h);
        m_svArea->setSV(m_s, m_v);
        
        // Clear selection
        if (m_colorGroup) {
            if (QAbstractButton* b = m_colorGroup->checkedButton()) {
                m_colorGroup->setExclusive(false);
                b->setChecked(false);
                m_colorGroup->setExclusive(true);
            }
        }
        
        // Update RGB
        QSignalBlocker b3(m_rSpin), b4(m_gSpin), b5(m_bSpin);
        m_rSpin->setValue(c.red());
        m_gSpin->setValue(c.green());
        m_bSpin->setValue(c.blue());
        
        emit colorChanged(m_color);
    }
}

void ColorPickerWidget::updateInputs()
{
    m_hexError->hide();
    m_hexEdit->setAccessibleDescription({});
    QSignalBlocker b1(m_rSpin), b2(m_gSpin), b3(m_bSpin), b4(m_hexEdit);
    m_rSpin->setValue(m_color.red());
    m_gSpin->setValue(m_color.green());
    m_bSpin->setValue(m_color.blue());
    m_hexEdit->setText(m_color.name(m_color.alpha()==255 ? QColor::HexRgb : QColor::HexArgb).toUpper());
}

void ColorPickerWidget::addRecentColor(const QColor& c)
{
    // Check duplicates
    if (s_customColors.contains(c)) return;
    
    s_customColors.prepend(c);
    if (s_customColors.size() > 10) s_customColors.removeLast(); // Limit to 10
    
    rebuildRecentColors();
}

void ColorPickerWidget::rebuildRecentColors()
{
    // Clear layout
    QLayoutItem* item;
    while ((item = m_recentLayout->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }
    
    // 30px size for better visibility
    int btnSize = 30;
    
    for (const QColor& c : s_customColors) {
        ColorButton* btn = new ColorButton(c, btnSize, this);
        m_colorGroup->addButton(btn); // Add to group for mutual exclusion
        
        connect(btn, &ColorButton::clicked, [this, c](){
             m_color = c;
             m_h = c.hue(); if(m_h < 0) m_h = 0;
             m_s = c.saturation();
             m_v = c.value();
             
             QSignalBlocker b1(m_hueSlider), b2(m_svArea);
             m_hueSlider->setValue(m_h);
             m_svArea->setHue(m_h);
             m_svArea->setSV(m_s, m_v);
             
             updateInputs();
             emit colorChanged(m_color);
        });
        
        m_recentLayout->addWidget(btn);
    }


}

void ColorPickerWidget::createPresetColors(QWidget* parent, QVBoxLayout* layout)
{
    // Grid of colors
    QList<QColor> presets = {
        Qt::black, Qt::darkGray, Qt::gray, Qt::lightGray, Qt::white,
        Qt::red, Qt::green, Qt::blue, Qt::cyan, Qt::magenta, Qt::yellow,
        Qt::darkRed, Qt::darkGreen, Qt::darkBlue, Qt::darkCyan, Qt::darkMagenta, Qt::darkYellow,
        QColor("#F44336"), QColor("#E91E63"), QColor("#9C27B0"), QColor("#673AB7"), QColor("#3F51B5"),
        QColor("#2196F3"), QColor("#03A9F4"), QColor("#00BCD4"), QColor("#009688"), QColor("#4CAF50"),
        QColor("#8BC34A"), QColor("#CDDC39"), QColor("#FFEB3B"), QColor("#FFC107"), QColor("#FF9800")
    };
    
    auto* grid = new ResponsiveGridLayout(nullptr,30,16);
    grid->setSpacing(6); // Increased spacing
    grid->setContentsMargins(0, 0, 0, 0);
    
    int btnSize = 30;

    for (const QColor& c : presets) {
        ColorButton* btn = new ColorButton(c, btnSize, parent);
        m_colorGroup->addButton(btn); // Add to group
        
        connect(btn, &ColorButton::clicked, [this, c](){
             m_color = c;
             m_h = c.hue(); if(m_h < 0) m_h = 0;
             m_s = c.saturation();
             m_v = c.value();
             
             QSignalBlocker b1(m_hueSlider), b2(m_svArea);
             m_hueSlider->setValue(m_h);
             m_svArea->setHue(m_h);
             m_svArea->setSV(m_s, m_v);
             
             updateInputs();
             emit colorChanged(m_color);
        });
        
        grid->addWidget(btn);
    }
    
    layout->addLayout(grid);
}

QWidget* makeColorPickerBody(QWidget* parent, const QColor& initial, QColor* currentOut)
{
    auto* w = new ColorPickerWidget(parent, initial);
    if (currentOut) *currentOut = w->currentColor();
    QObject::connect(w, &ColorPickerWidget::colorChanged, w, [currentOut](const QColor& c){
        if (currentOut) *currentOut = c;
    });
    return w;
}

QWidget* ColorPicker::makeColorPickerBody(QWidget* parent, const QColor& initial, QColor* currentOut)
{
    return basewidgets::makeColorPickerBody(parent, initial, currentOut);
}

} // namespace basewidgets

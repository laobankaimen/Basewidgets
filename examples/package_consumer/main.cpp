#include <QApplication>
#include <basewidgets/Core/NativeStyle.h>
#include <QVBoxLayout>
#include <QWidget>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Inputs/Label.h>
#include <basewidgets/Inputs/PushButton.h>
#include <basewidgets/Inputs/RangeSlider.h>
#include <basewidgets/Inputs/SearchableComboBox.h>
#include <basewidgets/Dialogs/LoginDialog.h>
#include <basewidgets/Containers/Toast.h>

int main(int argc, char* argv[])
{
    basewidgets::StyleManagerAdapter::EnableHighDpi();

    QApplication app(argc, argv);
    app.setStyle(new basewidgets::NativeStyle(basewidgets::StyleMetrics::Density::Compact));
    basewidgets::StyleManagerAdapter::initialize();
    auto* style = qobject_cast<basewidgets::NativeStyle*>(app.style());
    if (!style || style->metrics().density != basewidgets::StyleMetrics::Density::Compact) return 6;

    if (app.arguments().contains(QStringLiteral("--verify"))) {
        auto* manager = basewidgets::StyleManagerAdapter::instance();
        for (const QString& theme : {QStringLiteral("light"), QStringLiteral("dark"), QStringLiteral("sg-blue")})
            if (!manager->setCurrentTheme(theme) || !manager->updateTheme()) return 1;
        basewidgets::RangeSlider range;
        range.setRange(10, 50); range.setMaximum(5);
        if (range.minimum() != 5 || range.maximum() != 5) return 2;
        basewidgets::SearchableComboBox combo;
        combo.addItem(QStringLiteral("Station"), 42);
        if (combo.currentData().toInt() != 42) return 3;
        basewidgets::LoginDialog login;
        int refreshes = 0;
        QObject::connect(&login, &basewidgets::LoginDialog::captchaRefreshRequested, &login, [&] { ++refreshes; });
        login.setCaptchaVisible(true); login.refreshCaptcha();
        if (refreshes != 2) return 4;
        QWidget host; host.resize(400, 240); host.show();
        auto* toast = basewidgets::Toast::show(&host, QStringLiteral("Installed API"));
        if (!toast || !toast->isVisible()) return 5;
        toast->dismiss();
        return 0;
    }

    QWidget window;
    window.setWindowTitle("BaseWidgets Package Consumer");

    auto* layout = new QVBoxLayout(&window);
    auto* label = new basewidgets::Label("Loaded from find_package(BaseWidgets)");
    auto* button = new basewidgets::PushButton("Package consumer demo");

    layout->addWidget(label);
    layout->addWidget(button);

    window.resize(420, 160);
    window.show();
    return app.exec();
}

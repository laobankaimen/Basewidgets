#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Inputs/TextActionButton.h>
#include "../support/TestSupport.h"
#include <QTranslator>
#include <QDateTimeEdit>
#include <QTextDocument>

namespace {
struct RestoreClipboardText {
    const QString before=QApplication::clipboard()->text();
    ~RestoreClipboardText() { QApplication::clipboard()->setText(before); }
};
}

class InputsTests : public QObject {
    Q_OBJECT
    QTemporaryDir output;
private slots:
    void chipTextDoesNotAssignMnemonic()
    {
        FilterChip chip("R&D"); chip.show(); chip.activateWindow(); QTest::qWait(10);
        QCOMPARE(chip.text(),QString("R&D")); QVERIFY(chip.shortcut().isEmpty());
        QTest::keyClick(&chip,Qt::Key_D,Qt::AltModifier); QTest::qWait(120); QVERIFY(!chip.isChecked());
        chip.setShortcut(QKeySequence("Alt+S")); chip.setText("A&B"); QCOMPARE(chip.shortcut(),QKeySequence("Alt+S"));
        QTest::keyClick(&chip,Qt::Key_S,Qt::AltModifier); QTRY_VERIFY(chip.isChecked());
    }
    void searchableFocusCommitRejectsAmbiguousAndDisabled()
    {
        QWidget host; QVBoxLayout layout(&host);
        SearchableComboBox combo; QLineEdit other;
        layout.addWidget(&combo); layout.addWidget(&other);
        for (auto text:{"Alpha","Charlie","Station","Station","Delta"}) combo.addItem(text,combo.count()+10);
        auto* model=qobject_cast<QStandardItemModel*>(combo.model()); QVERIFY(model);
        model->item(1)->setEnabled(false); model->item(4)->setSelectable(false);
        host.show(); host.activateWindow(); QTest::qWait(10);
        QSignalSpy activated(&combo,QOverload<int>::of(&QComboBox::activated));
        QSignalSpy changed(&combo,QOverload<int>::of(&QComboBox::currentIndexChanged));
        QSignalSpy rejected(&combo,&SearchableComboBox::inputRejected);
        for (auto text:{"Charlie","Station","Delta"}) {
            for (int way=0;way<3;++way) {
                host.activateWindow(); QTest::qWait(10); combo.setFocus(); QVERIFY(combo.hasFocus());
                combo.lineEdit()->selectAll(); QTest::keyClicks(combo.lineEdit(),text); QTest::qWait(15);
                if (way==2) QTest::mouseClick(&other,Qt::LeftButton);
                else QTest::keyClick(QApplication::focusWindow(),Qt::Key_Tab,way ? Qt::ShiftModifier : Qt::NoModifier);
                QTest::qWait(20);
                QVERIFY2(other.hasFocus(),qPrintable(QString("%1 method %2").arg(text).arg(way)));
                QCOMPARE(combo.currentText(),QString("Alpha")); QCOMPARE(combo.currentData().toInt(),10);
                QCOMPARE(changed.count(),0); QCOMPARE(activated.count(),0);
            }
        }
        QCOMPARE(rejected.count(),9);
        host.activateWindow(); QTest::qWait(10); combo.setRestoreOnInvalidInput(false); combo.setFocus(); combo.setEditText("Charlie"); other.setFocus();
        QApplication::processEvents(); QCOMPARE(combo.currentText(),QString("Charlie")); QCOMPARE(combo.currentData().toInt(),10);
    }
    void imeDefersSearchAcrossSelectionReplacement()
    {
        SearchEdit edit; edit.setDebounceInterval(30); edit.show(); edit.setFocus();
        QSignalSpy requests(&edit,&SearchEdit::searchRequested);
        edit.setText("old"); edit.selectAll();
        QInputMethodEvent preedit("zh",{}); QApplication::sendEvent(&edit,&preedit);
        QTest::qWait(70); QCOMPARE(requests.size(),0);
        QInputMethodEvent commit; commit.setCommitString("中"); QApplication::sendEvent(&edit,&commit);
        QTest::qWait(70); QCOMPARE(requests.count(),1); QCOMPARE(requests.takeFirst().first().toString(),QString("中"));
        QInputMethodEvent next("guo",{}),cancel; QApplication::sendEvent(&edit,&next); QApplication::sendEvent(&edit,&cancel);
        QTest::qWait(70); QCOMPARE(requests.count(),0);
        edit.setText("old"); edit.selectAll();
        QApplication::sendEvent(&edit,&preedit); QApplication::sendEvent(&edit,&cancel);
        QTest::qWait(70); QCOMPARE(requests.count(),0);
        edit.setText("clear me");
        edit.clear(); QTRY_COMPARE(requests.count(),1); QCOMPARE(requests.first().first().toString(),QString());
    }
    void formBreaksLongWordsAndPreservesCopy()
    {
        QScrollArea scroll; scroll.setWidgetResizable(true); scroll.resize(450,420);
        auto* field=new FormField("&Name",new QLineEdit); scroll.setWidget(field); scroll.show();
        const auto path=QString("路径 /data/")+QString(180,'M')+"/end";
        for (int pixels:{16,24}) {
            auto font=field->font(); font.setPixelSize(pixels); field->setFont(font);
            field->setLabel("&Name "+path); field->setHelpText(path); field->setError("错误 "+path);
            QApplication::processEvents();
            auto* hint=field->findChild<QLabel*>("FormFieldHint"); auto* label=field->findChild<QLabel*>("FormFieldLabel");
            QCOMPARE(label->buddy(),field->field()); QCOMPARE(scroll.horizontalScrollBar()->maximum(),0);
            QVERIFY(label->height()>=label->heightForWidth(label->width()));
            QVERIFY(hint->height()>=hint->heightForWidth(hint->width()));
            QVERIFY(label->heightForWidth(400)>3*pixels); QVERIFY(hint->heightForWidth(400)>3*pixels);
            hint->setSelection(0,hint->text().size()); QCOMPARE(hint->selectedText(),field->error());
            QCOMPARE(field->field()->accessibleDescription(),field->error()); field->clearError();
            QCOMPARE(hint->text(),path); QCOMPARE(scroll.horizontalScrollBar()->maximum(),0);
        }
    }
    void repeatedLocalHourKeepsAbsoluteEndpoints()
    {
        const QTimeZone zone("America/New_York"); if (!zone.isValid()) QSKIP("Missing New York time zone");
        DateRangePicker picker; picker.setIncludeTime(true); picker.setTimeZone(zone);
        const QDate date(2025,11,2);
        const QDateTime start(date,QTime(5,45),Qt::UTC),end(date,QTime(6,15),Qt::UTC);
        QSignalSpy changed(&picker,&DateRangePicker::rangeChanged);
        picker.setRange(end,start); QCOMPARE(changed.count(),1);
        const auto range=picker.range(); QCOMPARE(range.first.toUTC(),start); QCOMPARE(range.second.toUTC(),end);
        QCOMPARE(range.first.offsetFromUtc(),-14400); QCOMPARE(range.second.offsetFromUtc(),-18000);
        QCOMPARE(changed.first()[0].toDateTime(),range.first); QCOMPARE(changed.first()[1].toDateTime(),range.second);
        picker.setTimeZone(QTimeZone("UTC")); QCOMPARE(picker.range(),range); QCOMPARE(changed.count(),1);
        auto* time=picker.findChildren<QTimeEdit*>(QString(),Qt::FindDirectChildrenOnly).first();
        time->setTime(QTime(1,30)); QCOMPARE(picker.range(),range); QVERIFY(!time->accessibleDescription().isEmpty());
    }
    void lineEditCompatibilityEntryKeepsOwnershipAndText()
    {
        class CompatibleEdit : public LineEdit { public: using LineEdit::applyStylesheet; };
        auto* manager=new acss::QtAdvancedStylesheet;
        CompatibleEdit field; field.setText("unchanged"); field.setStyleManager(manager);
        QCOMPARE(field.styleManager(),manager); QVERIFY(!manager->parent());
        field.applyStylesheet(); QVERIFY(QMetaObject::invokeMethod(&field,"onStylesheetChanged",Qt::DirectConnection));
        QCOMPARE(field.text(),QString("unchanged")); QVERIFY(field.styleSheet().isEmpty());
        field.setStyleManager(nullptr); delete manager; QVERIFY(!field.styleManager());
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
    void textActionKeyboardAndPointer()
    {
        QDialog host; QVBoxLayout layout(&host);
        TextActionButton action("&Details / 查看完整详情",&host);
        QPushButton submit("Submit",&host); submit.setDefault(true);
        layout.addWidget(&action); layout.addWidget(&submit);
        QSignalSpy clicks(&action,&QPushButton::clicked), submissions(&submit,&QPushButton::clicked);
        host.resize(260,120); host.show(); host.activateWindow(); action.setFocus(Qt::TabFocusReason);
        QTRY_VERIFY(action.hasFocus()); QVERIFY(!action.autoDefault()); QVERIFY(!action.isCheckable());
        QTest::keyClick(&action,Qt::Key_Return); QTest::keyClick(&action,Qt::Key_Space);
        QKeyEvent repeat(QEvent::KeyPress,Qt::Key_Enter,Qt::NoModifier,{},true);
        QApplication::sendEvent(&action,&repeat); QCOMPARE(clicks.count(),2);
        QTest::keyClick(&host,Qt::Key_D,Qt::AltModifier); QTRY_COMPARE(clicks.count(),3);
        QTest::mousePress(&action,Qt::LeftButton);
        QTest::mouseRelease(&action,Qt::LeftButton,Qt::NoModifier,QPoint(-10,-10));
        QCOMPARE(clicks.count(),3); QVERIFY(!action.isDown());
        action.setDisabled(true); action.click(); QCOMPARE(clicks.count(),3);
        action.setEnabled(true); action.setText(QString(150,'M')+" && 更多");
        QVERIFY(action.width()<action.sizeHint().width());
        const auto captures=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        auto* manager=StyleManagerAdapter::instance();
        for (const QString& theme:QStringList{"dark","ocean","sg-blue","light"}) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            action.setFocus(Qt::TabFocusReason); QApplication::processEvents();
            QVERIFY(!action.isDefault()); QVERIFY(submit.isDefault()); QVERIFY(!action.isChecked());
            if (!captures.isEmpty()) { QDir().mkpath(captures); QVERIFY(host.grab().save(captures+"/text-action-"+theme+".png")); }
        }
        QCOMPARE(submissions.count(),0);
    }
    void themeConfigurationRejectsPartialUpdates()
    {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const QString style=directory.path()+"/themes";
        QVERIFY(writeThemeFixture(style+"/themes.json", R"({"name":"themes","default_theme":"ocean","resources":{"primary":{"#0000ff":"primaryColor"}}})"));
        QVERIFY(writeThemeFixture(style+"/themes/ocean.xml", R"(<resources dark="1"><color name="primaryColor">#69B5A5</color></resources>)"));
        acss::QtAdvancedStylesheet manager;
        manager.setStylesDirPath(directory.path()); QVERIFY(manager.setCurrentStyle("themes"));
        QVERIFY(manager.themes().contains("ocean")); QVERIFY(manager.setCurrentTheme("ocean"));
        const auto colors=manager.themeColorVariables();
        QSignalSpy changed(&manager,&acss::QtAdvancedStylesheet::currentThemeChanged);
        const QList<QByteArray> invalid{
            R"(<resources dark="0"><color name="primaryColor">#123456</color>)",
            R"(<resources><color name="primaryColor">not-a-color</color></resources>)",
            R"(<resources><color name="primaryColor">#123456</color><color name="primaryColor">#654321</color></resources>)",
            R"(<resources><color name="primaryColor">#123456</color><unknown/></resources>)",
            R"(<resources><color name="primaryColor"><nested/>#123456</color></resources>)",
            R"(<resources/><resources/>)"};
        for(const auto& xml:invalid) {
            QVERIFY(writeThemeFixture(style+"/themes/broken.xml",xml));
            QVERIFY(!manager.setCurrentTheme("broken"));
            QCOMPARE(manager.currentTheme(),QString("ocean")); QVERIFY(manager.isCurrentThemeDark());
            QCOMPARE(manager.themeColorVariables(),colors);
            QCOMPARE(manager.themeVariableValue("primaryColor"),QString("#69B5A5"));
            QVERIFY(!manager.errorString().isEmpty());
        }
        QVERIFY(!manager.setCurrentTheme("missing")); QCOMPARE(changed.count(),0);
    }
    void filterChipSelectionAndRemoval()
    {
        FilterChip chip("Station / East Sea"); chip.setRemovable(true); chip.resize(220,38); chip.show();
        auto* close=chip.findChild<QAbstractButton*>("FilterChipRemove"); QVERIFY(close);
        QSignalSpy toggled(&chip,&QAbstractButton::toggled), removed(&chip,&FilterChip::removeRequested);
        chip.activateWindow(); chip.setFocus(Qt::TabFocusReason); QTest::qWait(20);
        QTest::keyClick(&chip,Qt::Key_Space); QVERIFY(chip.isChecked()); QCOMPARE(toggled.count(),1);
        QTest::mouseClick(close,Qt::LeftButton); QCOMPARE(removed.count(),1); QCOMPARE(toggled.count(),1); QVERIFY(chip.isVisible());
        chip.setFocus(); QTest::keyClick(&chip,Qt::Key_Delete); QCOMPARE(removed.count(),2); QVERIFY(chip.isChecked());
        QTest::keyClick(&chip,Qt::Key_Return); QVERIFY(!chip.isChecked());
        chip.setLayoutDirection(Qt::RightToLeft); QVERIFY(close->geometry().center().x()<chip.width()/2);
        QTest::mouseClick(&chip,Qt::LeftButton,Qt::NoModifier,QPoint(chip.width()-24,chip.height()/2)); QVERIFY(chip.isChecked());
        chip.setRemovable(false); QVERIFY(close->isHidden()); QTest::keyClick(&chip,Qt::Key_Delete); QCOMPARE(removed.count(),2);
        chip.setRemovable(true); chip.setEnabled(false); QTest::keyClick(&chip,Qt::Key_Delete); QCOMPARE(removed.count(),2);
        close->click(); QCOMPARE(removed.count(),2);
        chip.setEnabled(true); chip.setCheckable(false); QTest::mouseClick(&chip,Qt::LeftButton,Qt::NoModifier,QPoint(100,18)); QVERIFY(!chip.isChecked());
        chip.setText(QString(100,'W')); chip.resize(180,38); QVERIFY(!render(chip).isNull()); QCOMPARE(chip.text().size(),100);
        // Receivers may destroy the chip synchronously from an action signal.
        auto* transient=new FilterChip("Remove me"); transient->setRemovable(true); QPointer<FilterChip> guard=transient;
        connect(transient,&FilterChip::removeRequested,transient,[transient] { delete transient; });
        transient->findChild<QAbstractButton*>("FilterChipRemove")->click(); QVERIFY(guard.isNull());
    }
    void filterChipKeyboardRemovalDoesNotToggle()
    {
        QWidget host;
        auto* layout=new QVBoxLayout(&host);
        auto* chip=new FilterChip("Station A",&host);
        auto* after=new QPushButton("Next",&host);
        chip->setRemovable(true);
        layout->addWidget(chip); layout->addWidget(after);
        host.show(); host.activateWindow(); chip->setFocus();
        QTest::qWait(10);
        auto* close=chip->findChild<QAbstractButton*>("FilterChipRemove"); QVERIFY(close);
        QSignalSpy removed(chip,&FilterChip::removeRequested), toggled(chip,&FilterChip::toggled);
        QTest::keyClick(host.windowHandle(),Qt::Key_Tab); QCOMPARE(QApplication::focusWidget(),static_cast<QWidget*>(close));
        QTest::keyClick(host.windowHandle(),Qt::Key_Return);
        QCOMPARE(removed.count(),1); QCOMPARE(toggled.count(),0);
        QTest::keyClick(host.windowHandle(),Qt::Key_Space);
        QCOMPARE(removed.count(),2); QCOMPARE(toggled.count(),0);
        QKeyEvent repeat(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier,QString(),true);
        QApplication::sendEvent(close,&repeat);
        QCOMPARE(removed.count(),2);
        chip->setText("Station B"); QVERIFY(close->accessibleName().contains("Station B"));
        QTest::keyClick(host.windowHandle(),Qt::Key_Tab); QCOMPARE(QApplication::focusWidget(),static_cast<QWidget*>(after));
    }
    void formFieldLabelsErrorsAndOwnsField()
    {
        FormField field; auto* edit=new LineEdit; QPointer<LineEdit> guard(edit);
        field.setField(edit);
        QCOMPARE(field.field(),static_cast<QWidget*>(edit));
        QCOMPARE(edit->parentWidget()->objectName(),QString("FormFieldHost"));
        QCOMPARE(field.label(),QString());
        field.setLabel("通知邮箱"); field.setRequired(true); field.setHelpText("用于接收通知。");
        QCOMPARE(field.label(),QString("通知邮箱")); QVERIFY(field.isRequired());
        field.setError("邮箱格式不正确。"); field.resize(320,130); field.show(); QApplication::processEvents();
        const QString capture=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        if(!capture.isEmpty())field.grab().save(capture+"/form-field.png");
        field.clearError();
        auto* label=field.findChild<QLabel*>("FormFieldLabel"); QVERIFY(label);
        QCOMPARE(label->buddy(),static_cast<QWidget*>(edit));
        auto* required=field.findChild<QLabel*>("FormFieldRequired"); QVERIFY(required);
        QVERIFY(!required->isHidden());
        QVERIFY(edit->accessibleName().contains("通知邮箱"));
        QVERIFY(edit->accessibleName().contains("必填"));
        auto* hint=field.findChild<QLabel*>("FormFieldHint"); QVERIFY(hint);
        QCOMPARE(hint->text(),QString("用于接收通知。"));
        QVERIFY(!hint->isHidden());
        QSignalSpy errors(&field,&FormField::errorChanged);
        edit->setAccessibleDescription("原有描述");
        field.setError("邮箱格式不正确。");
        QVERIFY(field.hasError()); QCOMPARE(field.error(),QString("邮箱格式不正确。"));
        QCOMPARE(hint->text(),QString("邮箱格式不正确。"));
        QCOMPARE(edit->accessibleDescription(),QString("邮箱格式不正确。"));
        QCOMPARE(errors.count(),1);
        field.setError("邮箱格式不正确。"); QCOMPARE(errors.count(),1);
        field.clearError(); QVERIFY(!field.hasError());
        QCOMPARE(hint->text(),QString("用于接收通知。"));
        QCOMPARE(edit->accessibleDescription(),QString("原有描述"));
        field.setHelpText(QString()); QVERIFY(hint->isHidden());
        field.setLabelVisible(false); QVERIFY(!field.isLabelVisible());
        field.setLabelVisible(true); QVERIFY(field.isLabelVisible());
        QWidget* replacement=new QWidget;
        field.setField(replacement); QCOMPARE(field.field(),replacement);
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
        QVERIFY(guard.isNull()); // 旧字段由容器延迟销毁。
        field.setField(nullptr); QCOMPARE(field.field(),nullptr);
        // 无字段时设置标签和错误不应崩溃。
        field.setError("无字段错误"); field.clearError();
    }
    void formFieldPlainTextAndGeneratedAccessibleName()
    {
        FormField field("R&&D",new LineEdit);
        field.setHelpText("<b>Alpha</b>");
        auto* hint=field.findChild<QLabel*>("FormFieldHint"); QVERIFY(hint);
        QCOMPARE(hint->textFormat(),Qt::PlainText);
        hint->setSelection(0,hint->text().size());
        QCOMPARE(hint->selectedText(),QString("<b>Alpha</b>"));
        QCOMPARE(field.field()->accessibleName(),QString("R&D"));
        field.setRequired(true);
        QVERIFY(field.field()->accessibleName().contains("R&D"));
        field.setLabel(QString()); field.setRequired(false);
        QVERIFY(field.field()->accessibleName().isEmpty());
        field.setLabel("&Name"); QCOMPARE(field.field()->accessibleName(),QString("Name"));
        auto* replacement=new LineEdit;
        replacement->setAccessibleName("Caller name");
        replacement->setAccessibleDescription("Caller description");
        field.setField(replacement); field.setLabel("Other"); field.setRequired(true);
        QCOMPARE(replacement->accessibleName(),QString("Caller name"));
        field.setError("<b>Error</b>"); field.clearError();
        QCOMPARE(replacement->accessibleDescription(),QString("Caller description"));
    }
    void searchableComboBoxFiltersCommitsAndRestores()
    {
        SearchableComboBox combo;
        combo.addItems({"Alpha station", "Beta station", "Gamma"});
        combo.setCurrentIndex(1);
        QCOMPARE(combo.currentText(), QString("Beta station"));
        QVERIFY(combo.isEditable());
        QVERIFY(combo.isClearButtonVisible());
        QVERIFY(combo.lineEdit());
        QCompleter* completer = combo.completer();
        QVERIFY(completer);
        QVERIFY(completer->filterMode() & Qt::MatchContains);
        completer->setCompletionPrefix("stat");
        completer->complete();
        QCOMPARE(completer->completionCount(), 2);
        completer->popup()->hide();

        // Enter 接受第一个前缀匹配，并提交 currentIndex。
        combo.lineEdit()->setFocus();
        combo.setEditText("gam");
        QTest::keyClick(combo.lineEdit(), Qt::Key_Return);
        QCOMPARE(combo.currentText(), QString("Gamma"));
        QCOMPARE(combo.currentIndex(), 2);

        // Esc 恢复到最后一次提交的选项。
        combo.setEditText("zzz");
        QTest::keyClick(combo.lineEdit(), Qt::Key_Escape);
        QCOMPARE(combo.currentText(), QString("Gamma"));

        // 严格模式下无效输入恢复并通知调用方。
        QSignalSpy rejected(&combo, &SearchableComboBox::inputRejected);
        combo.setEditText("nope");
        QTest::keyClick(combo.lineEdit(), Qt::Key_Return);
        QCOMPARE(combo.currentText(), QString("Gamma"));
        QCOMPARE(rejected.count(), 1);
        QCOMPARE(rejected.takeFirst().first().toString(), QString("nope"));

        // 非严格模式保留用户输入，由业务自行处理。
        combo.setRestoreOnInvalidInput(false);
        combo.setEditText("custom input");
        QTest::keyClick(combo.lineEdit(), Qt::Key_Return);
        QCOMPARE(combo.currentText(), QString("custom input"));
        QVERIFY(!combo.inputMatchesSelection());

        combo.setFilterMode(SearchableComboBox::FilterMode::StartsWith);
        QVERIFY(completer->filterMode() & Qt::MatchStartsWith);
        combo.setCaseSensitive(true);
        QCOMPARE(completer->caseSensitivity(), Qt::CaseSensitive);
        combo.setPlaceholderText("搜索测站");
        QCOMPARE(combo.placeholderText(), QString("搜索测站"));
        combo.setClearButtonVisible(false);
        QVERIFY(!combo.isClearButtonVisible());
    }
    void searchableComboBoxCommitsCandidateIdentityAndSkipsDisabled()
    {
        QStandardItemModel source;
        for (const QString& text : {QString("Alpha"), QString("Station"), QString("Station"), QString("Disabled")}) {
            auto* item = new QStandardItem(text);
            item->setData(source.rowCount(), Qt::UserRole);
            source.appendRow(item);
        }
        source.item(3)->setEnabled(false);
        QSortFilterProxyModel proxy;
        proxy.setSourceModel(&source);
        SearchableComboBox combo;
        combo.setModel(&proxy);
        combo.resize(280, 36);
        combo.show(); combo.activateWindow(); combo.lineEdit()->setFocus();
        QApplication::processEvents();
        QSignalSpy activated(&combo, QOverload<int>::of(&QComboBox::activated));
        combo.setEditText("Sta");
        auto* completer = combo.completer();
        completer->setCompletionPrefix("Sta"); completer->complete();
        QApplication::processEvents();
        auto* popup = completer->popup();
        QCOMPARE(completer->completionCount(), 2);
        const QModelIndex second = popup->model()->index(1, 0);
        QTest::mouseClick(popup->viewport(), Qt::LeftButton, Qt::NoModifier, popup->visualRect(second).center());
        QCOMPARE(combo.currentIndex(), 2);
        QCOMPARE(combo.currentData().toInt(), 2);
        QCOMPARE(combo.currentText(), QString("Station"));
        QCOMPARE(activated.count(), 1);

        // 重名项在失焦提交时保留身份；键盘明确选择第一项时仍可切换。
        QTest::keyClick(combo.lineEdit(), Qt::Key_Return);
        QCOMPARE(combo.currentData().toInt(), 2);
        combo.setEditText("Sta"); completer->setCompletionPrefix("Sta"); completer->complete();
        popup->setCurrentIndex(popup->model()->index(0, 0));
        QTest::keyClick(popup, Qt::Key_Return);
        QCOMPARE(combo.currentData().toInt(), 1);
        QVERIFY(!popup->isVisible());

        QSignalSpy rejected(&combo, &SearchableComboBox::inputRejected);
        combo.setEditText("Disabled");
        QTest::keyClick(combo.lineEdit(), Qt::Key_Return);
        QCOMPARE(combo.currentData().toInt(), 1);
        QCOMPARE(combo.currentText(), QString("Station"));
        QCOMPARE(rejected.count(), 1);
        // 重建编辑框后继续使用相同的选择规则。
        combo.setEditable(false); combo.setEditable(true);
        combo.setEditText("Alpha"); QTest::keyClick(combo.lineEdit(), Qt::Key_Return);
        QCOMPARE(combo.currentData().toInt(), 0);
        QCOMPARE(combo.count(), 4);
    }
    void searchableComboBoxWindowKeyboardCommit()
    {
        QDialog host; auto* layout=new QVBoxLayout(&host);
        SearchableComboBox combo; layout->addWidget(&combo);
        QStandardItemModel model; model.appendRow(new QStandardItem("Alpha")); model.appendRow(new QStandardItem("Bravo"));
        auto* disabled=new QStandardItem("Charlie"); disabled->setEnabled(false); model.appendRow(disabled);
        combo.setModel(&model); combo.setCurrentIndex(0);
        QPushButton next("Next"); layout->addWidget(&next);
        host.show(); host.activateWindow(); combo.lineEdit()->setFocus(); QTest::qWait(20);
        QSignalSpy rejected(&combo,&SearchableComboBox::inputRejected);
        auto enterText=[&](const QString& text) {
            combo.lineEdit()->selectAll(); QTest::keyClicks(combo.lineEdit(),text);
            QTest::keyClick(QApplication::focusWindow(),Qt::Key_Return);
        };
        enterText("charlie"); QCOMPARE(combo.currentText(),QString("Alpha")); QCOMPARE(rejected.count(),1);
        enterText("br"); QCOMPARE(combo.currentText(),QString("Bravo"));
        combo.lineEdit()->selectAll(); QTest::keyClicks(combo.lineEdit(),"be");
        QTest::keyClick(QApplication::focusWindow(),Qt::Key_Escape);
        QCOMPARE(combo.currentText(),QString("Bravo")); QCOMPARE(rejected.count(),1);
        enterText("zz"); QCOMPARE(combo.currentText(),QString("Bravo")); QCOMPARE(rejected.count(),2);
    }
    void searchEditReturnDoesNotSubmitDialog()
    {
        QDialog host; auto* layout=new QVBoxLayout(&host);
        SearchEdit search; QPushButton button("Submit"); button.setDefault(true);
        layout->addWidget(&search); layout->addWidget(&button);
        search.setDebounceInterval(40); host.show(); host.activateWindow(); search.setFocus(); QTest::qWait(15);
        QSignalSpy requested(&search,&SearchEdit::searchRequested), clicked(&button,&QPushButton::clicked);
        QTest::keyClicks(&search,"a"); QTest::keyClick(QApplication::focusWindow(),Qt::Key_Return);
        QTest::qWait(80); QCOMPARE(requested.count(),1); QCOMPARE(clicked.count(),0);
        QTest::keyClick(&search,Qt::Key_Tab); QTest::keyClick(&button,Qt::Key_Space); QCOMPARE(clicked.count(),1);
    }
    void rangeSliderClampsValuesAndSupportsInput()
    {
        RangeSlider slider;
        slider.resize(240, 30);
        slider.show();
        QCOMPARE(slider.minimum(), 0);
        QCOMPARE(slider.maximum(), 100);
        QCOMPARE(slider.lowerValue(), 0);
        QCOMPARE(slider.upperValue(), 100);
        QSignalSpy ranges(&slider, &RangeSlider::rangeChanged);
        QSignalSpy released(&slider, &RangeSlider::sliderReleased);

        slider.setValues(80, 20); // 反序输入按区间规范化。
        QCOMPARE(slider.lowerValue(), 20);
        QCOMPARE(slider.upperValue(), 80);
        QCOMPARE(ranges.count(), 1);
        slider.setLowerValue(-10);
        QCOMPARE(slider.lowerValue(), 0);
        slider.setUpperValue(500);
        QCOMPARE(slider.upperValue(), 100);

        slider.setRange(10, 50);
        QCOMPARE(slider.lowerValue(), 10);
        QCOMPARE(slider.upperValue(), 50);
        slider.setValues(30, 40);
        QCOMPARE(slider.lowerValue(), 30);
        QCOMPARE(slider.upperValue(), 40);

        slider.setFocus();
        QTest::keyClick(&slider, Qt::Key_Right);
        QCOMPARE(slider.lowerValue(), 31);
        QCOMPARE(released.count(), 1);
        QTest::keyClick(&slider, Qt::Key_PageUp);
        QCOMPARE(slider.lowerValue(), 40); // 不越过上限。
        QTest::keyClick(&slider, Qt::Key_Home);
        QCOMPARE(slider.lowerValue(), 10);

        // 拖动靠近上限的一端，按下后光标所在的一端成为操作端。
        slider.setValues(30, 40);
        const QPoint upperHandle(176, 15);
        QMouseEvent press(QEvent::MouseButtonPress, upperHandle, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&slider, &press);
        const int beforeRelease = released.count();
        QMouseEvent move(QEvent::MouseMove, QPoint(230, 15), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&slider, &move);
        QMouseEvent release(QEvent::MouseButtonRelease, QPoint(230, 15), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(&slider, &release);
        QCOMPARE(slider.upperValue(), 50);
        QCOMPARE(slider.lowerValue(), 30);
        QCOMPARE(released.count(), beforeRelease + 1);
        QVERIFY(slider.accessibleDescription().contains("30"));
        QVERIFY(slider.accessibleDescription().contains("50"));

        // 范围整体收缩时现有值随之夹取。
        slider.setRange(60, 40);
        QCOMPARE(slider.minimum(), 60);
        QCOMPARE(slider.maximum(), 60);
        QCOMPARE(slider.lowerValue(), 60);
        QCOMPARE(slider.upperValue(), 60);
        RangeSlider vertical(Qt::Vertical);
        QVERIFY(vertical.sizeHint().height() > vertical.sizeHint().width());
    }
    void rangeSliderCancelledDragDoesNotSubmitOrResume()
    {
        for (auto orientation : {Qt::Horizontal,Qt::Vertical}) {
            RangeSlider slider(orientation);
            slider.setLayoutDirection(Qt::RightToLeft);
            slider.resize(orientation==Qt::Horizontal?QSize(240,30):QSize(30,240));
            slider.setValues(25,75); slider.show();
            QSignalSpy released(&slider,&RangeSlider::sliderReleased);
            QTest::mousePress(&slider,Qt::LeftButton,Qt::NoModifier,slider.rect().center());
            const auto values=qMakePair(slider.lowerValue(),slider.upperValue());
            slider.hide(); slider.show();
            QMouseEvent moved(QEvent::MouseMove,QPoint(1,1),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(&slider,&moved);
            QTest::mouseRelease(&slider,Qt::LeftButton,Qt::NoModifier,QPoint(1,1));
            QCOMPARE(qMakePair(slider.lowerValue(),slider.upperValue()),values);
            QCOMPARE(released.count(),0);
            QTest::mouseClick(&slider,Qt::LeftButton,Qt::NoModifier,slider.rect().center());
            QCOMPARE(released.count(),1);
        }
    }
    void rangeSliderCollapsedHandlesKeyboardTraversalAndExtremeBounds()
    {
        QWidget host;
        auto* layout = new QVBoxLayout(&host);
        auto* before = new QLineEdit;
        auto* slider = new RangeSlider;
        auto* after = new QLineEdit;
        layout->addWidget(before); layout->addWidget(slider); layout->addWidget(after);
        host.resize(280, 160); host.show(); host.activateWindow();
        before->setFocus(); QApplication::processEvents();
        slider->setValues(20, 80);
        QTest::keyClick(before, Qt::Key_Tab); QVERIFY(slider->hasFocus());
        QTest::keyClick(slider, Qt::Key_Right); QCOMPARE(slider->lowerValue(), 21);
        QTest::keyClick(slider, Qt::Key_Tab); QVERIFY(slider->hasFocus());
        QTest::keyClick(slider, Qt::Key_Right); QCOMPARE(slider->upperValue(), 81);
        QTest::keyClick(slider, Qt::Key_Tab); QVERIFY(after->hasFocus());
        QTest::keyClick(after, Qt::Key_Backtab); QVERIFY(slider->hasFocus());
        QTest::keyClick(slider, Qt::Key_Left); QCOMPARE(slider->upperValue(), 80);
        QTest::keyClick(slider, Qt::Key_Backtab); QVERIFY(slider->hasFocus());
        QTest::keyClick(slider, Qt::Key_Left); QCOMPARE(slider->lowerValue(), 20);
        QTest::keyClick(slider, Qt::Key_Backtab); QVERIFY(before->hasFocus());
        slider->setFocus(Qt::TabFocusReason);
        const QImage lowerFocused = render(*slider);
        QTest::keyClick(slider, Qt::Key_Space);
        QVERIFY(lowerFocused != render(*slider)); // 焦点环必须跟随活动端。
        QTest::keyClick(slider, Qt::Key_Left); QCOMPARE(slider->upperValue(), 79);

        for (Qt::Orientation orientation : {Qt::Horizontal, Qt::Vertical}) {
            for (Qt::LayoutDirection direction : {Qt::LeftToRight, Qt::RightToLeft}) {
                RangeSlider collapsed(orientation);
                collapsed.setLayoutDirection(direction);
                collapsed.resize(orientation == Qt::Horizontal ? QSize(240, 30) : QSize(30, 240));
                collapsed.show();
                for (int value : {0, 50, 100}) {
                    collapsed.setValues(value, value);
                    int start = 9 + qRound(222.0 * value / 100);
                    int end = value == 100 ? 60 : 180;
                    if (orientation == Qt::Horizontal && direction == Qt::RightToLeft) {
                        start = 240 - start; end = 240 - end;
                    }
                    const QPoint from = orientation == Qt::Horizontal ? QPoint(start, 15) : QPoint(15, start);
                    const QPoint to = orientation == Qt::Horizontal ? QPoint(end, 15) : QPoint(15, end);
                    QTest::mousePress(&collapsed, Qt::LeftButton, Qt::NoModifier, from);
                    QMouseEvent move(QEvent::MouseMove, to, Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
                    QApplication::sendEvent(&collapsed, &move);
                    QTest::mouseRelease(&collapsed, Qt::LeftButton, Qt::NoModifier, to);
                    QVERIFY(collapsed.lowerValue() < collapsed.upperValue());
                    QCOMPARE(value == 100 ? collapsed.upperValue() : collapsed.lowerValue(), value);
                }
            }
        }
        slider->setRange(10, 50); slider->setMaximum(5);
        QCOMPARE(slider->minimum(), 5); QCOMPARE(slider->maximum(), 5);
        slider->setMinimum(20);
        QCOMPARE(slider->minimum(), 20); QCOMPARE(slider->maximum(), 20);
        slider->setRange(std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
        slider->setValues(0, std::numeric_limits<int>::max());
        host.activateWindow(); before->setFocus(); QApplication::processEvents();
        slider->setFocus(Qt::TabFocusReason);
        slider->setSingleStep(std::numeric_limits<int>::max());
        QTest::keyClick(slider, Qt::Key_Right); QTest::keyClick(slider, Qt::Key_Right);
        QCOMPARE(slider->lowerValue(), std::numeric_limits<int>::max());
    }
    void selectAllCountsRestoredSelections()
    {
        class Multi : public MultiSelectComboBox { public: using MultiSelectComboBox::showPopup; };
        Multi box;
        box.setOptions({"A", "B", "C"});
        box.setDisabledOptions({"A"});
        box.setSelectedOptions({"A"});
        box.setMaxSelection(2);
        box.show();
        box.showPopup();
        QSignalSpy limit(&box, &MultiSelectComboBox::selectionLimitReached);
        QVERIFY(!(box.model()->index(0, 0).flags() & Qt::ItemIsEnabled));
        QTest::mouseClick(box.view()->viewport(), Qt::LeftButton, Qt::NoModifier, box.view()->visualRect(box.model()->index(0,0)).center());
        QCOMPARE(box.selectedOptions(), QStringList({"A"}));
        QCOMPARE(limit.count(), 0);
        box.setMaxSelection(5);
        box.view()->setCurrentIndex(box.model()->index(0, 0));
        QTest::keyClick(box.view(), Qt::Key_Space);
        QCOMPARE(box.selectedOptions(), QStringList({"A", "B", "C"}));
        QCOMPARE(limit.count(), 0);
    }

    void searchEditDebounceCommitAndCancel()
    {
        SearchEdit search; search.resize(280,40); search.show(); QVERIFY(search.isClearButtonEnabled());
        QVERIFY(search.setDebounceInterval(40)); QVERIFY(!search.setDebounceInterval(-1)); QCOMPARE(search.debounceInterval(),40);
        QSignalSpy requests(&search,&SearchEdit::searchRequested);
        search.setText("a"); search.setText("ab"); search.setText("abc"); QCOMPARE(requests.count(),0);
        QTRY_COMPARE(requests.count(),1); QCOMPARE(requests.takeFirst().first().toString(),QString("abc"));
        search.setText("  station  "); QTest::keyClick(&search,Qt::Key_Return);
        QCOMPARE(requests.count(),1); QCOMPARE(requests.takeFirst().first().toString(),QString("  station  "));
        QTest::qWait(80); QCOMPARE(requests.count(),0); // Return cancels the pending duplicate.
        search.setText("cancel"); search.cancelPendingSearch(); QTest::qWait(80); QCOMPARE(requests.count(),0);
        search.setText("disabled"); search.setEnabled(false); QTest::qWait(80); search.requestSearch(); QCOMPARE(requests.count(),0);
        search.setEnabled(true); QTest::keyClick(&search,Qt::Key_Escape); QVERIFY(search.text().isEmpty());
        QTRY_COMPARE(requests.count(),1); QVERIFY(requests.takeFirst().first().toString().isEmpty());
        QIntValidator validator(1,99,&search); search.setValidator(&validator); search.setText("0"); search.requestSearch();
        QTest::qWait(80); QCOMPARE(requests.count(),0);
        search.setValidator(nullptr); search.clear(); search.cancelPendingSearch();
        QInputMethodEvent preedit("中",{}); QApplication::sendEvent(&search,&preedit); QTest::qWait(80); QCOMPARE(requests.count(),0);
        QInputMethodEvent commit; commit.setCommitString("中"); QApplication::sendEvent(&search,&commit);
        QTRY_COMPARE(requests.count(),1); QCOMPARE(requests.takeFirst().first().toString(),QString("中"));
        QVERIFY(search.setDebounceInterval(0)); search.clear(); QTRY_COMPARE(requests.count(),1);
    }
    void copyFieldUsesFullTextAndSafeLifetime()
    {
        RestoreClipboardText restore;
        CopyField field; field.resize(180,40); field.show();
        auto* button=field.findChild<ToolButton*>("CopyFieldButton"); QVERIFY(button); QVERIFY(!button->isEnabled());
        QVERIFY(field.textEdit()->isReadOnly()); QSignalSpy copied(&field,&CopyField::copied),changed(&field,&CopyField::textChanged);
        field.copy(); QCOMPARE(copied.count(),0);
        const QString longText=QString("录音-α/").repeated(8000); field.setText(longText); QCOMPARE(field.text(),longText); QCOMPARE(changed.count(),1);
        button->click(); QCOMPARE(copied.count(),1); QCOMPARE(copied.takeFirst().first().toString(),longText); QCOMPARE(QApplication::clipboard()->text(),longText);
        QVERIFY(button->accessibleName().contains("已复制")); field.setText("record-002"); QVERIFY(!button->accessibleName().contains("已复制"));
        field.setEnabled(false); field.copy(); QCOMPARE(copied.count(),0);
        field.setEnabled(true); field.setText(""); QVERIFY(!button->isEnabled());
        auto* temporary=new CopyField("temporary"); QPointer<CopyField> guard=temporary;
        connect(temporary,&CopyField::copied,temporary,[temporary] { delete temporary; }); temporary->copy(); QVERIFY(guard.isNull());
    }
    void copyFieldOwnsEnterAndRefreshesTranslatedFeedback()
    {
        struct Translator : QTranslator {
            bool isEmpty() const override { return false; }
            QString translate(const char*,const char* source,const char*,int) const override {
                const auto text=QString::fromUtf8(source);
                if (text=="复制全部内容") return "Copy all";
                if (text=="已复制") return "Copied";
                return {};
            }
        } translator;
        RestoreClipboardText restore;
        QDialog dialog;
        auto* layout=new QVBoxLayout(&dialog);
        const QString value="<b>原文 & text</b>";
        CopyField field(value);
        QPushButton submit("Submit");
        layout->addWidget(&field); layout->addWidget(&submit); submit.setDefault(true);
        auto* button=field.findChild<ToolButton*>("CopyFieldButton"); QVERIFY(button);
        QTextDocument tooltip;
        tooltip.setHtml(field.textEdit()->toolTip());
        QCOMPARE(tooltip.toPlainText(),value);
        QCOMPARE(field.textEdit()->accessibleDescription(),value);
        QSignalSpy copied(&field,&CopyField::copied),submitted(&submit,&QPushButton::clicked);
        dialog.show(); dialog.activateWindow(); button->setFocus();
        QTRY_VERIFY(button->hasFocus());
        QVERIFY(qApp->installTranslator(&translator));
        QTRY_COMPARE(button->toolTip(),QString("Copy all"));
        QCOMPARE(button->accessibleName(),button->toolTip());
        for (auto key:{Qt::Key_Return,Qt::Key_Enter,Qt::Key_Space}) {
            QTest::keyClick(QApplication::focusWindow(),key);
            QCOMPARE(submitted.count(),0); QCOMPARE(copied.count(),1);
            QCOMPARE(copied.takeFirst().first().toString(),value);
            QCOMPARE(QApplication::clipboard()->text(),value);
        }
        QKeyEvent repeat(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier,{},true);
        QApplication::sendEvent(button,&repeat);
        QCOMPARE(copied.count(),0); QCOMPARE(submitted.count(),0);
        QCOMPARE(button->accessibleName(),QString("Copied"));
        qApp->removeTranslator(&translator);
        QTRY_COMPARE(button->toolTip(),QString("已复制"));
        field.setText("updated");
        QCOMPARE(button->accessibleName(),QString("复制全部内容"));
    }
    void copyFieldClipboardListenerReplacesValue()
    {
        auto* clipboard=QApplication::clipboard();
        RestoreClipboardText restore;
        CopyField field("A");
        auto* button=field.findChild<ToolButton*>("CopyFieldButton"); QVERIFY(button);
        QSignalSpy copied(&field,&CopyField::copied);
        connect(clipboard,&QClipboard::dataChanged,&field,[&field] { field.setText("B"); });
        field.copy();
        QCOMPARE(copied.count(),1); QCOMPARE(copied.takeFirst().first().toString(),QString("A"));
        QCOMPARE(clipboard->text(),QString("A"));
        QTRY_COMPARE(field.text(),QString("B"));
        QCOMPARE(button->accessibleName(),QString("复制全部内容"));
        QCOMPARE(button->toolTip(),button->accessibleName());
    }
    void checkboxAndRadioInteraction()
    {
        QWidget host;
        QVBoxLayout layout(&host);
        CheckBox box("&Choice"); box.setTristate(true);
        RadioButton a("First"), b("Second");
        layout.addWidget(&box); layout.addWidget(&a); layout.addWidget(&b);
        host.show(); host.activateWindow(); box.setFocus();
        QTest::qWait(20);
        QTest::keyClick(&box, Qt::Key_Space);
        QCOMPARE(box.checkState(), Qt::PartiallyChecked);
        QTest::keyClick(&box, Qt::Key_Space);
        QCOMPARE(box.checkState(), Qt::Checked);
        QTest::keyClick(&box, Qt::Key_Space);
        QCOMPARE(box.checkState(), Qt::Unchecked);
        box.setLayoutDirection(Qt::RightToLeft);
        QStyleOptionButton opt; opt.initFrom(&box); opt.text = box.text();
        const QRect indicator = box.style()->subElementRect(QStyle::SE_CheckBoxIndicator, &opt, &box);
        QVERIFY(indicator.center().x() > box.width()/2);
        QTest::mouseClick(&box, Qt::LeftButton, Qt::NoModifier, indicator.center());
        QCOMPARE(box.checkState(), Qt::PartiallyChecked);
        box.setEnabled(false); QTest::keyClick(&box, Qt::Key_Space);
        QCOMPARE(box.checkState(), Qt::PartiallyChecked);
        a.click(); QVERIFY(a.isChecked()); b.click(); QVERIFY(b.isChecked()); QVERIFY(!a.isChecked());
        // The public QSize API remains available and includes icon width.
        const QSize before = box.sizeHint();
        QPixmap icon(24, 16); icon.fill(Qt::red); box.setIcon(QIcon(icon));
        QVERIFY(box.sizeHint().width() > before.width());
    }
    void partialIndicatorIsDash()
    {
        QStyleOptionButton opt;
        opt.rect = QRect(0,0,16,16); opt.palette = qApp->palette();
        opt.state = QStyle::State_Enabled | QStyle::State_On | QStyle::State_NoChange;
        QImage partial(16,16,QImage::Format_ARGB32_Premultiplied); partial.fill(Qt::transparent);
        { QPainter p(&partial); qApp->style()->drawPrimitive(QStyle::PE_IndicatorCheckBox, &opt, &p); }
        opt.state &= ~QStyle::State_NoChange;
        QImage checked(16,16,QImage::Format_ARGB32_Premultiplied); checked.fill(Qt::transparent);
        { QPainter p(&checked); qApp->style()->drawPrimitive(QStyle::PE_IndicatorCheckBox, &opt, &p); }
        QVERIFY(partial != checked);
        QVERIFY(contrastRatio(partial.pixelColor(8,7), partial.pixelColor(8,4)) >= 3.0);
    }
    void multiSelectDefaultPopupSeparatesSearchAndSelection()
    {
        QWidget host; auto* layout=new QVBoxLayout(&host);
        MultiSelectComboBox combo; combo.setOptions({"Channel A","Channel B","Disabled"});
        combo.setDisabledOptions({"Disabled"}); combo.setMaxSelection(2); layout->addWidget(&combo);
        QPushButton next("Next"); layout->addWidget(&next);
        host.show(); host.activateWindow(); QTest::qWait(20);
        QTest::mouseClick(host.windowHandle(),Qt::LeftButton,Qt::NoModifier,combo.mapTo(&host,combo.rect().center()));
        QTRY_VERIFY(combo.view()->isVisible());
        QSignalSpy changed(&combo,&MultiSelectComboBox::selectionChanged);
        auto clickRow=[&](int row) { QTest::mouseClick(combo.view()->viewport(),Qt::LeftButton,Qt::NoModifier,combo.view()->visualRect(combo.model()->index(row,0)).center()); };
        clickRow(1); clickRow(2); QCOMPARE(combo.selectedOptions().size(),2);
        QCOMPARE(combo.lineEdit()->text(),QString()); QVERIFY(!combo.view()->isRowHidden(1));
        clickRow(1); QCOMPARE(combo.selectedOptions(),QStringList({"Channel B"}));
        combo.lineEdit()->setFocus(); QTest::keyClicks(combo.lineEdit(),"Channel");
        QCOMPARE(combo.lineEdit()->text(),QString("Channel")); clickRow(1);
        QCOMPARE(combo.lineEdit()->text(),QString("Channel")); QCOMPARE(changed.count(),4);
        QTest::keyClick(combo.view(),Qt::Key_Escape); QCOMPARE(combo.lineEdit()->text(),QString());
        QCOMPARE(combo.selectedOptions().size(),2);
        QTest::keyClick(&combo,Qt::Key_Down); QCOMPARE(combo.selectedOptions().size(),2);
    }
    void multiSelectKeepsDataWhenSelectAllVisibilityChanges()
    {
        MultiSelectComboBox combo;
        combo.setOptions({"Alpha","Beta","Gamma"});
        combo.setSelectedOptions({"Beta"});
        QPixmap image(12,12); image.fill(Qt::red);
        combo.setOptionIcons({{"Beta",QIcon(image)}});
        combo.setDisabledOptions({"Gamma"});
        auto* model=qobject_cast<QStandardItemModel*>(combo.model()); QVERIFY(model);
        auto* beta=model->item(2); beta->setData("business-id",Qt::UserRole+3);
        QSignalSpy changed(&combo,&MultiSelectComboBox::selectionChanged);
        combo.setShowSelectAll(false);
        QCOMPARE(combo.options(),QStringList({"Alpha","Beta","Gamma"}));
        QCOMPARE(combo.selectedOptions(),QStringList({"Beta"}));
        QCOMPARE(model->item(1),beta); QVERIFY(!beta->icon().isNull());
        QCOMPARE(beta->data(Qt::UserRole+3).toString(),QString("business-id"));
        QVERIFY(!(model->item(2)->flags()&Qt::ItemIsEnabled));
        combo.setShowSelectAll(true);
        QCOMPARE(combo.options(),QStringList({"Alpha","Beta","Gamma"}));
        QCOMPARE(combo.selectedOptions(),QStringList({"Beta"}));
        QCOMPARE(model->item(2),beta); QVERIFY(!(model->item(3)->flags()&Qt::ItemIsEnabled));
        QCOMPARE(changed.count(),0);
        combo.setDisabledOptions({}); QVERIFY(model->item(3)->flags()&Qt::ItemIsEnabled);
        // Programmatic assignment intentionally bypasses interaction-only limits.
        combo.setMaxSelection(1); combo.setSelectedOptions({"Alpha","Beta"});
        QCOMPARE(combo.selectedOptions(),QStringList({"Alpha","Beta"}));
        combo.setMaxSelection(0); QCOMPARE(combo.selectedOptions().size(),2);
    }
    void multiSelectMouseKeyboardAndLimit()
    {
        class TestMultiSelect : public MultiSelectComboBox { public: using MultiSelectComboBox::showPopup; using MultiSelectComboBox::hidePopup; };
        TestMultiSelect combo; combo.setSearchEnabled(false);
        combo.setOptions({"Alpha","Beta","Disabled"}); combo.setDisabledOptions({"Disabled"});
        combo.resize(240,36); combo.show(); combo.activateWindow(); combo.showPopup();
        QTRY_VERIFY(combo.view()->isVisible());
        auto* model=qobject_cast<QStandardItemModel*>(combo.model()); QVERIFY(model);
        QSignalSpy changed(&combo,&MultiSelectComboBox::selectionChanged),limit(&combo,&MultiSelectComboBox::selectionLimitReached);
        auto* popup=combo.view()->window(); QVERIFY(popup->windowHandle());
        const auto clickRow=[&](int row) {
            const QPoint position=combo.view()->viewport()->mapTo(popup,combo.view()->visualRect(model->index(row,0)).center());
            QTest::mouseClick(popup->windowHandle(),Qt::LeftButton,Qt::NoModifier,position);
        };
        clickRow(1); QCOMPARE(combo.selectedOptions(),QStringList({"Alpha"}));
        QCOMPARE(changed.count(),1); QVERIFY(combo.view()->isVisible());
        clickRow(2); QCOMPARE(combo.selectedOptions(),QStringList({"Alpha","Beta"}));
        QCOMPARE(changed.count(),2); QVERIFY(combo.view()->isVisible());
        clickRow(3); QCOMPARE(changed.count(),2); QVERIFY(combo.view()->isVisible());
        combo.view()->setCurrentIndex(model->index(2,0)); combo.view()->setFocus();
        QTest::keyClick(combo.view(),Qt::Key_Space);
        QCOMPARE(combo.selectedOptions(),QStringList({"Alpha"})); QCOMPARE(changed.count(),3);
        combo.setMaxSelection(1); QTest::keyClick(combo.view(),Qt::Key_Space);
        QCOMPARE(changed.count(),3); QCOMPARE(limit.count(),1); QVERIFY(combo.view()->isVisible());
        combo.setDisabledOptions({}); combo.setMaxSelection(0);
        clickRow(3); QCOMPARE(combo.selectedOptions(),QStringList({"Alpha","Disabled"})); QCOMPARE(changed.count(),4);
        QTest::keyClick(combo.view(),Qt::Key_Return); QVERIFY(!combo.view()->isVisible()); QVERIFY(combo.lineEdit()->text().isEmpty());
        QCOMPARE(combo.toolTip(),QString("Alpha, Disabled"));
        combo.showPopup(); QTRY_VERIFY(combo.view()->isVisible());
        QTest::keyClick(combo.view(),Qt::Key_Escape); QVERIFY(!combo.view()->isVisible());
        QCOMPARE(combo.selectedOptions(),QStringList({"Alpha","Disabled"}));
        combo.showPopup(); QTRY_VERIFY(combo.view()->isVisible());
        const QPoint outside=popup->mapFromGlobal(combo.mapToGlobal(QPoint(-20,-20)));
        QTest::mouseClick(popup->windowHandle(),Qt::LeftButton,Qt::NoModifier,outside);
        QVERIFY(!combo.view()->isVisible()); QVERIFY(combo.lineEdit()->text().isEmpty());
        QCOMPARE(combo.toolTip(),QString("Alpha, Disabled"));
    }
    void multiSelectSearchKeepsKeyboardTargetVisibleAndEnabled()
    {
        class TestMultiSelect : public MultiSelectComboBox { public: using MultiSelectComboBox::showPopup; using MultiSelectComboBox::hidePopup; };
        TestMultiSelect combo; combo.setOptions({"Alpha","Beta","Bravo"});
        combo.setDisabledOptions({"Beta"}); combo.resize(240,36); combo.show(); combo.showPopup();
        QTRY_VERIFY(combo.view()->isVisible());
        auto* model=qobject_cast<QStandardItemModel*>(combo.model()); QVERIFY(model);
        QCOMPARE(combo.view()->currentIndex().data().toString(),QString("Alpha"));
        QSignalSpy changed(&combo,&MultiSelectComboBox::selectionChanged);
        combo.lineEdit()->setText("B");
        QCOMPARE(combo.view()->currentIndex().data().toString(),QString("Bravo"));
        combo.view()->setFocus(); QTest::keyClick(combo.view(),Qt::Key_Space);
        QCOMPARE(combo.selectedOptions(),QStringList({"Bravo"})); QCOMPARE(changed.count(),1);
        combo.lineEdit()->setText("no matching option"); QVERIFY(!combo.view()->currentIndex().isValid());
        combo.view()->setFocus(); QTest::keyClick(combo.view(),Qt::Key_Space);
        QCOMPARE(combo.selectedOptions(),QStringList({"Bravo"})); QCOMPARE(changed.count(),1);
        combo.lineEdit()->setText("Beta"); QVERIFY(!combo.view()->currentIndex().isValid());
        combo.setDisabledOptions({}); QCOMPARE(combo.view()->currentIndex().data().toString(),QString("Beta"));
        combo.view()->setFocus(); QTest::keyClick(combo.view(),Qt::Key_Space);
        QCOMPARE(combo.selectedOptions(),QStringList({"Beta","Bravo"})); QCOMPARE(changed.count(),2);
        combo.hidePopup(); combo.setDisabledOptions({"Alpha","Beta","Bravo"});
        combo.setSelectedOptions({"Alpha","Beta","Bravo"});
        QCOMPARE(model->item(0)->checkState(),Qt::Unchecked); // No enabled options do not imply "all selected".
        combo.setSearchEnabled(false); combo.showPopup(); QTRY_VERIFY(combo.view()->isVisible());
        QVERIFY(!combo.view()->currentIndex().isValid()); changed.clear();
        combo.view()->setFocus(); QTest::keyClick(combo.view(),Qt::Key_Space); QCOMPARE(changed.count(),0);
        combo.hidePopup();
    }
    void multiSelectSearchModeRestoresAfterClose()
    {
        class TestMultiSelect : public MultiSelectComboBox { public: using MultiSelectComboBox::showPopup; using MultiSelectComboBox::hidePopup; };
        TestMultiSelect combo; combo.setOptions({"Alpha","Beta"}); combo.setSelectedOptions({"Beta"});
        combo.resize(240,36); combo.show(); combo.showPopup(); QTRY_VERIFY(combo.view()->isVisible());
        auto* list=qobject_cast<QListView*>(combo.view()); QVERIFY(list);
        QVERIFY(!combo.lineEdit()->isReadOnly()); combo.lineEdit()->setText("Alpha");
        QVERIFY(list->isRowHidden(0)); QVERIFY(!list->isRowHidden(1)); QVERIFY(list->isRowHidden(2));
        // Toggling the special row preserves the active query and selected item.
        combo.setShowSelectAll(false); QCOMPARE(combo.lineEdit()->text(),QString("Alpha"));
        QCOMPARE(combo.selectedOptions(),QStringList({"Beta"})); QVERIFY(!list->isRowHidden(0)); QVERIFY(list->isRowHidden(1));
        combo.setShowSelectAll(true); QCOMPARE(combo.lineEdit()->text(),QString("Alpha"));
        combo.setSearchEnabled(false); QVERIFY(combo.lineEdit()->text().isEmpty()); QCOMPARE(combo.toolTip(),QString("Beta"));
        for(int row=0;row<combo.count();++row)QVERIFY(!list->isRowHidden(row));
        combo.hidePopup(); QVERIFY(combo.lineEdit()->text().isEmpty()); QCOMPARE(combo.toolTip(),QString("Beta"));
        combo.setSearchEnabled(true); combo.showPopup(); QTRY_VERIFY(combo.view()->isVisible());
        QVERIFY(!combo.lineEdit()->isReadOnly()); QVERIFY(combo.lineEdit()->text().isEmpty());
        combo.lineEdit()->setText("Beta"); QVERIFY(list->isRowHidden(1));
        QTest::keyClick(combo.lineEdit(),Qt::Key_Escape); QVERIFY(!combo.view()->isVisible());
        QCOMPARE(combo.toolTip(),QString("Beta")); QVERIFY(combo.lineEdit()->text().isEmpty());
        for(int row=0;row<combo.count();++row)QVERIFY(!list->isRowHidden(row));
        combo.showPopup(); QTRY_VERIFY(combo.view()->isVisible());
        combo.lineEdit()->setText("Alpha");
        QTest::keyClick(combo.lineEdit(),Qt::Key_Return); QVERIFY(!combo.view()->isVisible());
        QCOMPARE(combo.toolTip(),QString("Beta")); QVERIFY(combo.lineEdit()->text().isEmpty());
    }
    void toggleSwitchOwnsAnimationAndCentersInAllocatedSpace()
    {
        auto* toggle=new ToggleSwitch;
        QPointer<QPropertyAnimation> animation=toggle->findChild<QPropertyAnimation*>();
        QVERIFY(animation); QCOMPARE(animation->parent(),toggle);
        QCOMPARE(toggle->sizePolicy().horizontalPolicy(),QSizePolicy::Fixed);
        toggle->resize(120,60); toggle->setOffColor(QColor("#ff0000"));
        toggle->setKnobColor(QColor("#ff0000")); toggle->show();
        QTest::qWait(10);
        auto redBounds=[](const QImage& image) {
            QRect result;
            for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x) {
                const auto c=image.pixelColor(x,y);
                if(c.red()>220 && c.green()<30 && c.blue()<30)result=result.united(QRect(x,y,1,1));
            }
            return result;
        };
        const auto first=render(*toggle); const QRect glyph=redBounds(first);
        QVERIFY(!glyph.isEmpty()); QVERIFY(qAbs(glyph.center().x()-first.rect().center().x())<=1);
        QVERIFY(qAbs(glyph.center().y()-first.rect().center().y())<=1);
        // An explicit color setter must repaint even when the state stays unchecked.
        toggle->setOffColor(Qt::green); toggle->setKnobColor(Qt::green);
        QTest::qWait(10); QVERIFY(redBounds(render(*toggle)).isEmpty());
        toggle->setChecked(true); QTRY_VERIFY(toggle->property("offset").toReal()>.99);
        toggle->setLayoutDirection(Qt::RightToLeft); QVERIFY(!render(*toggle).isNull());
        toggle->resize(22,12); QVERIFY(!render(*toggle).isNull());
        delete toggle; QVERIFY(animation.isNull());
    }
    void buttonAndSwitchKeyboard()
    {
        PushButton button("&Apply"); button.setCheckable(true); button.show();
        QSignalSpy clicks(&button, &QPushButton::clicked);
        QTest::keyClick(&button, Qt::Key_Space);
        QCOMPARE(clicks.count(), 1); QVERIFY(button.isChecked());
        button.setEnabled(false); button.click();
        QCOMPARE(clicks.count(), 1);
        ToggleSwitch toggle; toggle.show(); toggle.setFocus();
        QTest::keyClick(&toggle, Qt::Key_Space);
        QVERIFY(toggle.isChecked());
        QTRY_VERIFY(toggle.property("offset").toReal() > .99);
        toggle.setChecked(false);
        QTRY_VERIFY(toggle.property("offset").toReal() < .01);
    }
    void sliderGeometryAndDrag_data()
    {
        QTest::addColumn<bool>("vertical"); QTest::addColumn<bool>("rtl"); QTest::addColumn<bool>("inverted");
        for (bool vertical : {false,true}) for (bool rtl : {false,true}) for (bool inverted : {false,true})
            QTest::newRow(qPrintable(QString("v%1-rtl%2-inv%3").arg(vertical).arg(rtl).arg(inverted)))
                << vertical << rtl << inverted;
    }
    void sliderGeometryAndDrag()
    {
        QFETCH(bool, vertical); QFETCH(bool, rtl); QFETCH(bool, inverted);
        TestSlider slider(vertical ? Qt::Vertical : Qt::Horizontal);
        slider.resize(vertical ? QSize(32,220) : QSize(220,32));
        slider.setLayoutDirection(rtl ? Qt::RightToLeft : Qt::LeftToRight);
        slider.setInvertedAppearance(inverted); slider.setRange(0,100); slider.show();
        for (int value : {0,50,100}) {
            slider.setValue(value); const auto opt = slider.option();
            const QRect handle = slider.style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle, &slider);
            QVERIFY(slider.rect().contains(handle));
            QCOMPARE(slider.style()->hitTestComplexControl(QStyle::CC_Slider, &opt, handle.center(), &slider), QStyle::SC_SliderHandle);
        }
        slider.setValue(50); auto opt = slider.option();
        const QRect handle = slider.style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle, &slider);
        const QPoint end = handle.center() + (vertical ? QPoint(0,30) : QPoint(30,0));
        QTest::mousePress(&slider, Qt::LeftButton, Qt::NoModifier, handle.center());
        QMouseEvent move(QEvent::MouseMove, end, slider.mapToGlobal(end), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&slider, &move);
        QTest::mouseRelease(&slider, Qt::LeftButton, Qt::NoModifier, end);
        QVERIFY(slider.value() != 50);
        QCOMPARE(slider.value() < 50, opt.upsideDown);
        slider.setValue(50); QTest::keyClick(&slider, Qt::Key_Right); QVERIFY(slider.value() != 50);
    }
    void progressDirectionsAndLimits()
    {
        TestProgress bar; bar.resize(200,24); bar.setTextVisible(false); bar.setRange(0,100); bar.setValue(25);
        const QColor fill = bar.palette().color(QPalette::Highlight);
        auto image = render(bar);
        QCOMPARE(image.pixelColor(12,12), fill); QVERIFY(image.pixelColor(180,12) != fill);
        bar.setInvertedAppearance(true); image = render(bar);
        QCOMPARE(image.pixelColor(180,12), fill); QVERIFY(image.pixelColor(12,12) != fill);
        bar.setLayoutDirection(Qt::RightToLeft); image = render(bar);
        QCOMPARE(image.pixelColor(12,12), fill);
        bar.setOrientation(Qt::Vertical); bar.resize(24,200); bar.setInvertedAppearance(false); image = render(bar);
        QCOMPARE(image.pixelColor(12,180), fill); QVERIFY(image.pixelColor(12,12) != fill);
        bar.setInvertedAppearance(true); image = render(bar); QCOMPARE(image.pixelColor(12,12), fill);
        bar.setOrientation(Qt::Horizontal); bar.resize(200,24); bar.setInvertedAppearance(false); bar.setLayoutDirection(Qt::LeftToRight);
        bar.setRange(std::numeric_limits<int>::min(), std::numeric_limits<int>::max()); bar.setValue(0);
        image = render(bar); QCOMPARE(image.pixelColor(12,12), fill); QVERIFY(image.pixelColor(180,12) != fill);
        bar.reset(); image = render(bar); QVERIFY(image.pixelColor(12,12) != fill);
        bar.setRange(10,110); bar.setValue(60); bar.setFormat("%v/%m (%p%)");
        QCOMPARE(bar.text(), QString("60/100 (50%)"));
    }
    void busyIndicatorKeepsExplicitColor()
    {
        BusyIndicator indicator; indicator.stop(); indicator.resize(24,24);
        const QColor custom("#ff0080"); indicator.setColor(custom);
        QCOMPARE(render(indicator).pixelColor(18,12), custom);
        auto* mgr = StyleManagerAdapter::instance();
        QVERIFY(mgr->setCurrentTheme("light")); QVERIFY(mgr->updateTheme());
        QCOMPARE(render(indicator).pixelColor(18,12), custom);
        QVERIFY(mgr->setCurrentTheme("dark")); QVERIFY(mgr->updateTheme());
    }
    void busyProgressAnimates()
    {
        ProgressBar bar; bar.setRange(0,0); bar.resize(220,24); bar.show();
        QTest::qWait(50); const QImage before = render(bar);
        QTest::qWait(180); QVERIFY(render(bar) != before);
        bar.setRange(0,100); bar.setValue(30);
    }
    void complexControlsKeepInput()
    {
        QWidget host; QVBoxLayout layout(&host);
        QLineEdit line; QComboBox combo; QSpinBox spin; QToolButton tool;
        QMenu menu; menu.addAction("Action"); tool.setMenu(&menu); tool.setPopupMode(QToolButton::MenuButtonPopup);
        combo.addItems({"One","Two","Three"}); spin.setRange(0,9);
        layout.addWidget(&line); layout.addWidget(&combo); layout.addWidget(&spin); layout.addWidget(&tool);
        host.show(); QTest::keyClicks(&line, "input"); QCOMPARE(line.text(), QString("input"));
        QTest::keyClick(&combo, Qt::Key_Down); QCOMPARE(combo.currentIndex(),1);
        QTest::keyClick(&spin, Qt::Key_Up); QCOMPARE(spin.value(),1);
        QStyleOptionSpinBox so; so.initFrom(&spin); so.subControls = QStyle::SC_All;
        so.buttonSymbols = spin.buttonSymbols(); so.stepEnabled = QAbstractSpinBox::StepUpEnabled | QAbstractSpinBox::StepDownEnabled;
        QRect up = spin.style()->subControlRect(QStyle::CC_SpinBox,&so,QStyle::SC_SpinBoxUp,&spin);
        QTest::mouseClick(&spin,Qt::LeftButton,Qt::NoModifier,up.center()); QCOMPARE(spin.value(),2);
        combo.showPopup(); QVERIFY(combo.view()->isVisible()); combo.hidePopup();
        QSignalSpy clicked(&tool,&QToolButton::clicked);
        QTest::mouseClick(&tool,Qt::LeftButton,Qt::NoModifier,QPoint(4,tool.height()/2)); QCOMPARE(clicked.count(),1);
        bool menuShown = false;
        QTimer::singleShot(50, &menu, [&] { menuShown = menu.isVisible(); menu.close(); });
        QTest::mouseClick(&tool,Qt::LeftButton,Qt::NoModifier,QPoint(tool.width()-3,tool.height()/2));
        QVERIFY(menuShown); QCOMPARE(clicked.count(),1);
        for (QWidget* child : host.findChildren<QWidget*>()) QVERIFY(child->styleSheet().isEmpty());
    }
    void titleBarDisabledOverflowAndEditingContinuity()
    {
        QWidget host; auto* layout=new QVBoxLayout(&host); auto* title=new CustomTitleBar(&host);
        layout->addWidget(title); layout->addStretch(); title->attachToWindow(&host);
        title->setSettingsVisible(true); title->setUserVisible(true); title->setSearchVisible(true);
        host.resize(UiMetrics::size(&host,1150,240)); host.show(); host.activateWindow(); QTest::qWait(15);
        auto* edit=title->searchEdit(); title->setSearchText("abcdef"); edit->setFocus(); edit->setCursorPosition(2);
        QTest::keyClicks(edit,"xy"); QCOMPARE(edit->text(),QString("abxycdef"));
        QTest::keyClick(edit,Qt::Key_Z,Qt::ControlModifier); QCOMPARE(edit->text(),QString("abcdef"));
        edit->setCursorPosition(2); host.resize(UiMetrics::size(&host,640,240)); QTest::qWait(15);
        auto* popupEdit=title->findChild<QLineEdit*>("TitleBarPopupSearchEdit"); QVERIFY(popupEdit->isVisible());
        QCOMPARE(popupEdit->cursorPosition(),2);
        QTest::keyClick(popupEdit,Qt::Key_Escape);
        host.resize(UiMetrics::size(&host,320,240)); QTest::qWait(15);
        auto* more=title->findChild<QToolButton*>("TitleBarMoreButton"); QVERIFY(more);
        QSignalSpy settings(title,&CustomTitleBar::settingsRequested), user(title,&CustomTitleBar::userRequested);
        title->settingsButton()->setEnabled(false); title->userButton()->setEnabled(false);
        auto actions=more->menu()->actions();
        QVERIFY(actions.size()>=2); QVERIFY(!actions[0]->isEnabled()); QVERIFY(!actions[1]->isEnabled());
        actions[0]->trigger(); actions[1]->trigger(); QCOMPARE(settings.count(),0); QCOMPARE(user.count(),0);
        title->settingsButton()->setEnabled(true); title->userButton()->setEnabled(true);
        QVERIFY(actions[0]->isEnabled()); QVERIFY(actions[1]->isEnabled());
        actions[0]->trigger(); actions[1]->trigger(); QCOMPARE(settings.count(),1); QCOMPARE(user.count(),1);
    }
    void titleBarSearchAndOverflow()
    {
        QWidget window; auto* layout=new QVBoxLayout(&window); layout->setContentsMargins(0,0,0,0);
        auto* title=new CustomTitleBar(&window); layout->addWidget(title); layout->addStretch(); title->attachToWindow(&window);
        title->setSearchVisible(true); title->setSettingsVisible(true); title->setUserVisible(true);
        window.resize(UiMetrics::size(&window,1100,240)); window.show(); window.activateWindow(); QTest::qWait(15);
        QSignalSpy text(title,&CustomTitleBar::searchTextChanged),submit(title,&CustomTitleBar::searchSubmitted);
        title->setSearchText("station_1"); QCOMPARE(text.count(),1); title->setSearchText("station_1"); QCOMPARE(text.count(),1);
        title->focusSearch(); QVERIFY(title->searchEdit()->hasFocus());
        QTest::keyClick(title->searchEdit(),Qt::Key_Return); QCOMPARE(submit.count(),1); QCOMPARE(submit.last().first().toString(),QString("station_1"));
        window.resize(UiMetrics::size(&window,640,240)); QApplication::processEvents(); QVERIFY(title->searchEdit()->isHidden());
        title->settingsButton()->setFocus();
        QTest::keyClick(title->settingsButton(),Qt::Key_K,Qt::ControlModifier); QApplication::processEvents();
        auto* popup=title->findChild<QFrame*>("TitleBarSearchPopup"); auto* input=title->findChild<QLineEdit*>("TitleBarPopupSearchEdit");
        QVERIFY(popup && input); QVERIFY(popup->isVisible()); QCOMPARE(input->text(),QString("station_1"));
        input->setText("new query"); QCOMPARE(title->searchText(),QString("new query")); QCOMPARE(text.count(),2);
        QTest::keyClick(input,Qt::Key_Return); QCOMPARE(submit.count(),2); QVERIFY(!popup->isVisible());
        title->focusSearch(); QVERIFY(popup->isVisible()); QTest::keyClick(input,Qt::Key_Escape); QTRY_VERIFY(!popup->isVisible());
        title->setSearchVisible(false); title->focusSearch(); QVERIFY(!popup->isVisible());
        window.resize(UiMetrics::size(&window,240,240)); QApplication::processEvents();
        auto* more=title->findChild<QToolButton*>("TitleBarMoreButton"); QVERIFY(!more->isHidden());
        QSignalSpy settings(title,&CustomTitleBar::settingsRequested);
        const auto actions=more->menu()->actions(); QVERIFY(!actions.isEmpty()); actions.first()->trigger(); QCOMPARE(settings.count(),1);
        title->setSearchVisible(true); title->setProfile(CustomTitleBar::Profile::Dialog); title->focusSearch(); QVERIFY(!popup->isVisible());
    }
    void hiddenSpinnerDoesNotTick()
    {
        BusyIndicator spinner;
        auto* timer = spinner.findChild<QTimer*>(); QVERIFY(timer);
        QVERIFY(spinner.isRunning()); QVERIFY(!timer->isActive());
        spinner.show(); QTest::qWait(20); QVERIFY(timer->isActive());
        spinner.hide(); QVERIFY(!timer->isActive()); QVERIFY(spinner.isRunning());
        spinner.show(); QTest::qWait(20); QVERIFY(timer->isActive());
        spinner.stop(); spinner.hide(); spinner.show(); QVERIFY(!timer->isActive());
    }
    void dateRangePresetsAndTimeZone()
    {
        DateRangePicker picker;
        QCOMPARE(picker.range().first.date(),QDate::currentDate());
        picker.setIncludeTime(true); picker.setTimeZone(QTimeZone("UTC"));
        QSignalSpy changes(&picker,&DateRangePicker::rangeChanged);
        const QDateTime start(QDate(2026,10,20),QTime(9,30),QTimeZone("UTC"));
        const QDateTime end(QDate(2026,10,22),QTime(18,15),QTimeZone("UTC"));
        picker.setRange(start,end); QCOMPARE(changes.count(),1);
        QCOMPARE(picker.range().first,start); QCOMPARE(picker.range().second,end);
        QCOMPARE(picker.range().first.timeZone(),QTimeZone("UTC"));
        picker.setRange(end,start); QCOMPARE(picker.range().first,start); QCOMPARE(picker.range().second,end);
        picker.setTimeZone(QTimeZone("Asia/Shanghai"));
        QCOMPARE(picker.range().first.time(),QTime(9,30));
        QCOMPARE(picker.range().first.timeZone(),QTimeZone("Asia/Shanghai"));
        picker.setIncludeTime(false); QCOMPARE(picker.range().first.time(),QTime(0,0));
    }
    void dateRangeRejectsDaylightSavingGap()
    {
        const QTimeZone newYork("America/New_York");
        if (!newYork.isValid()) QSKIP("Timezone database lacks America/New_York");
        DateRangePicker picker;
        picker.setIncludeTime(true);
        const QTimeZone utc("UTC");
        picker.setTimeZone(utc);
        const QDate date(2025,3,9);
        const QDateTime start(date,QTime(2,30),utc), end(date,QTime(4,30),utc);
        picker.setRange(start,end);
        picker.show();
        QSignalSpy changed(&picker,&DateRangePicker::rangeChanged);
        picker.setTimeZone(newYork);
        QCOMPARE(picker.timeZone(),utc);
        QCOMPARE(picker.range().first,start); QCOMPARE(picker.range().second,end);
        QCOMPARE(changed.count(),0);
        auto* startEdit=picker.findChildren<QDateEdit*>().first();
        QVERIFY(!startEdit->accessibleName().isEmpty());
        QVERIFY(!startEdit->accessibleDescription().isEmpty());
        picker.setRange(QDateTime(date,QTime(3,30),utc),end);
        picker.setTimeZone(newYork);
        QCOMPARE(changed.count(),2);
        QCOMPARE(picker.range().first.time(),QTime(3,30));
        QVERIFY(startEdit->accessibleDescription().isEmpty());
    }
    void dateRangeFocusAndTranslatedPresetKeys()
    {
        struct Translator : QTranslator {
            bool isEmpty() const override { return false; }
            QString translate(const char*,const char* source,const char*,int) const override {
                const QString text=QString::fromUtf8(source);
                if(text==QString("近7天")) return "Last seven days";
                if(text==QString("昨天")) return "Yesterday";
                return {};
            }
        } translator;
        QWidget host;
        auto* layout=new QVBoxLayout(&host);
        auto* picker=new DateRangePicker(&host);
        auto* next=new QLineEdit(&host);
        layout->addWidget(picker); layout->addWidget(next);
        picker->setTimeZone(QTimeZone("UTC")); picker->setIncludeTime(true);
        host.show(); host.activateWindow();
        auto dates=picker->findChildren<QDateEdit*>(QString(),Qt::FindDirectChildrenOnly);
        auto times=picker->findChildren<QTimeEdit*>(QString(),Qt::FindDirectChildrenOnly);
        auto combos=picker->findChildren<QComboBox*>(QString(),Qt::FindDirectChildrenOnly);
        QCOMPARE(dates.size(),2); QCOMPARE(times.size(),2); QCOMPARE(combos.size(),2);
        dates.first()->setFocus(); QTest::qWait(10);
        for(QWidget* expected:QList<QWidget*>({dates.last(),times.first(),times.last(),combos.first(),combos.last(),next})) {
            // Qt date/time editors traverse their internal sections before leaving the editor.
            QWidget* previous=QApplication::focusWidget();
            for(int i=0;i<5 && QApplication::focusWidget()==previous;++i)
                QTest::keyClick(host.windowHandle(),Qt::Key_Tab);
            QCOMPARE(QApplication::focusWidget(),expected);
        }
        auto* preset=combos.first();
        preset->setCurrentIndex(preset->findText("近7天"));
        const auto oldRange=picker->range(); const int key=preset->currentData().toInt();
        QSignalSpy changes(picker,&DateRangePicker::rangeChanged);
        QVERIFY(qApp->installTranslator(&translator));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::LanguageChange);
        QCOMPARE(preset->currentText(),QString("Last seven days")); QCOMPARE(preset->currentData().toInt(),key);
        QCOMPARE(picker->range(),oldRange); QCOMPARE(changes.count(),0);
        preset->setCurrentIndex(preset->findText("Yesterday"));
        QCOMPARE(picker->range().first.date(),QDateTime::currentDateTimeUtc().date().addDays(-1));
        QCOMPARE(changes.count(),1);
        qApp->removeTranslator(&translator);
    }

};
int runInputsTests() { InputsTests checks; char name[]="basewidgets.Inputs"; char* args[]={name,nullptr}; return QTest::qExec(&checks,1,args); }
#include "TestInputs.moc"

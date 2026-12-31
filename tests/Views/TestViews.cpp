#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Containers/ResultState.h>
#include <QMenu>
#include <QTranslator>
#include <QDialog>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QAbstractProxyModel>
#include <basewidgets/Views/TreeTable.h>
#include <basewidgets/Views/DashboardNavigation.h>
#include "../support/TestSupport.h"

class ViewsTests : public QObject {
    Q_OBJECT
    QTemporaryDir output;
private slots:
    void collapsibleDashboardNavigation()
    {
        DashboardNavigation nav;
        nav.setSidebarWidth(193);
        nav.addSection("Status");
        nav.addEntry("Storage",42);
        nav.selectEntry(42);
        nav.show();
        const int wide=nav.width();
        auto* handle=nav.findChild<QAbstractButton*>("SidebarHandle");
        QVERIFY(handle);
        QTest::keyClick(handle,Qt::Key_Space);
        QVERIFY(nav.isCollapsed() && nav.width()<wide);
        handle->click();
        QVERIFY(!nav.isCollapsed());
        QCOMPARE(nav.width(),wide);
        QCOMPARE(nav.getCurrentButton(),42);
        QVERIFY(!nav.item(1)->isHidden());
    }

    void detailedPagination()
    {
        Pagination p;
        p.setConfig({6,2,true});
        p.setPageCount(14);
        p.resize(1500,100);
        p.show();
        QApplication::processEvents();
        QSet<int> visible;
        for(auto* button:p.findChildren<PushButton*>())
            if(button->isVisible() && button->property("pageNumber").isValid())
                visible.insert(button->property("pageNumber").toInt());
        QCOMPARE(visible,QSet<int>({1,2,3,4,13,14}));
        auto* jump=p.findChild<QSpinBox*>("PageJump");
        auto* go=p.findChild<PushButton*>("PaginationGo");
        QVERIFY(go && go->isVisible() && jump);
        QSignalSpy changed(&p,&Pagination::currentPageChanged);
        jump->setFocus();
        jump->selectAll();
        QTest::keyClicks(jump,"12");
        QTest::mouseClick(go,Qt::LeftButton);
        QCOMPARE(p.currentPage(),11);
        QCOMPARE(changed.count(),1);
        p.setPageCount(1);
        QVERIFY(go->isHidden());
        p.setPageCount(14);
        p.setConfig({});
        QVERIFY(go->isHidden());
    }

    void movedFilterColumnFollowsFieldInBothDirections()
    {
        class Source final : public QAbstractTableModel {
        public:
            QStringList fields{"ID","Name","Type"};
            int rowCount(const QModelIndex& parent={}) const override { return parent.isValid()?0:3; }
            int columnCount(const QModelIndex& parent={}) const override { return parent.isValid()?0:fields.size(); }
            QVariant data(const QModelIndex& index,int role) const override {
                if (!index.isValid() || role!=Qt::DisplayRole) return {};
                return fields.at(index.column())+QString::number(index.row());
            }
            QVariant headerData(int section,Qt::Orientation o,int role) const override {
                return o==Qt::Horizontal && role==Qt::DisplayRole ? fields.value(section) : QVariant();
            }
            void moveField(int from,int to) {
                if (!beginMoveColumns({},from,from,{},to)) return;
                fields.move(from,to>from ? to-1 : to); endMoveColumns();
            }
        } source;
        AdvancedTable table; table.setSourceModel(&source); table.setFilterColumn(1); table.setFilterText("Name1");
        table.setPinnedRows({1}); table.setRowChecked(source.index(1,0),true);
        auto* combo=table.findChild<QComboBox*>(); QVERIFY(combo);
        for (auto move:{qMakePair(1,0),qMakePair(0,3),qMakePair(0,3),qMakePair(2,0)}) {
            source.moveField(move.first,move.second);
            QCOMPARE(combo->currentText(),QString("Name")); QCOMPARE(table.pager()->totalRows(),1);
            QCOMPARE(table.sortFilterProxy()->filterKeyColumn(),source.fields.indexOf("Name"));
            QCOMPARE(table.pager()->pinnedRowCount(),1); QVERIFY(table.isRowChecked(source.index(1,0)));
            const auto path=output.filePath("columns.csv"); QVERIFY(table.exportCsvToFile(path,false));
            QFile csv(path); QVERIFY(csv.open(QIODevice::ReadOnly)); QCOMPARE(csv.readAll().trimmed().split(',').at(source.fields.indexOf("Name")),QByteArray("Name1"));
            QTest::keyClick(table.findChild<QLineEdit*>("AdvancedTableFilter"),Qt::Key_Return);
            QCOMPARE(table.pager()->totalRows(),1);
        }
    }
    void pendingFilterDoesNotMoveHeader()
    {
        AdvancedTable table; QStandardItemModel model(90,2);
        for (int r=0;r<90;++r) model.setData(model.index(r,0),QString("Task%1").arg(r));
        table.setSourceModel(&model); table.resize(1200,800); table.show(); QTest::qWait(20);
        auto* input=table.findChild<QLineEdit*>("AdvancedTableFilter");
        const auto y=table.header()->mapTo(&table,QPoint()).y();
        QSignalSpy changes(&table,&AdvancedTable::filterChanged); QTest::keyClicks(input,"Task");
        for (int i=0;i<16;++i) { QTest::qWait(22); QCOMPARE(table.header()->mapTo(&table,QPoint()).y(),y); }
        QCOMPARE(changes.count(),1); QCOMPARE(table.pager()->totalRows(),90);
    }
    void contextSelectionHonorsMode()
    {
        AdvancedTable table; QStandardItemModel source(50,2); table.setSourceModel(&source);
        table.setRowChecked(source.index(32,0),true); table.resize(900,600); table.show(); QTest::qWait(15);
        QPointer<QMenu> popup; connect(&table,&AdvancedTable::prepareContextMenu,this,[&](QMenu* menu){ popup=menu; });
        for (auto mode:{QAbstractItemView::NoSelection,QAbstractItemView::SingleSelection,QAbstractItemView::ExtendedSelection}) {
            table.setSelectionMode(mode); table.view()->clearSelection();
            table.view()->customContextMenuRequested(table.view()->visualRect(table.pager()->index(0,0)).center());
            QVERIFY(popup); auto* all=popup->findChild<QAction*>("selectPage"); QVERIFY(all);
            QCOMPARE(all->isEnabled(),mode==QAbstractItemView::ExtendedSelection);
            if (all->isEnabled()) all->trigger();
            QCOMPARE(table.selectedSourceRows().size(),mode==QAbstractItemView::NoSelection ? 0 : mode==QAbstractItemView::SingleSelection ? 1 : 20);
            QCOMPARE(table.checkedSourceRows(),QModelIndexList{source.index(32,0)}); popup->close();
        }
    }
    void sameBodyDifferentMessageResetsReadingPosition()
    {
        NotificationModel model; NotificationPanel panel; panel.setModel(&model);
        NotificationMessage item; item.id="a"; item.title="Title"; item.body=QString("line\n").repeated(150);
        model.addMessage(item); item.id="b"; model.addMessage(item);
        panel.resize(450,420); panel.show(); panel.openMessage("a"); QTest::qWait(10);
        auto* body=panel.findChild<QPlainTextEdit*>("NotificationBody"); QVERIFY(body);
        body->selectAll(); auto* bar=body->verticalScrollBar(); bar->setValue(bar->maximum()); QVERIFY(bar->value()>0);
        item.id="a"; item.title="Updated"; model.addMessage(item); QVERIFY(bar->value()>0); QVERIFY(body->textCursor().hasSelection());
        panel.openMessage("b"); QCOMPARE(bar->value(),0); QVERIFY(!body->textCursor().hasSelection());
    }
    void tableReturnStaysInsideDialog()
    {
        QDialog dialog; QVBoxLayout layout(&dialog); AdvancedTable table; QStandardItemModel model(90,2);
        table.setSourceModel(&model); layout.addWidget(&table); QPushButton submit("Submit"); layout.addWidget(&submit);
        submit.setDefault(true); dialog.resize(1000,640); dialog.show(); dialog.activateWindow(); QTest::qWait(10);
        auto* jump=table.findChild<QSpinBox*>("PageJump"); QVERIFY(jump);
        QSignalSpy clicks(&submit,&QPushButton::clicked),activation(&table,&AdvancedTable::sourceActivated);
        for (auto key:{Qt::Key_Return,Qt::Key_Enter}) {
            table.pager()->setCurrentPage(0); jump->setFocus(); jump->selectAll(); QTest::keyClicks(jump,"3");
            QTest::keyClick(jump,key); QCOMPARE(table.pager()->currentPage(),2); QCOMPARE(clicks.count(),0);
            auto* view=table.view(); view->setFocus(); view->setCurrentIndex(table.pager()->index(0,0));
            QTest::keyClick(view,key); QCOMPARE(activation.count(),1); activation.clear(); QCOMPARE(clicks.count(),0);
            view->edit(view->currentIndex()); auto* editor=qobject_cast<QLineEdit*>(QApplication::focusWidget()); QVERIFY(editor);
            editor->setText("value"); QTest::keyClick(editor,key); QApplication::processEvents();
            QCOMPARE(clicks.count(),0); QCOMPARE(activation.count(),0);
        }
        submit.setFocus(); QTest::keyClick(&submit,Qt::Key_Return); QCOMPARE(clicks.count(),1);
    }
    void columnsTrackFilterPinsAndChecks()
    {
        AdvancedTable table; QStandardItemModel source(90,2); source.setHorizontalHeaderLabels({"ID","Name"});
        for (int r=0;r<90;++r) source.setData(source.index(r,1),QString("Thing%1").arg(r));
        table.setSourceModel(&source); table.setFilterColumn(1); table.setFilterText("Thing5");
        auto* combo=table.findChild<QComboBox*>(); QVERIFY(combo);
        QVERIFY(table.setPinnedRows({5})); QVERIFY(table.setRowChecked(source.index(5,0),true));
        QSignalSpy pins(&table,&AdvancedTable::pinnedRowsChanged),checks(&table,&AdvancedTable::checkedRowsChanged);
        QVERIFY(source.insertColumn(0)); QCOMPARE(combo->currentText(),QString("Name"));
        QCOMPARE(table.sortFilterProxy()->filterKeyColumn(),2); QCOMPARE(table.pager()->totalRows(),11);
        const QString path=output.filePath("moved.csv"); QVERIFY(table.exportCsvToFile(path));
        QFile csv(path); QVERIFY(csv.open(QIODevice::ReadOnly)); QCOMPARE(csv.readAll().count('\n'),12);
        QTest::keyClick(table.findChild<QLineEdit*>("AdvancedTableFilter"),Qt::Key_Return);
        QCOMPARE(table.pager()->totalRows(),11); QCOMPARE(pins.count(),0); QCOMPARE(checks.count(),0);
        table.unpinRows({source.index(5,0)}); QCOMPARE(pins.count(),1); QCOMPARE(table.pager()->pinnedRowCount(),0);
        QVERIFY(table.setPinnedRows({5})); QVERIFY(source.removeColumn(0));
        QCOMPARE(table.pager()->pinnedRowCount(),1); QVERIFY(table.isRowChecked(source.index(5,0)));
        QVERIFY(source.removeColumn(1)); QCOMPARE(combo->currentIndex(),0); QCOMPARE(table.pager()->totalRows(),90);
        QCOMPARE(table.findChild<QLineEdit*>("AdvancedTableFilter")->text(),QString());
        QVERIFY(source.insertRow(0)); QCOMPARE(table.checkedSourceRows().first().row(),6);
        QVERIFY(source.removeRow(6)); QCOMPARE(pins.count(),3); QCOMPARE(checks.count(),1);
        table.clearPinnedRows(); QCOMPARE(pins.count(),3);
    }
    void csvRequiresValidSourceAndColumns()
    {
        QTemporaryDir dir; QVERIFY(dir.isValid());
        QFile file(dir.filePath("original")); QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("original"); file.close();
        AdvancedTable table; AdvancedTable::CsvExportOptions options; options.filePath=file.fileName();
        QString error;
        QVERIFY(!table.exportCsv(options,&error)); QVERIFY(!error.isEmpty());
        QStandardItemModel source(0,1); source.setHorizontalHeaderLabels({"Name"}); table.setSourceModel(&source);
        options.columns={999}; QVERIFY(!table.exportCsv(options));
        QVERIFY(file.open(QIODevice::ReadOnly)); QCOMPARE(file.readAll(),QByteArray("original")); file.close();
        options.columns.clear(); QVERIFY(table.exportCsv(options));
        QVERIFY(file.open(QIODevice::ReadOnly|QIODevice::Text)); QCOMPARE(file.readAll(),QByteArray("Name\n"));
    }
    void csvRevalidatesAfterOverwrite()
    {
        QTemporaryDir dir; QVERIFY(dir.isValid());
        QFile file(dir.filePath("example.csv")); QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("original"); file.close();
        QStandardItemModel source(90,2),replacement(90,2);
        AdvancedTable table; table.show();
        auto* button=table.findChild<QPushButton*>("ExportCsvBtn"); QVERIFY(button);
        QSignalSpy failed(&table,&AdvancedTable::exportFailed),done(&table,&AdvancedTable::exportCompleted);
        for (int i=0;i<9;++i) {
            table.setSourceModel(&source); table.setFilterText({});
            bool confirmed=false;
            QTimer::singleShot(20,&table,[&] {
                auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!dialog) return;
                if (i==8) { dialog->reject(); return; }
                dialog->findChild<QLineEdit*>("FilePickerName")->setText(file.fileName());
                QTimer::singleShot(20,dialog,[&] {
                    auto* confirm=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!confirm) return;
                    confirmed=confirm->findChild<QScrollArea*>("DialogMessageScroll")!=nullptr;
                    if (i==0) table.setSourceModel(nullptr);
                    if (i==1) table.setSourceModel(&replacement);
                    if (i==2) { source.removeColumn(1); source.insertColumn(1); }
                    if (i==3) table.setFilterRegularExpression(QRegularExpression("["));
                    if (i==4) table.setFilterText("other");
                    if (i==5) { source.clear(); source.setColumnCount(2); source.setRowCount(90); }
                    if (i==6) table.findChild<QLineEdit*>("AdvancedTableFilter")->setText("pending");
                    if (i==7) source.removeRows(0,source.rowCount());
                    confirm->accept();
                });
                dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
            });
            button->click(); QCOMPARE(confirmed,i!=8);
            QVERIFY(file.open(QIODevice::ReadOnly)); QCOMPARE(file.readAll(),QByteArray("original")); file.close();
            QCOMPARE(done.count(),0); QCOMPARE(failed.count(),qMin(8,i+1));
        }
        QPointer<AdvancedTable> transient=new AdvancedTable;
        transient->setSourceModel(&source);
        QTimer::singleShot(20,transient,&QObject::deleteLater);
        transient->exportFilteredCsv();
        QVERIFY(!transient);
    }
    void notificationSummaryIsSharedAndDoesNotInventTime()
    {
        NotificationModel model;
        NotificationMessage message; message.id="summary"; message.title="状态"; message.body="详情"; message.tone=FeedbackTone::Danger;
        QVERIFY(model.addMessage(message));
        NotificationPanel panel; panel.setModel(&model); panel.openMessage(message.id);
        auto* summary=panel.findChild<QLabel*>("NotificationSummary"); QVERIFY(summary);
        QCOMPARE(summary->text(),QString("错误"));
        QVERIFY(model.index(0).data(Qt::AccessibleTextRole).toString().contains(summary->text()));
        message.timestamp=QDateTime::fromMSecsSinceEpoch(1700000000000LL,Qt::UTC);
        QVERIFY(model.addMessage(message));
        QVERIFY(summary->text().contains(QLocale().toString(message.timestamp.toLocalTime(),QLocale::ShortFormat)));
        QVERIFY(model.index(0).data(Qt::ToolTipRole).toString().contains(summary->text()));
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
    void groupTitleHitTestingAndTableMetrics()
    {
        class Group : public QGroupBox {
        public:
            using QGroupBox::initStyleOption;
        } group;
        group.setTitle("选项");
        group.setCheckable(true);
        group.resize(300, 150);
        group.show();
        for (auto direction : {Qt::LeftToRight, Qt::RightToLeft}) {
            group.setLayoutDirection(direction);
            QStyleOptionGroupBox option;
            group.initStyleOption(&option);
            auto rect = [&](QStyle::SubControl part) {
                return group.style()->subControlRect(QStyle::CC_GroupBox, &option, part, &group);
            };
            const QRect label = rect(QStyle::SC_GroupBoxLabel);
            const QRect check = rect(QStyle::SC_GroupBoxCheckBox);
            QVERIFY(label.top() > 0);
            QVERIFY(!check.intersects(label));
            QVERIFY(label.bottom() < rect(QStyle::SC_GroupBoxContents).top());
            QTest::mouseClick(&group, Qt::LeftButton, Qt::NoModifier, check.center());
            QVERIFY(!group.isChecked());
            QTest::mouseClick(&group, Qt::LeftButton, Qt::NoModifier, label.center());
            QVERIFY(group.isChecked());
        }
        QStyleOptionHeader header;
        header.orientation = Qt::Horizontal;
        header.initFrom(&group);
        const QSize hint = group.style()->sizeFromContents(QStyle::CT_HeaderSection, &header, QSize(), &group);
        QVERIFY(hint.height() >= StyleMetrics().controlHeight(header.fontMetrics));
    }

    void standalonePaginationPagesAndSizes()
    {
        Pagination p; p.resize(760,48); p.show();
        QSignalSpy pages(&p,&Pagination::currentPageChanged);
        QSignalSpy counts(&p,&Pagination::pageCountChanged);
        QSignalSpy sizes(&p,&Pagination::pageSizeChanged);
        p.setPageCount(10); QCOMPARE(p.pageCount(),10); QCOMPARE(counts.count(),1);
        QCOMPARE(p.currentPage(),0);
        p.setCurrentPage(9); QCOMPARE(p.currentPage(),9); QCOMPARE(pages.count(),1);
        p.setCurrentPage(99); QCOMPARE(p.currentPage(),9); QCOMPARE(pages.count(),1);
        auto* next=p.findChild<PushButton*>("NextPageBtn"); QVERIFY(next); QVERIFY(!next->isEnabled());
        auto* first=p.findChild<PushButton*>("FirstPageBtn"); QVERIFY(first); first->click();
        QCOMPARE(p.currentPage(),0); QCOMPARE(pages.count(),2);
        p.setPageSize(50); QCOMPARE(p.pageSize(),50); QCOMPARE(sizes.count(),1);
        p.setPageSize(0); QCOMPARE(p.pageSize(),50); QCOMPARE(sizes.count(),1);
        QVERIFY(p.setPageSizeOptions({10,50,0,-2}));
        QCOMPARE(p.pageSizeOptions(),QList<int>({10,50}));
        QVERIFY(!p.setPageSizeOptions({0})); QCOMPARE(p.pageSizeOptions(),QList<int>({10,50}));
        auto* jump=p.findChild<QSpinBox*>("PageJump"); QVERIFY(jump); QCOMPARE(jump->maximum(),10);
        p.setPageCount(0); QCOMPARE(p.pageCount(),0); QCOMPARE(p.currentPage(),0);
        QVERIFY(!jump->isEnabled());
        p.setPageCount(100); p.setCurrentPage(50);
        p.resize(400,48); QApplication::processEvents(); // 窄宽度只保留当前页。
        bool active=false;
        for(auto* button:p.findChildren<PushButton*>())
            if(button->property("pageNumber").toInt()==51 && button->property("active").toBool()) active=true;
        QVERIFY(active);
        p.setFirstLastVisible(false); QVERIFY(first->isHidden());
        p.setJumpVisible(false); QVERIFY(jump->isHidden());
        p.setSummaryText("共 1000 条"); QVERIFY(!p.findChild<QLabel*>("PaginationSummary")->isHidden());
        p.setSummaryVisible(false); QVERIFY(p.findChild<QLabel*>("PaginationSummary")->isHidden());
    }
    void notificationPopupOutsideClickDoesNotReplay()
    {
        QWidget host; NotificationBell bell(&host); bell.move(40,10); bell.resize(bell.sizeHint()); host.resize(200,100); host.move(20,0); host.show();
        NotificationPopup popup(&host);
        connect(&bell,&QToolButton::clicked,&popup,[&] { if(popup.isVisible())popup.hide(); else popup.popup(&bell); });
        for(int i=0;i<4;++i) {
            bell.click(); QVERIFY(popup.isVisible()); QVERIFY(bell.isDown());
            QTest::mouseClick(&popup,Qt::LeftButton,Qt::NoModifier,QPoint(-10,-10));
            QVERIFY(!popup.isVisible()); QVERIFY(!bell.isDown());
            bell.click(); QVERIFY(popup.isVisible());
            QTest::mouseClick(popup.windowHandle(),Qt::LeftButton,Qt::NoModifier,popup.mapFromGlobal(bell.mapToGlobal(bell.rect().center())));
            QTest::qWait(10); QVERIFY(!popup.isVisible()); QVERIFY(!bell.isDown());
            bell.click(); QVERIFY(popup.isVisible());
            QTest::keyClick(&popup,Qt::Key_Escape); QVERIFY(!popup.isVisible()); QVERIFY(!bell.isDown());
        }
    }
    void stretchColumnMeasuresContentAndPreservesManualWidths()
    {
        QStandardItemModel source(50,3);
        source.setHorizontalHeaderLabels({"编号","文件","状态"});
        const QString sample="0123456789012345";
        source.setData(source.index(0,0),sample);
        AdvancedTable table;
        auto* header=table.header();
        QVERIFY(!table.setStretchColumn(0));
        table.setSourceModel(&source);
        QVERIFY(header->stretchLastSection());
        QCOMPARE(table.stretchColumn(),-1);
        QVERIFY(!table.setStretchColumn(3));
        const int precision=header->resizeContentsPrecision();
        QVERIFY(table.setStretchColumn(1));
        QCOMPARE(header->resizeContentsPrecision(),precision);
        table.resize(UiMetrics::size(&table,1200,480));
        table.show();
        QTRY_VERIFY(header->sectionSize(1)>header->sectionSize(0));
        QVERIFY(header->sectionSize(0)>=table.view()->fontMetrics().horizontalAdvance(sample));
        const int fitted=header->sectionSize(0);
        const auto initial=table.size();
        table.resize(initial.width()+300,initial.height());
        QTRY_VERIFY(header->sectionSize(0)>fitted);
        table.resize(initial);
        QTRY_COMPARE(header->sectionSize(0),fitted);
        const int manual=header->sectionSize(2)+50;
        header->resizeSection(2,manual);
        table.pager()->setCurrentPage(1);
        QCOMPARE(header->sectionSize(0),fitted);
        table.pager()->setCurrentPage(0);
        QFont larger=table.font();
        larger.setPixelSize(table.fontMetrics().height()+4);
        table.setFont(larger);
        QTRY_VERIFY(header->sectionSize(0)>fitted);
        QCOMPARE(header->sectionSize(2),manual);
        table.resize(initial.width()+300,initial.height());
        QCOMPARE(header->sectionSize(2),manual);
        QVERIFY(table.setStretchColumn(2));
        QVERIFY(table.setStretchColumn(1));
        QTRY_VERIFY(header->sectionSize(1)>header->sectionSize(2));
        QVERIFY(table.setStretchColumn(-1));
        QVERIFY(header->stretchLastSection());
        QVERIFY(table.setStretchColumn(1));
        source.removeColumn(0);
        QCOMPARE(table.stretchColumn(),-1);
        QVERIFY(header->stretchLastSection());
    }
    void paginationBeforeFirstLayoutAndAfterResize()
    {
        QWidget host;
        Pagination pagination(&host);
        pagination.setPageCount(100);
        pagination.setSummaryText("100 页");
        const int initial=pagination.sizeHint().height();
        pagination.resize(UiMetrics::size(&host,360,360));
        host.show();
        QTRY_VERIFY(pagination.sizeHint().height()>initial);
        pagination.resize(UiMetrics::size(&host,1600,360));
        QTRY_COMPARE(pagination.sizeHint().height(),initial);
        auto* first=pagination.findChild<PushButton*>("FirstPageBtn");
        auto* next=pagination.findChild<PushButton*>("NextPageBtn");
        QVERIFY(first && next);
        pagination.setPageCount(12345678);
        pagination.resize(200,360);
        QVERIFY(!first->isVisible());
        QVERIFY(next->isVisible());
        QVERIFY(pagination.isFirstLastVisible());
        pagination.resize(1100,360);
        QVERIFY(first->isVisible());
    }
    void paginationCommitFocusAndBoundaries()
    {
        QStandardItemModel model(500,1); AdvancedTable table; table.setSourceModel(&model); table.resize(UiMetrics::size(&table,800,420)); table.show(); table.activateWindow();
        auto* jump=table.findChild<QSpinBox*>("PageJump"); QVERIFY(jump);
        jump->setFocus(); jump->selectAll(); QTest::keyClicks(jump,"12"); QCOMPARE(table.pager()->currentPage(),0);
        QTest::keyClick(jump,Qt::Key_Return); QCOMPARE(table.pager()->currentPage(),11);
        PushButton* active=nullptr; for(auto* button:table.findChildren<PushButton*>())if(button->property("active").toBool()&&button->isVisible())active=button;
        QVERIFY(active); active->setFocus(); QTest::keyClick(active,Qt::Key_Space); QApplication::processEvents();
        auto* focused=qobject_cast<PushButton*>(QApplication::focusWidget()); QVERIFY(focused); QVERIFY(focused->isChecked());
        table.findChild<PushButton*>("FirstPageBtn")->click(); QVERIFY(!table.findChild<PushButton*>("PrevPageBtn")->isEnabled());
        table.findChild<PushButton*>("LastPageBtn")->click(); QVERIFY(!table.findChild<PushButton*>("NextPageBtn")->isEnabled());
        table.resize(UiMetrics::size(&table,420,420)); QApplication::processEvents();
        int visiblePages=0; for(auto* button:table.findChildren<PushButton*>())if(button->property("pageNumber").isValid()&&button->isVisible())++visiblePages;
        QVERIFY(visiblePages>=1); QCOMPARE(table.width(),UiMetrics::dp(&table,420));
        const QString capture=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        if(!capture.isEmpty())table.grab().save(capture+"/pagination-narrow.png");
    }
    void notificationModelBoundsAndSharedUnreadState()
    {
        NotificationModel model; QAbstractItemModelTester check(&model,QAbstractItemModelTester::FailureReportingMode::QtTest);
        NotificationBell bell,other; bell.setModel(&model); other.setModel(&model);
        QSignalSpy unread(&model,&NotificationModel::unreadCountChanged);
        QVERIFY(model.setMaximumCount(2)); QVERIFY(!model.setMaximumCount(0));
        QVERIFY(!model.addMessage({"","Invalid","body"})); QCOMPARE(model.rowCount(),0);
        QVERIFY(model.addMessage({"a","First","body"})); QVERIFY(model.addMessage({"b","Second","body"}));
        QCOMPARE(bell.unreadCount(),2); QCOMPARE(other.unreadCount(),2); QCOMPARE(model.messageAt(0).id,QString("b"));
        QVERIFY(model.markRead("b")); QCOMPARE(bell.unreadCount(),1); const int notifications=unread.count();
        QVERIFY(model.markRead("b")); QCOMPARE(unread.count(),notifications);
        auto replacement=model.message("b"); replacement.title="Updated"; QVERIFY(model.addMessage(replacement)); QCOMPARE(model.rowCount(),2); QCOMPARE(model.unreadCount(),1);
        QVERIFY(model.addMessage({"c","Third","body"})); QVERIFY(model.message("a").id.isEmpty()); QCOMPARE(model.unreadCount(),1);
        QVERIFY(model.markRead("b",false)); QCOMPARE(other.unreadCount(),2); model.markAllRead(); QCOMPARE(bell.unreadCount(),0);
        QVERIFY(model.setMaximumCount(1)); QCOMPARE(model.messageAt(0).id,QString("c")); QVERIFY(!model.removeMessage("missing"));
        model.clear(); QCOMPARE(model.rowCount(),0); QCOMPARE(other.unreadCount(),0);
        auto* transient=new NotificationModel; bell.setModel(transient); transient->addMessage({"x","Temp","body"}); delete transient;
        QCOMPARE(bell.unreadCount(),0); QVERIFY(!bell.model()); bell.setUnreadCount(1000); QVERIFY(bell.toolTip().contains("1000"));
        bell.setDotOnly(true); QVERIFY(bell.dotOnly()); bell.setModel(nullptr); QCOMPARE(bell.unreadCount(),0); bell.setUnreadCount(-1); QCOMPARE(bell.unreadCount(),0);
    }
    void notificationPanelReadFilterAndDetails()
    {
        NotificationModel model; model.addMessage({"a","<b>Literal title</b>","<script>literal body</script>",{},FeedbackTone::Warning,false,"查看任务"});
        model.addMessage({"b","Already read","Second body",{},FeedbackTone::Info,true,{}});
        NotificationPanel panel; panel.setModel(&model); panel.resize(400,520); panel.show(); panel.setUnreadOnly(true);
        auto* view=panel.findChild<QListView*>("NotificationList"); QVERIFY(view); QCOMPARE(view->model()->rowCount(),1);
        QSignalSpy activated(&panel,&NotificationPanel::messageActivated),action(&panel,&NotificationPanel::actionRequested);
        panel.openMessage("a"); QCOMPARE(activated.count(),1); QCOMPARE(model.unreadCount(),0); QCOMPARE(view->model()->rowCount(),0);
        QCOMPARE(panel.findChild<QPlainTextEdit*>("NotificationBody")->toPlainText(),QString("<script>literal body</script>"));
        panel.findChild<PushButton*>("NotificationAction")->click(); QCOMPARE(action.count(),1); QCOMPARE(action.first().first().toString(),QString("a"));
        panel.showList(); panel.setUnreadOnly(false); QCOMPARE(view->model()->rowCount(),2);
        panel.openMessage("b"); QVERIFY(panel.findChild<PushButton*>("NotificationAction")->isHidden());
        model.removeMessage("b"); QVERIFY(view->isVisible());
        auto* borrowed=new NotificationModel; panel.setModel(borrowed); borrowed->addMessage({"x","Temporary","body"}); delete borrowed;
        QVERIFY(panel.model()!=nullptr); QCOMPARE(panel.model()->rowCount(),0);
    }
    void notificationInlineClearPreservesSelectionAndGuardsModel()
    {
        NotificationPanel panel;
        auto* model=panel.model();
        model->addMessage({"read","Read","Body",{},FeedbackTone::Info,true});
        for (int i=0;i<16;++i) model->addMessage({QString::number(i),"Unread","Body"});
        panel.setUnreadOnly(true);
        panel.resize(360,460); panel.show(); panel.activateWindow();
        auto* list=panel.findChild<QListView*>("NotificationList");
        auto* clear=panel.findChild<PushButton*>("NotificationClear");
        auto* cancel=panel.findChild<PushButton*>("NotificationClearCancel");
        auto* confirm=panel.findChild<PushButton*>("NotificationClearConfirm");
        auto* question=panel.findChild<QLabel*>("NotificationClearQuestion");
        QVERIFY(list && clear && !clear->menu() && cancel && confirm && question);
        QTRY_VERIFY(panel.isActiveWindow());
        list->setCurrentIndex(list->model()->index(10,0));
        list->scrollTo(list->currentIndex(),QAbstractItemView::PositionAtCenter);
        const int scroll=list->verticalScrollBar()->value();
        QVERIFY(scroll>0);
        QTest::mouseClick(clear,Qt::LeftButton);
        QVERIFY(confirm->isVisible() && !clear->isVisible());
        QVERIFY(!QApplication::activeModalWidget());
        QTRY_VERIFY(list->isVisible() && !list->isEnabled());
        QTRY_VERIFY(question->parentWidget()->height()<panel.height()/3);
        QVERIFY(list->height()>question->parentWidget()->height());
        QCOMPARE(confirm->appearance(),ButtonAppearance::Danger);
        QVERIFY(question->text().contains("17"));
        QCOMPARE(cancel->accessibleDescription(),question->text());
        QVERIFY(cancel->hasFocus());
        QTest::keyClick(cancel,Qt::Key_Escape);
        QVERIFY(clear->hasFocus() && panel.unreadOnly());
        QCOMPARE(list->currentIndex().row(),10);
        QCOMPARE(list->verticalScrollBar()->value(),scroll);
        QCOMPARE(model->rowCount(),17);
        clear->click(); QTest::keyClick(cancel,Qt::Key_Space);
        QVERIFY(clear->hasFocus()); QCOMPARE(model->rowCount(),17);
        clear->click(); QTest::keyClick(cancel,Qt::Key_Return);
        QVERIFY(clear->hasFocus()); QCOMPARE(model->rowCount(),17);
        clear->click(); model->addMessage({"new","New","Body"});
        QVERIFY(!confirm->isVisible()); confirm->click(); QCOMPARE(model->rowCount(),18);
        clear->click(); model->addMessage({"new","Updated","Body"});
        QVERIFY(!confirm->isVisible()); confirm->click(); QCOMPARE(model->rowCount(),18);
        clear->click();
        auto* external=new NotificationModel;
        external->addMessage({"new","Another model","Body"});
        panel.setModel(external); confirm->click(); QCOMPARE(external->rowCount(),1);
        clear->click(); delete external; confirm->click();
        QCOMPARE(panel.model(),model); QCOMPARE(model->rowCount(),18);
        clear->click(); panel.hide(); panel.show();
        QVERIFY(!confirm->isVisible()); QCOMPARE(model->rowCount(),18);
        clear->click(); QTest::mouseClick(confirm,Qt::LeftButton);
        QCOMPARE(model->rowCount(),0);
        QVERIFY(clear->isVisible() && !clear->isEnabled() && !confirm->isVisible());
    }
    void notificationPopupTracksAnchorAncestors()
    {
        QWidget host, other;
        host.resize(620, 150);
        host.move(10, 10);
        QWidget toolbar(&host);
        toolbar.resize(550, 80);
        NotificationBell first(&toolbar), second(&other);
        first.move(444, 10);
        first.resize(first.sizeHint());
        other.resize(580, 120);
        second.move(415, 10);
        host.show();
        other.show();
        NotificationPopup popup(&host);
        popup.popup(&first);
        QCoreApplication::processEvents();
        const auto available = first.window()->windowHandle()->screen()->availableGeometry();
        auto expectedX = [&] {
            const int right = first.mapToGlobal(QPoint(first.width(), 0)).x();
            return qBound(available.left(), right - popup.width(), available.right() + 1 - popup.width());
        };
        host.move(host.pos() + QPoint(60, 0));
        QTRY_COMPARE(popup.x(), expectedX());
        toolbar.move(25, 0);
        QTRY_COMPARE(popup.x(), expectedX());
        popup.popup(&second);
        QVERIFY(!first.isDown() && second.isDown());
        toolbar.hide();
        QVERIFY(popup.isVisible());
        other.hide();
        QTRY_VERIFY(!popup.isVisible());
        QVERIFY(!second.isDown());
    }
    void notificationPopupClearAndBack()
    {
        QWidget host; NotificationBell bell(&host);
        host.resize(120,90); host.show();
        NotificationPopup popup(&host);
        auto* panel=popup.panel();
        auto* model=panel->model();
        model->addMessage({"one","First","Body"});
        model->addMessage({"two","Second","Body"});
        popup.popup(&bell); panel->openMessage("one");
        auto* back=panel->findChild<PushButton*>("NotificationBack");
        auto* clear=panel->findChild<PushButton*>("NotificationClear");
        auto* cancel=panel->findChild<PushButton*>("NotificationClearCancel");
        auto* list=panel->findChild<QListView*>("NotificationList");
        QVERIFY(back && clear && cancel && list);
        QVERIFY(back->text().isEmpty() && !back->icon().pixmap(20).isNull());
        QVERIFY(!back->accessibleName().isEmpty() && !back->toolTip().isEmpty());
        const auto leftArrow=back->icon().pixmap(20).toImage();
        panel->setLayoutDirection(Qt::RightToLeft);
        QVERIFY(back->icon().pixmap(20).toImage()!=leftArrow);
        panel->setLayoutDirection(Qt::LeftToRight);
        QTest::mouseClick(back,Qt::LeftButton);
        QCOMPARE(list->currentIndex().data(NotificationModel::IdRole).toString(),QString("one"));
        QVERIFY(list->hasFocus());
        QTest::mouseClick(clear,Qt::LeftButton);
        QVERIFY(popup.isVisible() && cancel->isVisible() && cancel->hasFocus());
        QTest::keyClick(cancel,Qt::Key_Escape);
        QVERIFY(popup.isVisible() && clear->hasFocus());
        clear->click();
        QTest::mouseClick(&popup,Qt::LeftButton,{},QPoint(-8,-8));
        QVERIFY(!popup.isVisible() && !bell.isDown());
        popup.popup(&bell);
        QVERIFY(clear->isVisible() && !cancel->isVisible());
        QCOMPARE(model->rowCount(),2);
        QTest::keyClick(list,Qt::Key_Escape);
        QVERIFY(!popup.isVisible());
    }
    void notificationConfirmationOwnsEnterInsideDialog()
    {
        QDialog dialog;
        auto* layout=new QVBoxLayout(&dialog);
        auto* panel=new NotificationPanel(&dialog);
        auto* submit=new QPushButton("Submit",&dialog);
        layout->addWidget(panel); layout->addWidget(submit);
        submit->setDefault(true);
        QSignalSpy submitted(submit,&QPushButton::clicked);
        panel->model()->addMessage({"id","Message","Body"});
        dialog.show(); dialog.activateWindow();
        QTRY_VERIFY(dialog.isActiveWindow());
        auto* clear=panel->findChild<PushButton*>("NotificationClear");
        auto* cancel=panel->findChild<PushButton*>("NotificationClearCancel");
        auto* confirm=panel->findChild<PushButton*>("NotificationClearConfirm");
        QVERIFY(clear && cancel && confirm);
        clear->click(); QVERIFY(cancel->hasFocus());
        QTest::keyClick(cancel,Qt::Key_Return);
        QCOMPARE(submitted.count(),0); QCOMPARE(panel->model()->rowCount(),1);
        QVERIFY(clear->hasFocus());
        clear->click(); QTest::keyClick(cancel,Qt::Key_Tab);
        QVERIFY(confirm->hasFocus());
        QTest::keyClick(confirm,Qt::Key_Enter);
        QCOMPARE(submitted.count(),0); QCOMPARE(panel->model()->rowCount(),0);
        QVERIFY(panel->findChild<QCheckBox*>("NotificationUnreadOnly")->hasFocus());
    }
    void notificationLanguageChangeKeepsCallerTextAndConfirmation()
    {
        class Translator : public QTranslator {
        public:
            bool isEmpty() const override { return false; }
            QString translate(const char*,const char* source,const char*,int) const override
            {
                const auto text=QString::fromUtf8(source);
                if (text=="清空消息") return "Clear messages";
                if (text=="返回消息列表") return "Back to messages";
                if (text=="仅未读") return "Unread messages only";
                if (text=="未读") return "Unread";
                if (text=="通知") return "Info";
                if (text=="全部已读") return "Mark all as read";
                if (text=="取消") return "Cancel";
                if (text=="确认清空") return "Clear all messages";
                if (text.startsWith("确定清空全部")) return "Clear all %1 messages? This cannot be undone.";
                if (text=="%1 条消息 · %2 条未读") return "%1 messages · %2 unread";
                return {};
            }
        } translator;
        NotificationPanel panel;
        const QString title=QString("Caller inbox / 调用方消息 ").repeated(4);
        panel.setTitle(title);
        panel.model()->addMessage({"second","Another message","Body"});
        panel.model()->addMessage({"id","Long identifier / 长消息标题","Message body / 消息正文"});
        panel.resize(400,520); panel.show(); panel.activateWindow();
        auto* clear=panel.findChild<PushButton*>("NotificationClear");
        auto* cancel=panel.findChild<PushButton*>("NotificationClearCancel");
        auto* confirm=panel.findChild<PushButton*>("NotificationClearConfirm");
        auto* back=panel.findChild<PushButton*>("NotificationBack");
        auto* mark=panel.findChild<PushButton*>("NotificationMarkAll");
        auto* unread=panel.findChild<QCheckBox*>("NotificationUnreadOnly");
        auto* heading=panel.findChild<QLabel*>("NotificationTitle");
        QVERIFY(clear && cancel && confirm && back && mark && unread && heading);
        QFont font=panel.font(); font.setPixelSize(24); panel.setFont(font);
        QVERIFY(qApp->installTranslator(&translator));
        QTRY_COMPARE(clear->text(),QString("Clear messages"));
        QCOMPARE(heading->text(),title);
        QCOMPARE(back->accessibleName(),QString("Back to messages"));
        QTRY_VERIFY(mark->width()>=mark->minimumSizeHint().width());
        QVERIFY(unread->width()>=unread->minimumSizeHint().width());
        QVERIFY(!unread->geometry().intersects(mark->geometry()));
        const auto path=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        if (!path.isEmpty()) {
            QVERIFY(QDir().mkpath(path));
            QVERIFY(panel.grab().save(path+"/notifications-english-large.png"));
        }
        clear->click();
        QTRY_VERIFY(cancel->hasFocus() && confirm->isVisible());
        QCOMPARE(confirm->text(),QString("Clear all messages"));
        auto* list=panel.findChild<QListView*>("NotificationList");
        QTRY_VERIFY(list && list->isVisible() && list->height()>100);
        QTRY_VERIFY(confirm->width()>=confirm->minimumSizeHint().width());
        QVERIFY(confirm->accessibleDescription().contains("2 messages"));
        if (!path.isEmpty()) QVERIFY(panel.grab().save(path+"/notifications-confirm-large.png"));
        qApp->removeTranslator(&translator);
        QTRY_COMPARE(confirm->text(),QString("确认清空"));
        QVERIFY(cancel->hasFocus());
        cancel->click(); panel.openMessage("id");
        QTest::qWait(10);
        if (!path.isEmpty()) QVERIFY(panel.grab().save(path+"/notifications-back-large.png"));
        QCOMPARE(heading->text(),title);
    }
    void notificationPopupDetailFitsSmallScreen()
    {
        QWidget host; host.resize(90,70); const QRect area=QGuiApplication::primaryScreen()->availableGeometry();
        host.move(area.center()-QPoint(45,35)); NotificationBell bell(&host); bell.resize(bell.sizeHint()); host.show();
        NotificationModel model;
        const QString title=QString("LongIdentifier").repeated(12)+" 消息标题";
        const QString caption=QString("Open task / 查看任务 ").repeated(10);
        model.addMessage({"id",title,QString("Long mixed正文 ").repeated(200)+"END",{},FeedbackTone::Info,false,caption});
        NotificationPopup popup(&host); popup.setModel(&model);
        QFont font=popup.font(); font.setPointSizeF(font.pointSizeF()*1.5); popup.setFont(font);
        popup.popup(&bell); popup.panel()->openMessage("id"); QTest::qWait(20);
        QVERIFY(area.contains(popup.frameGeometry()));
        auto* detail=popup.findChild<QScrollArea*>("NotificationDetailScroll"); QVERIFY(detail);
        auto* heading=popup.findChild<QLabel*>("NotificationDetailTitle"); QVERIFY(heading);
        QCOMPARE(heading->text(),title);
        QVERIFY(heading->height()>=heading->heightForWidth(heading->width()));
        QCOMPARE(detail->horizontalScrollBar()->maximum(),0);
        auto* body=popup.findChild<QPlainTextEdit*>("NotificationBody"); QVERIFY(body && body->height()>=100);
        QVERIFY(body->toPlainText().endsWith("END")); body->moveCursor(QTextCursor::End);
        auto* action=popup.findChild<QPushButton*>("NotificationAction"); QVERIFY(action);
        QCOMPARE(action->accessibleName(),caption);
        QVERIFY(action->width()<=detail->viewport()->width());
        QSignalSpy activated(popup.panel(),&NotificationPanel::actionRequested);
        action->setFocus(); QTest::qWait(10); QTest::keyClick(action,Qt::Key_Space);
        QCOMPARE(activated.count(),1); QCOMPARE(activated.first().first().toString(),QString("id"));
    }
    void notificationPreviewUsesVariableHeight()
    {
        NotificationPanel panel; panel.resize(400,450); panel.show();
        panel.model()->addMessage({"short","Title",""});
        panel.model()->addMessage({"long","Title",QString("Long mixed preview 内容 ").repeated(20)});
        QTest::qWait(20); auto* list=panel.findChild<QListView*>("NotificationList"); QVERIFY(list);
        QVERIFY(list->visualRect(list->model()->index(0,0)).height()>list->visualRect(list->model()->index(1,0)).height());
    }
    void notificationLastUnreadReturnsSafely()
    {
        NotificationModel model;
        model.addMessage({"read", "Read", "Body", {}, FeedbackTone::Info, true});
        model.addMessage({"unread", "Unread", "Body"});
        NotificationPanel panel;
        panel.setModel(&model); panel.resize(400, 500); panel.show(); panel.activateWindow();
        panel.setUnreadOnly(true); QTest::qWait(20);
        auto* view = panel.findChild<QListView*>("NotificationList");
        view->setCurrentIndex(view->model()->index(0,0)); view->setFocus();
        QTest::keyClick(view, Qt::Key_Return);
        QCOMPARE(model.unreadCount(),0);
        QVERIFY(panel.findChild<QPushButton*>("NotificationClear")->isHidden());
        QVERIFY(QApplication::focusWidget());
        QTest::keyClick(QApplication::focusWidget(),Qt::Key_Escape);
        auto* unread=panel.findChild<QCheckBox*>("NotificationUnreadOnly");
        QCOMPARE(QApplication::focusWidget(),static_cast<QWidget*>(unread));
        QTest::keyClick(unread,Qt::Key_Space);
        QCOMPARE(model.rowCount(),2);
    }
    void treeSummariesPreserveSourceRecords()
    {
        QStandardItemModel source(0,2);
        auto* group=new QStandardItem("Group");
        source.appendRow({group,new QStandardItem("original")});
        auto* first=new QStandardItem("A"); first->setData(123,Qt::UserRole+1);
        group->appendRow({first,new QStandardItem("10")});
        group->appendRow({new QStandardItem("B"),new QStandardItem("20")});
        const QPersistentModelIndex stable(source.indexFromItem(first));
        TreeTable tree; tree.setModel(&source);
        auto* proxy=qobject_cast<QAbstractProxyModel*>(tree.model()); QVERIFY(proxy);
        QAbstractItemModelTester tester(proxy,QAbstractItemModelTester::FailureReportingMode::QtTest);
        tree.expand(proxy->mapFromSource(group->index()));
        tree.setColumnAggregation(1,TreeTable::Sum);
        auto parent=proxy->mapFromSource(group->index());
        QVERIFY(tree.isExpanded(parent));
        QCOMPARE(source.rowCount(group->index()),2);
        QCOMPARE(stable.data(Qt::UserRole+1).toInt(),123);
        QCOMPARE(proxy->rowCount(parent),3);
        auto summary=proxy->index(2,1,parent);
        QVERIFY(summary.data().toString().contains("30.00"));
        QVERIFY(!proxy->mapToSource(summary).isValid());
        QVERIFY(!(summary.flags()&Qt::ItemIsEditable));
        group->child(0,1)->setText("12");
        QVERIFY(summary.data().toString().contains("32.00"));
        tree.setColumnAggregation(1,TreeTable::NoneR);
        parent=proxy->mapFromSource(group->index());
        QCOMPARE(proxy->rowCount(parent),2);
        tree.setColumnAggregation(1,TreeTable::Sum);
        group->appendRow({new QStandardItem("C"), new QStandardItem("8")});
        parent=proxy->mapFromSource(group->index());
        QVERIFY(proxy->index(3,1,parent).data().toString().contains("40.00"));
        tree.clearColumnAggregations();
        QCOMPARE(source.item(0,1)->text(),QString("original"));
        QVERIFY(stable.isValid());
    }
    void advancedTableRowCheckboxes()
    {
        QStandardItemModel source(8,2);
        for(int row=0;row<8;++row) { source.setData(source.index(row,0),row); source.setData(source.index(row,1),QString("file-%1").arg(row)); }
        AdvancedTable table; table.setSourceModel(&source); table.setPageSize(3);
        table.resize(640,440); table.show(); QTest::qWait(20);
        auto* all=table.findChild<QCheckBox*>("AdvancedTableCheckAll"); QVERIFY(all); QVERIFY(all->isVisible());
        QCOMPARE(table.view()->model()->columnCount(),2); // no synthetic column shifts existing public indexes
        QCOMPARE(table.currentPageCheckState(),Qt::Unchecked);
        auto* rowHeader=table.view()->verticalHeader();
        const QPoint checkbox(12,rowHeader->sectionViewportPosition(0)+rowHeader->sectionSize(0)/2);
        const QRect checkArea(0,rowHeader->sectionViewportPosition(0),28,rowHeader->sectionSize(0));
        const QImage unchecked=render(*rowHeader->viewport()).copy(checkArea);
        QTest::mouseClick(rowHeader->viewport(),Qt::LeftButton,Qt::NoModifier,checkbox);
        QVERIFY(render(*rowHeader->viewport()).copy(checkArea)!=unchecked);
        QCOMPARE(table.checkedSourceRows().size(),1); QCOMPARE(table.checkedSourceRows().first().row(),0);
        QCOMPARE(all->checkState(),Qt::PartiallyChecked);
        QVERIFY(!source.index(0,0).data(Qt::CheckStateRole).isValid());
        QSignalSpy changes(&table,&AdvancedTable::checkedRowsChanged);
        all->click(); QCOMPARE(changes.count(),1); QCOMPARE(table.checkedSourceRows().size(),3); QCOMPARE(all->checkState(),Qt::Checked);
        all->click(); QCOMPARE(table.checkedSourceRows().size(),0); QCOMPARE(all->checkState(),Qt::Unchecked);
        QVERIFY(table.setRowChecked(source.index(1,1),true));
        table.pager()->setCurrentPage(1); QCOMPARE(all->checkState(),Qt::Unchecked);
        all->click(); QCOMPARE(table.checkedSourceRows().size(),4);
        table.pager()->setCurrentPage(0); QCOMPARE(all->checkState(),Qt::PartiallyChecked);
        table.view()->sortByColumn(0,Qt::DescendingOrder);
        QVERIFY(table.isRowChecked(source.index(1,0))); QVERIFY(table.isRowChecked(source.index(4,0)));
        table.setFilterColumn(1); table.setFilterText("file-1"); QCOMPARE(table.pager()->rowCount(),1);
        QCOMPARE(all->checkState(),Qt::Checked); all->click(); QCOMPARE(table.checkedSourceRows().size(),3);
        table.setFilterText("no match"); QVERIFY(!all->isEnabled()); QCOMPARE(all->checkState(),Qt::Unchecked);
        table.setFilterText(""); table.clearCheckedRows();
        QVERIFY(table.setPinnedRows({7})); all->click(); QCOMPARE(table.checkedSourceRows().size(),4);
        table.pager()->setCurrentPage(1); QCOMPARE(all->checkState(),Qt::PartiallyChecked);
        all->click(); QCOMPARE(table.checkedSourceRows().size(),7); // repeated pinned record is counted once
        all->click(); QCOMPARE(table.checkedSourceRows().size(),3);
        table.clearCheckedRows(); table.view()->setCurrentIndex(table.pager()->index(0,0));
        QTest::keyClick(table.view(),Qt::Key_Space,Qt::ControlModifier);
        QCOMPARE(table.checkedSourceRows().size(),1); QVERIFY(table.isRowChecked(source.index(7,0)));
        const int beforeRepeat=changes.count();
        QKeyEvent repeat(QEvent::KeyPress,Qt::Key_Space,Qt::ControlModifier,QStringLiteral(" "),true);
        QApplication::sendEvent(table.view(),&repeat);
        QCOMPARE(changes.count(),beforeRepeat);
        QVERIFY(table.isRowChecked(source.index(7,0)));
        QTest::keyClick(table.view(),Qt::Key_Space,Qt::ControlModifier); QVERIFY(table.checkedSourceRows().isEmpty());
        table.setRowCheckBoxesVisible(false); QVERIFY(!all->isVisible());
        table.setRowCheckBoxesVisible(true); QVERIFY(all->isVisible());
        const QString capture=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        if(!capture.isEmpty()) { QDir().mkpath(capture); QVERIFY(render(table).save(capture+"/AdvancedTableChecks-ltr.png")); }
        table.setLayoutDirection(Qt::RightToLeft); QCoreApplication::processEvents();
        QVERIFY(table.view()->rect().contains(all->geometry()));
        if(!capture.isEmpty()) { QDir().mkpath(capture); QVERIFY(render(table).save(capture+"/AdvancedTableChecks-rtl.png")); }
    }
    void advancedTableCheckedRecordLifecycle()
    {
        AdvancedTable table;
        auto* source=new QStandardItemModel(5,1);
        for(int row=0;row<5;++row)source->setData(source->index(row,0),row);
        table.setSourceModel(source); table.setPageSize(5);
        source->item(2)->setEnabled(false);
        table.setCurrentPageChecked(true); QCOMPARE(table.checkedSourceRows().size(),4);
        QCOMPARE(table.currentPageCheckState(),Qt::Checked); QVERIFY(!table.setRowChecked(source->index(2,0),true));
        QStandardItemModel foreign(1,1); QVERIFY(!table.setRowChecked(foreign.index(0,0),true));
        source->insertRow(0); QCOMPARE(table.checkedSourceRows().first().row(),1);
        QVERIFY(table.isRowChecked(source->index(5,0)));
        source->sort(0,Qt::DescendingOrder); QCOMPARE(table.checkedSourceRows().size(),4);
        QVERIFY(table.checkedSourceRows().first().data().toInt()==4);
        QSignalSpy changes(&table,&AdvancedTable::checkedRowsChanged);
        source->removeRow(table.checkedSourceRows().first().row()); QCOMPARE(table.checkedSourceRows().size(),3); QCOMPARE(changes.count(),1);
        source->clear(); QVERIFY(table.checkedSourceRows().isEmpty());
        source->setColumnCount(1); source->setRowCount(2); table.setCurrentPageChecked(true); QCOMPARE(table.checkedSourceRows().size(),2);
        delete source; QVERIFY(table.checkedSourceRows().isEmpty());
        QStandardItemModel replacement(2,1); table.setSourceModel(&replacement); table.setCurrentPageChecked(true);
        QCOMPARE(table.checkedSourceRows().size(),2); table.setSourceModel(&foreign); QVERIFY(table.checkedSourceRows().isEmpty());
    }
    void paginationLargePageNumbersFitEveryWidth()
    {
        Pagination pagination;
        auto font=pagination.font(); font.setPointSizeF(font.pointSizeF()*1.5); pagination.setFont(font);
        pagination.setPageCount(12345678); pagination.setCurrentPage(7777777);
        pagination.setPageSize(1000000); pagination.setSummaryText(QStringLiteral("共 12,345,678 页 Summary"));
        for (int width:{320,579,581,660,1100}) {
            pagination.resize(width,300); pagination.show(); QTest::qWait(10);
            QList<QRect> controls;
            auto check=[&](QWidget* widget) {
                if (!widget->isVisible())return;
                const QRect geometry(widget->mapTo(&pagination,QPoint()),widget->size());
                QVERIFY2(pagination.rect().contains(geometry),qPrintable(widget->objectName()));
                for(const auto& other:controls)QVERIFY(!other.intersects(geometry));
                controls.append(geometry);
            };
            for(auto* button:pagination.findChildren<PushButton*>())check(button);
            for(auto* spin:pagination.findChildren<QSpinBox*>())check(spin);
            for(auto* combo:pagination.findChildren<QComboBox*>())check(combo);
            QCOMPARE(pagination.width(),width);
        }
        pagination.setPageCount(1); QTest::qWait(10);
        for(const auto* name:{"FirstPageBtn","PrevPageBtn","NextPageBtn","LastPageBtn","PaginationPages","PageJump"})
            QVERIFY(pagination.findChild<QWidget*>(name)->isHidden());
    }
    void tableFilterReturnDoesNotSubmitDialog()
    {
        QStandardItemModel model(2,1);
        model.setData(model.index(0,0),"Alpha");
        model.setData(model.index(1,0),"Beta");
        QDialog dialog;
        auto* layout = new QVBoxLayout(&dialog);
        auto* table = new AdvancedTable;
        table->setSourceModel(&model);
        table->setFilterMode(AdvancedTable::FilterMode::RegularExpression);
        auto* submit = new QPushButton("Submit");
        layout->addWidget(table);
        layout->addWidget(submit);
        submit->setDefault(true);
        auto* filter = table->findChild<QLineEdit*>("AdvancedTableFilter"); QVERIFY(filter);
        dialog.resize(1024,600);
        dialog.show();
        dialog.activateWindow();
        filter->setFocus();
        QTRY_VERIFY(filter->hasFocus());
        QSignalSpy returned(filter,&QLineEdit::returnPressed);
        QSignalSpy applied(table,&AdvancedTable::filterChanged);
        QSignalSpy rejected(table,&AdvancedTable::filterRejected);
        QSignalSpy submitted(submit,&QPushButton::clicked);
        QTest::keyClicks(filter,"Alpha");
        QTest::keyClick(dialog.windowHandle(),Qt::Key_Return);
        QCOMPARE(returned.count(),1);
        QCOMPARE(applied.count(),1);
        QCOMPARE(table->pager()->rowCount(),1);
        QCOMPARE(submitted.count(),0);
        QTest::keyClicks(filter,"[");
        QTest::keyClick(dialog.windowHandle(),Qt::Key_Enter);
        QCOMPARE(returned.count(),2);
        QCOMPARE(rejected.count(),1);
        QCOMPARE(table->pager()->rowCount(),1);
        QCOMPARE(submitted.count(),0);
        submit->setFocus();
        QTest::keyClick(dialog.windowHandle(),Qt::Key_Return);
        QCOMPARE(submitted.count(),1);
    }
    void pendingAndInvalidFilterBlocksExport()
    {
        AdvancedTable table; QStandardItemModel model(3,2);
        for(int i=0;i<3;++i){model.setData(model.index(i,0),QString::number(i)); model.setData(model.index(i,1),QString("item-%1").arg(i));}
        table.setSourceModel(&model); table.setFilterMode(AdvancedTable::FilterMode::RegularExpression);
        table.setFilterText("item-1");
        table.resize(680,420); table.show();
        auto* input=table.findChild<QLineEdit*>("AdvancedTableFilter");
        auto* status=table.findChild<QLabel*>("AdvancedTableFilterStatus");
        auto* exportButton=table.findChild<QPushButton*>("ExportCsvBtn");
        QVERIFY(input&&status&&exportButton);
        input->setFocus(); input->selectAll(); QTest::keyClicks(input,"[");
        QVERIFY(!input->accessibleDescription().isEmpty()); QVERIFY(!exportButton->isEnabled());
        const auto file=output.filePath("filter-pending.csv");
        QVERIFY(!table.exportCsvToFile(file,false)); QVERIFY(!QFile::exists(file));
        QSignalSpy rejected(&table,&AdvancedTable::filterRejected);
        QTest::keyClick(input,Qt::Key_Return); QCOMPARE(rejected.count(),1); QVERIFY(status->isVisible());
        QCOMPARE(table.pager()->rowCount(),1); QVERIFY(!input->accessibleDescription().isEmpty());
        QVERIFY(!table.exportCsvToFile(file,false));
        QTest::qWait(280); QCOMPARE(rejected.count(),1);
        int duringApply=0;
        const auto applying=connect(table.pager(),&QAbstractItemModel::modelReset,&table,[&] {
            ++duringApply;
            QVERIFY(!table.exportCsvToFile(file,false));
        });
        input->selectAll(); QTest::keyClicks(input,"item-2"); QTest::keyClick(input,Qt::Key_Return);
        disconnect(applying);
        QVERIFY(duringApply>0);
        QVERIFY(exportButton->isEnabled()); QVERIFY(status->isHidden());
        QVERIFY(table.exportCsvToFile(file,false)); QFile csv(file); QVERIFY(csv.open(QIODevice::ReadOnly));
        QCOMPARE(csv.readAll(),QByteArray("2,item-2\n"));
    }
    void compactTableAndJump()
    {
        AdvancedTable table;
        QStandardItemModel model(100,2);
        for (int row=0;row<100;++row) model.setData(model.index(row,0),row);
        table.setSourceModel(&model); table.resize(560,420); table.show(); QTest::qWait(30);
        QVERIFY(table.minimumSizeHint().width()<600);
        table.pager()->setCurrentPage(2);
        const auto spinners = table.findChildren<QSpinBox*>();
        QVERIFY(!spinners.isEmpty());
        for (auto* spinner : spinners) QCOMPARE(spinner->value(),3);
        table.setFilterRegularExpression(QRegularExpression("^1")); QCOMPARE(table.sortFilterProxy()->rowCount(),11);
        table.sortFilterProxy()->setFilterFixedString("99"); QCOMPARE(table.sortFilterProxy()->rowCount(),1);
        table.setFilterRegularExpression(QRegularExpression("^2$")); QCOMPARE(table.sortFilterProxy()->rowCount(),1);
    }
    void copySortedPagedRow()
    {
        AdvancedTable table;
        QStandardItemModel model(60,2);
        for (int row=0;row<60;++row) {
            model.setData(model.index(row,0),row);
            model.setData(model.index(row,1),QString("value,%1").arg(row));
        }
        table.setSourceModel(&model); table.view()->sortByColumn(0,Qt::DescendingOrder);
        table.pager()->setCurrentPage(1); table.resize(640,420); table.show(); QTest::qWait(20);
        const QModelIndex selected = table.view()->model()->index(0,0);
        table.view()->selectionModel()->select(selected,QItemSelectionModel::ClearAndSelect);
        const QString expected = QString("%1,\"value,%1\"\n").arg(selected.data().toInt());
        bool opened = false;
        QTimer::singleShot(30,&table,[&] {
            auto* menu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
            if (!menu) return;
            opened = true; menu->setActiveAction(menu->actions().first()); QTest::keyClick(menu,Qt::Key_Return);
        });
        table.view()->customContextMenuRequested(table.view()->visualRect(selected).center());
        QTRY_VERIFY(opened); QCOMPARE(QApplication::clipboard()->text(),expected);
    }
    void pinnedTableRecords()
    {
        QStandardItemModel model(12,2);
        for(int r=0;r<12;++r) { model.setData(model.index(r,0),r); model.setData(model.index(r,1),QString("record %1").arg(r)); }
        AdvancedTable table; table.setSourceModel(&model); table.setPageSize(3);
        QAbstractItemModelTester tester(table.pager(),QAbstractItemModelTester::FailureReportingMode::QtTest);
        QVERIFY(table.setPinnedRows({7,2},{9}));
        QCOMPARE(table.pager()->pageCount(),3); QCOMPARE(table.pager()->rowCount(),6);
        for(const auto order:{Qt::AscendingOrder,Qt::DescendingOrder}) {
            table.view()->sortByColumn(0,order);
            for(int page=0;page<3;++page) {
                table.pager()->setCurrentPage(page);
                QCOMPARE(table.pager()->index(0,0).data().toInt(),7);
                QCOMPARE(table.pager()->index(1,0).data().toInt(),2);
                QCOMPARE(table.pager()->index(5,0).data().toInt(),9);
                for(int r=0;r<table.pager()->rowCount();++r) {
                    const auto index=table.pager()->index(r,1);
                    QCOMPARE(table.mapFromSource(table.mapToSource(index)),index);
                }
            }
        }
        QVERIFY(!table.setPinnedRows({7,7})); QVERIFY(!table.setPinnedRows({50}));
        table.setFilterColumn(1); table.setFilterText("record 7");
        QCOMPARE(table.pager()->rowCount(),1); QCOMPARE(table.pager()->pinnedRowCount(),1);
        table.setFilterText(""); QCOMPARE(table.pager()->pinnedRowCount(),3);
        model.insertRow(0); // persistent indexes track source-record identity after insert
        QCOMPARE(table.pager()->index(0,0).data().toInt(),7);
        model.removeRow(8); // remove pinned record 7
        QCOMPARE(table.pager()->index(0,0).data().toInt(),2);
        QCOMPARE(table.pager()->pinnedRowCount(),2);
        table.setPresentationMode(AdvancedTable::PresentationMode::Standard);
        QCOMPARE(table.pager()->rowCount(),model.rowCount()); QCOMPARE(table.pager()->pageCount(),1);
        table.setPresentationMode(AdvancedTable::PresentationMode::Basic);
        QVERIFY(!table.pager()->paginationEnabled());
        table.clearPinnedRows(); QCOMPARE(table.pager()->pinnedRowCount(),0);
        table.setSortingEnabled(false);
        QCOMPARE(table.mapToSource(table.pager()->index(0,0)).row(),0);
        table.setPresentationMode(AdvancedTable::PresentationMode::Paged);
        table.pager()->setCurrentPage(3); model.removeRows(2,10);
        QCOMPARE(table.pager()->currentPage(),0); QCOMPARE(table.pager()->rowCount(),2);
    }
    void standalonePagerModelLifecycle()
    {
        PagedProxyModel pager;
        QAbstractItemModelTester tester(&pager,QAbstractItemModelTester::FailureReportingMode::QtTest);
        auto* model=new QStandardItemModel(5,2);
        for(int r=0;r<5;++r)model->setData(model->index(r,0),r);
        pager.setSourceModel(model); pager.setPageSize(2);
        QVERIFY(pager.setPinnedIndexes({model->index(3,0)},{model->index(1,0)}));
        model->sort(0,Qt::DescendingOrder);
        QCOMPARE(pager.index(0,0).data().toInt(),3);
        QCOMPARE(pager.index(pager.rowCount()-1,0).data().toInt(),1);
        QVERIFY(pager.setData(pager.index(0,1),"edited"));
        QCOMPARE(pager.mapToSource(pager.index(0,1)).data().toString(),QString("edited"));
        QStandardItemModel foreign(1,1); QVERIFY(!pager.mapFromSource(foreign.index(0,0)).isValid());
        delete model;
        QCOMPARE(pager.rowCount(),0); QCOMPARE(pager.columnCount(),0); QCOMPARE(pager.pageCount(),0);
        QStandardItemModel replacement(2,1); pager.setSourceModel(&replacement);
        QCOMPARE(pager.pinnedRowCount(),0); QCOMPARE(pager.rowCount(),2);
        pager.setSourceModel(nullptr); QCOMPARE(pager.rowCount(),0);
    }
    void tableUpdatesAndExports()
    {
        AdvancedTable table; auto* model=new QStandardItemModel(10,2);
        for(int r=0;r<10;++r) { model->setData(model->index(r,0),r); model->setData(model->index(r,1),QString("record,%1").arg(r)); }
        table.setSourceModel(model); table.setPageSize(3);
        QAbstractItemModelTester tester(table.pager(),QAbstractItemModelTester::FailureReportingMode::QtTest);
        const auto first=table.pager()->index(0,1);
        table.view()->selectionModel()->select(first,QItemSelectionModel::ClearAndSelect);
        QSignalSpy reset(table.pager(),&QAbstractItemModel::modelReset);
        QSignalSpy data(table.pager(),&QAbstractItemModel::dataChanged);
        model->setData(model->index(0,1),"updated,record");
        QCOMPARE(reset.count(),0); QVERIFY(data.count()>0);
        QCOMPARE(table.selectedSourceRows().size(),1);
        AdvancedTable::CsvExportOptions options; options.filePath=output.filePath("selected.csv");
        options.scope=AdvancedTable::ExportScope::Selection; options.includeHeader=false;
        QVERIFY(table.exportCsv(options)); QFile file(options.filePath); QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(),QByteArray("0,\"updated,record\"\n"));
        QVERIFY(table.setPinnedRows({0})); table.view()->sortByColumn(0,Qt::DescendingOrder);
        QCOMPARE(table.selectedSourceRows().size(),1); QCOMPARE(table.selectedSourceRows().first().row(),0);
        table.setFilterText("updated"); QCOMPARE(table.pager()->rowCount(),1);
        table.setFilterMode(AdvancedTable::FilterMode::RegularExpression);
        QSignalSpy rejected(&table,&AdvancedTable::filterRejected); table.setFilterText("[");
        QCOMPARE(rejected.count(),1); QCOMPARE(table.pager()->rowCount(),1);
        table.setFilterText("");
#if QT_VERSION < QT_VERSION_CHECK(6,0,0)
        table.setFilterRegExp(QRegExp("updated*",Qt::CaseInsensitive,QRegExp::Wildcard));
        QCOMPARE(table.pager()->rowCount(),1);
        table.setFilterRegExp(QRegExp("record,9",Qt::CaseSensitive,QRegExp::FixedString));
        QCOMPARE(table.pager()->rowCount(),1);
#endif
        model->clear(); QCOMPARE(table.pager()->rowCount(),0); QCOMPARE(table.pager()->pinnedRowCount(),0);
        delete model; QCoreApplication::processEvents();
        QCOMPARE(table.pager()->rowCount(),0); QCOMPARE(table.pager()->columnCount(),0);
        QVERIFY(!table.sourceModel());
    }
    void resultClearRestoresCheckedAndPinnedRows()
    {
        QStandardItemModel model(3,1); AdvancedTable table; table.setSourceModel(&model);
        table.setRowCheckBoxesVisible(true);
        QVERIFY(table.setRowChecked(model.index(1,0),true)); QVERIFY(table.setPinnedRows({2}));
        table.setFilterText("no match"); QCOMPARE(table.pager()->rowCount(),0);
        ResultState result; result.setState(ResultState::State::NoMatch);
        connect(&result,&ResultState::clearFilterRequested,&table,[&]{ table.setFilterText({}); });
        auto* clear=result.findChild<QPushButton*>("EmptyStateAction"); QVERIFY(clear); clear->click();
        QCOMPARE(table.pager()->rowCount(),3); QVERIFY(table.isRowChecked(model.index(1,0)));
        QCOMPARE(table.pinnedSourceRows(AdvancedTable::PinPosition::Top),QModelIndexList{model.index(2,0)});
    }
    void tableMenusProtectLastColumnAndInvalidateOldActions()
    {
        QStandardItemModel model(3,3), replacement(2,1);
        model.setHorizontalHeaderLabels({"Same","Same","Hidden"});
        AdvancedTable table; table.setSourceModel(&model); table.resize(840,450); table.show();
        table.view()->hideColumn(2);
        auto* columns=table.findChild<QMenu*>("AdvancedTableColumns"); QVERIFY(columns);
        columns->aboutToShow();
        QCOMPARE(columns->actions().size(),4);
        QVERIFY(!columns->actions()[2]->isEnabled());
        columns->actions()[0]->trigger(); QVERIFY(table.view()->isColumnHidden(0));
        QVERIFY(!columns->actions()[1]->isEnabled());
        QPointer<QMenu> popup;
        connect(&table,&AdvancedTable::prepareContextMenu,&table,[&](QMenu* menu){popup=menu;});
        table.view()->customContextMenuRequested(table.view()->visualRect(table.pager()->index(0,1)).center());
        QVERIFY(popup);
        auto* hide=popup->findChild<QAction*>("hideColumn"); QVERIFY(hide && !hide->isEnabled());
        auto* submenu=popup->findChild<QMenu*>("contextColumns"); QVERIFY(submenu);
        submenu->actions()[0]->trigger(); QVERIFY(!table.view()->isColumnHidden(0));
        QVERIFY(columns->actions()[0]->isChecked());
        columns->actions()[1]->trigger(); QVERIFY(table.view()->isColumnHidden(1));
        columns->actions().last()->trigger();
        QVERIFY(!table.view()->isColumnHidden(1)); QVERIFY(table.view()->isColumnHidden(2));
        QPointer<QAction> stale=submenu->actions()[1];
        table.setSourceModel(&replacement);
        QVERIFY(!popup || !popup->isVisible());
        if (stale) stale->trigger();
        QCOMPARE(columns->actions().size(),2); QVERIFY(!columns->actions()[0]->isEnabled());
        QVERIFY(!table.view()->isColumnHidden(0));
        replacement.insertColumn(0); QTRY_COMPARE(columns->actions().size(),3);
        columns->actions()[0]->trigger(); QVERIFY(table.view()->isColumnHidden(0));
        replacement.insertColumn(1); QTRY_COMPARE(columns->actions().size(),4);
        QVERIFY(!table.view()->isColumnHidden(0));
        replacement.removeColumns(0,3); QTRY_VERIFY(columns->actions().isEmpty());
    }
    void tableMenuHandlesSynchronousDestruction()
    {
        QScopedPointer<AdvancedTable> table(new AdvancedTable);
        connect(table.data(),&AdvancedTable::contextMenuRequested,this,[&] { table.reset(); });
        table->view()->customContextMenuRequested(QPoint());
        QVERIFY(!table);

        table.reset(new AdvancedTable);
        QPointer<QMenu> menu;
        int prepared = 0;
        connect(table.data(),&AdvancedTable::prepareContextMenu,this,[&](QMenu* current) {
            menu = current;
            if (++prepared == 1) delete current;
            else table.reset();
        });
        table->view()->customContextMenuRequested(QPoint());
        QCOMPARE(prepared,1);
        QVERIFY(!menu);
        QVERIFY(table);
        table->view()->customContextMenuRequested(QPoint());
        QCOMPARE(prepared,2);
        QVERIFY(!menu);
        QVERIFY(!table);
    }
    void tableMenuExtensionUsesSourceIndexes()
    {
        QStandardItemModel model(8,1); for(int r=0;r<8;++r)model.setData(model.index(r,0),r);
        AdvancedTable table; table.setSourceModel(&model); table.setPageSize(3);
        table.view()->sortByColumn(0,Qt::DescendingOrder); table.pager()->setCurrentPage(1);
        table.resize(600,400); table.show(); QTest::qWait(10);
        QPointer<QMenu> opened; int row=-1;
        connect(&table,&AdvancedTable::prepareContextMenu,&table,[&](QMenu* menu,const QModelIndexList& selection) {
            opened=menu; QVERIFY(!selection.isEmpty()); QCOMPARE(selection.first().model(),&model); row=selection.first().row();
            menu->addAction("Business action");
        });
        table.view()->customContextMenuRequested(table.view()->visualRect(table.pager()->index(0,0)).center());
        QVERIFY(opened); QCOMPARE(row,4); QCOMPARE(opened->actions().last()->text(),QString("Business action"));
        model.removeRow(4); // menu action must tolerate the selected source record disappearing
        opened->actions().first()->trigger(); opened->close();
    }

};
int runViewsTests() { ViewsTests checks; char name[]="basewidgets.Views"; char* args[]={name,nullptr}; return QTest::qExec(&checks,1,args); }
#include "TestViews.moc"

#include "mainwindow.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGraphicsView>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QShortcut>
#include <QSpinBox>
#include <QSplitter>
#include <QSqlTableModel>
#include <QStatusBar>
#include <QTableView>
#include <QVBoxLayout>

#include "database.h"
#include "graphicsitems.h"
#include "shapedelegate.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(tr("Фигуры и связи (Qt + SQLite)"));
    buildUi();
    setupModel();
    loadScene();
    updateStatus();
}

void MainWindow::buildUi()
{
    m_scene = new GraphScene(this);
    m_scene->setSceneRect(-2000, -2000, 4000, 4000);
    connect(m_scene, &GraphScene::shapeMoved, this, &MainWindow::onShapeMoved);

    m_view = new QGraphicsView(m_scene);
    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setDragMode(QGraphicsView::RubberBandDrag);

    m_table = new QTableView;

    // ---- панель создания ----
    auto *createBox = new QGroupBox(tr("Новая фигура"));
    auto *cf = new QFormLayout(createBox);
    m_typeCombo = new QComboBox;
    m_typeCombo->addItems(ShapeType::all());
    m_widthSpin = new QDoubleSpinBox;
    m_widthSpin->setRange(10, 400);
    m_widthSpin->setValue(80);
    m_heightSpin = new QDoubleSpinBox;
    m_heightSpin->setRange(10, 400);
    m_heightSpin->setValue(60);
    m_sidesSpin = new QSpinBox;
    m_sidesSpin->setRange(3, 12);
    m_sidesSpin->setValue(5);
    auto *addBtn = new QPushButton(tr("Добавить"));
    cf->addRow(tr("Тип:"), m_typeCombo);
    cf->addRow(tr("Ширина:"), m_widthSpin);
    cf->addRow(tr("Высота:"), m_heightSpin);
    cf->addRow(tr("Сторон:"), m_sidesSpin);
    cf->addRow(addBtn);
    auto syncSides = [this] { m_sidesSpin->setEnabled(m_typeCombo->currentText() == ShapeType::Polygon); };
    connect(m_typeCombo, &QComboBox::currentTextChanged, this, syncSides);
    syncSides();
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::addShape);

    // ---- действия ----
    auto *actBox = new QGroupBox(tr("Действия с выделенными"));
    auto *al = new QVBoxLayout(actBox);
    auto *linkBtn = new QPushButton(tr("Связать две фигуры"));
    auto *delBtn  = new QPushButton(tr("Удалить (Del)"));
    al->addWidget(linkBtn);
    al->addWidget(delBtn);
    connect(linkBtn, &QPushButton::clicked, this, &MainWindow::linkSelected);
    connect(delBtn, &QPushButton::clicked, this, &MainWindow::deleteSelected);
    auto *delKey = new QShortcut(QKeySequence::Delete, this);
    connect(delKey, &QShortcut::activated, this, &MainWindow::deleteSelected);

    // ---- фильтр ----
    auto *fltBox = new QGroupBox(tr("Фильтр таблицы"));
    auto *ff = new QFormLayout(fltBox);
    m_idFilter = new QLineEdit;
    m_idFilter->setPlaceholderText(tr("номера: 1, 3, 5"));
    m_typeFilter = new QComboBox;
    m_typeFilter->addItem(tr("Все типы"));
    m_typeFilter->addItems(ShapeType::all());
    m_countMin = new QSpinBox;
    m_countMin->setRange(0, 100000);
    m_countMax = new QSpinBox;
    m_countMax->setRange(0, 100000);
    m_countMax->setSpecialValueText(tr("без ограничения"));
    auto *applyBtn = new QPushButton(tr("Применить"));
    auto *resetBtn = new QPushButton(tr("Сбросить"));
    auto *hb = new QHBoxLayout;
    hb->addWidget(applyBtn);
    hb->addWidget(resetBtn);
    ff->addRow(tr("Номера фигур:"), m_idFilter);
    ff->addRow(tr("Тип:"), m_typeFilter);
    ff->addRow(tr("Количество от:"), m_countMin);
    ff->addRow(tr("Количество до:"), m_countMax);
    ff->addRow(hb);
    connect(applyBtn, &QPushButton::clicked, this, &MainWindow::applyFilter);
    connect(resetBtn, &QPushButton::clicked, this, &MainWindow::resetFilter);
    connect(m_idFilter, &QLineEdit::returnPressed, this, &MainWindow::applyFilter);

    m_shownLabel = new QLabel;

    auto *left = new QWidget;
    auto *ll = new QVBoxLayout(left);
    ll->addWidget(createBox);
    ll->addWidget(actBox);
    ll->addWidget(fltBox);
    ll->addWidget(m_shownLabel);
    ll->addStretch();
    left->setMaximumWidth(300);

    auto *right = new QSplitter(Qt::Vertical);
    right->addWidget(m_view);
    right->addWidget(m_table);
    right->setStretchFactor(0, 3);
    right->setStretchFactor(1, 2);

    auto *main = new QSplitter(Qt::Horizontal);
    main->addWidget(left);
    main->addWidget(right);
    main->setStretchFactor(1, 1);
    setCentralWidget(main);
}

void MainWindow::setupModel()
{
    m_model = new QSqlTableModel(this);
    m_model->setTable("shapes");
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setSort(m_model->fieldIndex("id"), Qt::AscendingOrder);
    m_model->select();

    const int cId    = m_model->fieldIndex("id");
    const int cType  = m_model->fieldIndex("type");
    const int cW     = m_model->fieldIndex("width");
    const int cH     = m_model->fieldIndex("height");
    const int cSides = m_model->fieldIndex("sides");
    const int cLinks = m_model->fieldIndex("links");
    const int cCount = m_model->fieldIndex("type_count");

    m_model->setHeaderData(cId,    Qt::Horizontal, tr("№"));
    m_model->setHeaderData(cType,  Qt::Horizontal, tr("Тип"));
    m_model->setHeaderData(cW,     Qt::Horizontal, tr("Ширина"));
    m_model->setHeaderData(cH,     Qt::Horizontal, tr("Высота"));
    m_model->setHeaderData(cSides, Qt::Horizontal, tr("Сторон"));
    m_model->setHeaderData(cLinks, Qt::Horizontal, tr("Связана с №"));
    m_model->setHeaderData(cCount, Qt::Horizontal, tr("Фигур такого типа"));

    m_table->setModel(m_model);
    m_table->hideColumn(m_model->fieldIndex("x"));
    m_table->hideColumn(m_model->fieldIndex("y"));
    m_table->setItemDelegateForColumn(cCount, new ShapeCountDelegate(cType, this));
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setDefaultSectionSize(38);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(cLinks, QHeaderView::Stretch);
    m_table->setColumnWidth(cCount, 140);
    m_table->setSortingEnabled(false);

    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MainWindow::onTableSelectionChanged);
}

void MainWindow::loadScene()
{
    for (const ShapeRecord &r : Database::shapes())
        createItem(r);
    for (const auto &l : Database::links()) {
        ShapeItem *a = m_items.value(l.first);
        ShapeItem *b = m_items.value(l.second);
        if (a && b) m_scene->addItem(new LinkItem(a, b));
    }
}

ShapeItem *MainWindow::createItem(const ShapeRecord &r)
{
    auto *it = new ShapeItem(r);
    m_scene->addItem(it);
    m_items.insert(r.id, it);
    return it;
}

void MainWindow::refreshModel()
{
    Database::refreshDerived();
    m_model->select();            // фильтр модели сохраняется
    updateStatus();
}

void MainWindow::updateStatus()
{
    // Для QSqlTableModel строки подгружаются порциями — дочитываем все.
    while (m_model->canFetchMore()) m_model->fetchMore();
    m_shownLabel->setText(tr("В таблице показано: %1 из %2")
                              .arg(m_model->rowCount())
                              .arg(m_items.size()));
}

// ---------------- слоты ----------------

void MainWindow::addShape()
{
    const QString type = m_typeCombo->currentText();
    const int sides = (type == ShapeType::Polygon) ? m_sidesSpin->value() : 0;

    const QPointF c = m_view->mapToScene(m_view->viewport()->rect().center());
    QPointF pos = c + QPointF(QRandomGenerator::global()->bounded(-150, 150),
                              QRandomGenerator::global()->bounded(-100, 100));

    const int id = Database::addShape(type, m_widthSpin->value(), m_heightSpin->value(), sides, pos);
    if (id < 0) {
        statusBar()->showMessage(tr("Ошибка БД: %1").arg(Database::lastError()), 5000);
        return;
    }
    ShapeRecord r;
    r.id = id; r.type = type; r.width = m_widthSpin->value();
    r.height = m_heightSpin->value(); r.sides = sides; r.pos = pos;
    createItem(r);
    refreshModel();
    statusBar()->showMessage(tr("Добавлена фигура №%1").arg(id), 3000);
}

void MainWindow::linkSelected()
{
    QList<ShapeItem *> sel;
    for (QGraphicsItem *it : m_scene->selectedItems())
        if (it->type() == ShapeItem::Type)
            sel << static_cast<ShapeItem *>(it);

    if (sel.size() != 2) {
        statusBar()->showMessage(tr("Для связи выделите ровно две фигуры (Ctrl+клик)"), 4000);
        return;
    }
    if (!Database::addLink(sel[0]->id(), sel[1]->id())) {
        statusBar()->showMessage(tr("Такая связь уже существует"), 4000);
        return;
    }
    m_scene->addItem(new LinkItem(sel[0], sel[1]));
    refreshModel();
    statusBar()->showMessage(tr("Связаны фигуры №%1 и №%2").arg(sel[0]->id()).arg(sel[1]->id()), 3000);
}

void MainWindow::deleteSelected()
{
    QList<ShapeItem *> sel;
    for (QGraphicsItem *it : m_scene->selectedItems())
        if (it->type() == ShapeItem::Type)
            sel << static_cast<ShapeItem *>(it);

    if (sel.isEmpty()) {
        statusBar()->showMessage(tr("Нет выделенных фигур"), 3000);
        return;
    }
    for (ShapeItem *s : sel) {
        const int id = s->id();
        Database::removeShape(id);      // из БД (вместе со связями)
        m_items.remove(id);
        delete s;                       // со сцены; линии удаляются в деструкторе
    }
    refreshModel();
    statusBar()->showMessage(tr("Удалено фигур: %1").arg(sel.size()), 3000);
}

void MainWindow::applyFilter()
{
    QStringList cond;

    const QString idText = m_idFilter->text().trimmed();
    if (!idText.isEmpty()) {
        QStringList ids;
        const QStringList tokens = idText.split(QRegularExpression("[,;\\s]+"), Qt::SkipEmptyParts);
        for (const QString &t : tokens) {
            bool ok = false;
            const int v = t.toInt(&ok);
            if (!ok) {
                statusBar()->showMessage(tr("Некорректный номер: «%1»").arg(t), 4000);
                return;
            }
            ids << QString::number(v);
        }
        cond << QString("id IN (%1)").arg(ids.join(","));
    }
    if (m_typeFilter->currentIndex() > 0)
        cond << QString("type = '%1'").arg(m_typeFilter->currentText());   // значение из фиксированного списка
    if (m_countMin->value() > 0)
        cond << QString("type_count >= %1").arg(m_countMin->value());
    if (m_countMax->value() > 0)
        cond << QString("type_count <= %1").arg(m_countMax->value());

    // Меняется только отображение в модели — строки в БД остаются нетронутыми.
    m_model->setFilter(cond.join(" AND "));
    m_model->select();
    updateStatus();
}

void MainWindow::resetFilter()
{
    m_idFilter->clear();
    m_typeFilter->setCurrentIndex(0);
    m_countMin->setValue(0);
    m_countMax->setValue(0);
    applyFilter();
}

void MainWindow::onTableSelectionChanged()
{
    const int cId = m_model->fieldIndex("id");
    m_scene->clearSelection();
    const auto rows = m_table->selectionModel()->selectedRows();
    for (const QModelIndex &ix : rows) {
        const int id = m_model->data(m_model->index(ix.row(), cId)).toInt();
        if (ShapeItem *it = m_items.value(id))
            it->setSelected(true);
    }
}

void MainWindow::onShapeMoved(int id, const QPointF &pos)
{
    Database::updatePos(id, pos);
}

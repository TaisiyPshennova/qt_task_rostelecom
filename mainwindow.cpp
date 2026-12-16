#include "mainwindow.h"
#include "countdelegate.h"
#include "database.h"
#include "shapeitems.h"

#include <QComboBox>
#include <QFormLayout>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSet>
#include <QSpinBox>
#include <QSplitter>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

static const QStringList kTypes = {"Ellipse", "Rectangle", "Polygon"};

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("Фигуры и связи (Qt + SQLite)");
    resize(1150, 650);
    buildUi();
    loadFromDb();
}

void MainWindow::buildUi()
{
    // ---------- сцена ----------
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(0, 0, 700, 560);
    m_view = new QGraphicsView(m_scene);
    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setDragMode(QGraphicsView::RubberBandDrag);

    // ---------- создание фигур ----------
    auto *createBox = new QGroupBox("Новая фигура");
    auto *createForm = new QFormLayout(createBox);
    m_typeBox = new QComboBox;
    m_typeBox->addItems(kTypes);
    m_wSpin = new QSpinBox;  m_wSpin->setRange(20, 300);  m_wSpin->setValue(80);
    m_hSpin = new QSpinBox;  m_hSpin->setRange(20, 300);  m_hSpin->setValue(60);
    m_sidesSpin = new QSpinBox; m_sidesSpin->setRange(3, 12); m_sidesSpin->setValue(5);
    auto *addBtn = new QPushButton("Добавить");
    auto *linkBtn = new QPushButton("Связать две выделенные");
    auto *delBtn = new QPushButton("Удалить выбранную");
    createForm->addRow("Тип:", m_typeBox);
    createForm->addRow("Ширина:", m_wSpin);
    createForm->addRow("Высота:", m_hSpin);
    createForm->addRow("Углов (многоуг.):", m_sidesSpin);
    createForm->addRow(addBtn);
    createForm->addRow(linkBtn);
    createForm->addRow(delBtn);
    connect(m_typeBox, &QComboBox::currentTextChanged, this,
            [this](const QString &t) { m_sidesSpin->setEnabled(t == "Polygon"); });
    m_sidesSpin->setEnabled(false);

    // ---------- фильтры ----------
    auto *filterBox = new QGroupBox("Фильтр таблицы");
    auto *filterForm = new QFormLayout(filterBox);
    m_idFilter = new QLineEdit;
    m_idFilter->setPlaceholderText("номера через запятую: 1, 3, 5");
    m_typeFilter = new QComboBox;
    m_typeFilter->addItem("Все типы");
    m_typeFilter->addItems(kTypes);
    m_minCnt = new QSpinBox; m_minCnt->setRange(0, 100000);
    m_maxCnt = new QSpinBox; m_maxCnt->setRange(0, 100000);
    m_maxCnt->setSpecialValueText("без ограничения");
    auto *applyBtn = new QPushButton("Применить");
    auto *resetBtn = new QPushButton("Сбросить");
    filterForm->addRow("Номера:", m_idFilter);
    filterForm->addRow("Тип:", m_typeFilter);
    filterForm->addRow("Кол-во от:", m_minCnt);
    filterForm->addRow("Кол-во до:", m_maxCnt);
    filterForm->addRow(applyBtn);
    filterForm->addRow(resetBtn);

    // ---------- таблица: QSqlTableModel + QTableView + делегат ----------
    m_model = new QSqlTableModel(this);
    m_model->setTable("shapes_view");
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setHeaderData(0, Qt::Horizontal, "Номер");
    m_model->setHeaderData(1, Qt::Horizontal, "Тип");
    m_model->setHeaderData(2, Qt::Horizontal, "Связи");
    m_model->setHeaderData(3, Qt::Horizontal, "Кол-во такого типа");
    m_model->select();

    m_table = new QTableView;
    m_table->setModel(m_model);
    m_table->setItemDelegateForColumn(3, new CountDelegate(m_table));
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSortingEnabled(true);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->verticalHeader()->setDefaultSectionSize(32);

    // ---------- компоновка ----------
    auto *right = new QWidget;
    auto *rl = new QVBoxLayout(right);
    auto *top = new QHBoxLayout;
    top->addWidget(createBox);
    top->addWidget(filterBox);
    rl->addLayout(top);
    rl->addWidget(m_table, 1);

    auto *split = new QSplitter;
    split->addWidget(m_view);
    split->addWidget(right);
    split->setStretchFactor(0, 3);
    split->setStretchFactor(1, 2);
    setCentralWidget(split);

    connect(addBtn, &QPushButton::clicked, this, &MainWindow::addShape);
    connect(linkBtn, &QPushButton::clicked, this, &MainWindow::linkSelected);
    connect(delBtn, &QPushButton::clicked, this, &MainWindow::deleteSelected);
    connect(applyBtn, &QPushButton::clicked, this, &MainWindow::applyFilter);
    connect(resetBtn, &QPushButton::clicked, this, &MainWindow::resetFilter);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MainWindow::tableSelectionChanged);
}

ShapeItem *MainWindow::createItem(const ShapeRec &rec)
{
    auto *item = new ShapeItem(rec);
    item->onMoved = [](ShapeItem *s) { Db::savePos(s->id(), s->x(), s->y()); };
    m_scene->addItem(item);
    m_items.insert(rec.id, item);
    return item;
}

void MainWindow::loadFromDb()
{
    for (const ShapeRec &r : Db::loadShapes())
        createItem(r);
    for (const auto &l : Db::loadLinks()) {
        ShapeItem *a = m_items.value(l.first);
        ShapeItem *b = m_items.value(l.second);
        if (a && b)
            m_scene->addItem(new EdgeItem(a, b));
    }
}

void MainWindow::addShape()
{
    ShapeRec r;
    r.type = m_typeBox->currentText();
    r.w = m_wSpin->value();
    r.h = m_hSpin->value();
    r.sides = m_sidesSpin->value();
    r.x = 80 + QRandomGenerator::global()->bounded(540);
    r.y = 80 + QRandomGenerator::global()->bounded(400);
    r.id = Db::addShape(r);
    if (r.id < 0) {
        QMessageBox::warning(this, "Ошибка", "Не удалось сохранить фигуру в БД.");
        return;
    }
    createItem(r);
    m_model->select();
}

void MainWindow::linkSelected()
{
    QList<ShapeItem *> sel;
    for (QGraphicsItem *it : m_scene->selectedItems())
        if (auto *s = dynamic_cast<ShapeItem *>(it))
            sel << s;
    if (sel.size() != 2) {
        QMessageBox::information(this, "Связь", "Выделите на сцене ровно две фигуры (Ctrl + клик).");
        return;
    }
    // уже связаны?
    for (EdgeItem *e : sel[0]->edges())
        if (e->other(sel[0]) == sel[1])
            return;
    if (Db::addLink(sel[0]->id(), sel[1]->id())) {
        m_scene->addItem(new EdgeItem(sel[0], sel[1]));
        m_model->select();
    }
}

void MainWindow::removeItem(int id)
{
    ShapeItem *s = m_items.take(id);
    if (!s) return;
    // сначала убираем все линии, привязанные к фигуре
    const auto edges = s->edges();
    for (EdgeItem *e : edges) {
        e->other(s)->removeEdge(e);
        m_scene->removeItem(e);
        delete e;
    }
    m_scene->removeItem(s);
    delete s;
}

void MainWindow::deleteSelected()
{
    QSet<int> ids;
    for (QGraphicsItem *it : m_scene->selectedItems())
        if (auto *s = dynamic_cast<ShapeItem *>(it))
            ids << s->id();
    const auto rows = m_table->selectionModel()->selectedRows(0);
    for (const QModelIndex &i : rows)
        ids << i.data().toInt();

    if (ids.isEmpty()) {
        QMessageBox::information(this, "Удаление", "Выберите фигуру на сцене или строку в таблице.");
        return;
    }
    for (int id : std::as_const(ids)) {
        if (Db::removeShape(id))   // связи в БД удалятся каскадом
            removeItem(id);        // линии на сцене удаляем вручную
    }
    m_model->select();
}

void MainWindow::applyFilter()
{
    QStringList cond;

    const QString idText = m_idFilter->text().trimmed();
    if (!idText.isEmpty()) {
        QStringList ids;
        for (const QString &part : idText.split(QRegularExpression("[,;\\s]+"), Qt::SkipEmptyParts)) {
            bool ok = false;
            int v = part.toInt(&ok);
            if (ok) ids << QString::number(v);
        }
        if (ids.isEmpty()) {
            QMessageBox::warning(this, "Фильтр", "Номера должны быть целыми числами через запятую.");
            return;
        }
        cond << QString("id IN (%1)").arg(ids.join(','));
    }
    if (m_typeFilter->currentIndex() > 0)
        cond << QString("type = '%1'").arg(m_typeFilter->currentText());
    if (m_minCnt->value() > 0)
        cond << QString("cnt >= %1").arg(m_minCnt->value());
    if (m_maxCnt->value() > 0)
        cond << QString("cnt <= %1").arg(m_maxCnt->value());

    // Данные в БД не трогаем: меняется только то, что показывает модель
    m_model->setFilter(cond.join(" AND "));
    m_model->select();
}

void MainWindow::resetFilter()
{
    m_idFilter->clear();
    m_typeFilter->setCurrentIndex(0);
    m_minCnt->setValue(0);
    m_maxCnt->setValue(0);
    m_model->setFilter(QString());
    m_model->select();
}

void MainWindow::tableSelectionChanged()
{
    // выбор строки в таблице подсвечивает фигуру на сцене
    QSet<int> ids;
    for (const QModelIndex &i : m_table->selectionModel()->selectedRows(0))
        ids << i.data().toInt();
    m_scene->blockSignals(true);
    m_scene->clearSelection();
    for (int id : std::as_const(ids))
        if (ShapeItem *s = m_items.value(id))
            s->setSelected(true);
    m_scene->blockSignals(false);
}

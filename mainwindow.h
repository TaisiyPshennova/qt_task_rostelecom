#pragma once
#include <QHash>
#include <QMainWindow>

class QComboBox;
class QGraphicsScene;
class QGraphicsView;
class QLineEdit;
class QSpinBox;
class QSqlTableModel;
class QTableView;
class ShapeItem;
struct ShapeRec;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void addShape();
    void linkSelected();
    void deleteSelected();
    void applyFilter();
    void resetFilter();
    void tableSelectionChanged();

private:
    void buildUi();
    void loadFromDb();
    ShapeItem *createItem(const ShapeRec &rec);
    void removeItem(int id);

    QGraphicsScene *m_scene = nullptr;
    QGraphicsView *m_view = nullptr;
    QSqlTableModel *m_model = nullptr;
    QTableView *m_table = nullptr;
    QHash<int, ShapeItem *> m_items;   // id -> элемент сцены

    // элементы управления создания
    QComboBox *m_typeBox = nullptr;
    QSpinBox *m_wSpin = nullptr, *m_hSpin = nullptr, *m_sidesSpin = nullptr;
    // элементы управления фильтра
    QLineEdit *m_idFilter = nullptr;
    QComboBox *m_typeFilter = nullptr;
    QSpinBox *m_minCnt = nullptr, *m_maxCnt = nullptr;
};

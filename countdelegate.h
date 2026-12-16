#pragma once
#include <QStyledItemDelegate>

// Делегат: вместо числа рисует 1, 2 или 3 фигурки типа строки
//   1..3 элемента  -> 1 фигурка
//   4..10 элементов -> 2 фигурки
//   >10 элементов  -> 3 фигурки
class CountDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *p, const QStyleOptionViewItem &opt, const QModelIndex &idx) const override;
    QSize sizeHint(const QStyleOptionViewItem &opt, const QModelIndex &idx) const override;

    static int iconsFor(int count);
    static constexpr int TypeColumn = 1;
};

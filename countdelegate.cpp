#include "countdelegate.h"
#include "shapeitems.h"
#include <QApplication>
#include <QPainter>

int CountDelegate::iconsFor(int count)
{
    if (count <= 3) return 1;
    if (count <= 10) return 2;
    return 3;
}

void CountDelegate::paint(QPainter *p, const QStyleOptionViewItem &opt, const QModelIndex &idx) const
{
    // Рисуем фон ячейки (в т.ч. выделение), но без текста
    QStyleOptionViewItem o = opt;
    initStyleOption(&o, idx);
    o.text.clear();
    QStyle *st = o.widget ? o.widget->style() : QApplication::style();
    st->drawControl(QStyle::CE_ItemViewItem, &o, p, o.widget);

    const int count = idx.data().toInt();
    const QString type = idx.model()->index(idx.row(), TypeColumn).data().toString();
    const int n = iconsFor(count);

    const int size = qMin(24, opt.rect.height() - 6);
    const int gap = 6;
    const int total = n * size + (n - 1) * gap;
    int x = opt.rect.center().x() - total / 2;
    const int y = opt.rect.center().y() - size / 2;

    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(QPen(Qt::darkBlue, 1.5));
    p->setBrush(QColor(170, 210, 255));
    for (int i = 0; i < n; ++i) {
        p->drawPath(ShapeItem::makePath(type, QRectF(x, y, size, size), 5));
        x += size + gap;
    }
    p->restore();
}

QSize CountDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const
{
    return QSize(3 * 24 + 2 * 6 + 12, 32);
}

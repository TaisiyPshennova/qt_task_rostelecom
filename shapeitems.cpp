#include "shapeitems.h"
#include <QGraphicsSimpleTextItem>
#include <QPen>
#include <QPolygonF>
#include <cmath>

QPainterPath ShapeItem::makePath(const QString &type, const QRectF &box, int sides)
{
    QPainterPath p;
    if (type == "Ellipse") {
        p.addEllipse(box);
    } else if (type == "Rectangle") {
        p.addRect(box);
    } else { // Polygon: правильный n-угольник, вписанный в box
        QPolygonF poly;
        const int n = qMax(3, sides);
        for (int i = 0; i < n; ++i) {
            double ang = -M_PI / 2 + 2 * M_PI * i / n;
            poly << QPointF(box.center().x() + std::cos(ang) * box.width() / 2,
                            box.center().y() + std::sin(ang) * box.height() / 2);
        }
        p.addPolygon(poly);
        p.closeSubpath();
    }
    return p;
}

ShapeItem::ShapeItem(const ShapeRec &rec) : m_rec(rec)
{
    setPath(makePath(rec.type, QRectF(-rec.w / 2, -rec.h / 2, rec.w, rec.h), rec.sides));
    setBrush(QColor(170, 210, 255));
    setPen(QPen(Qt::darkBlue, 2));
    setPos(rec.x, rec.y);
    setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
    setZValue(1);

    // Подпись с id по центру фигуры
    auto *label = new QGraphicsSimpleTextItem(QString::number(rec.id), this);
    label->setPos(-label->boundingRect().width() / 2, -label->boundingRect().height() / 2);
}

QVariant ShapeItem::itemChange(GraphicsItemChange change, const QVariant &value)
{
    if (change == ItemPositionHasChanged) {
        for (EdgeItem *e : std::as_const(m_edges))
            e->updatePosition();
    }
    return QGraphicsPathItem::itemChange(change, value);
}

void ShapeItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    QGraphicsPathItem::mouseReleaseEvent(event);
    if (onMoved) onMoved(this);
}

EdgeItem::EdgeItem(ShapeItem *a, ShapeItem *b) : m_a(a), m_b(b)
{
    setPen(QPen(Qt::darkGray, 2));
    setZValue(0);
    a->addEdge(this);
    b->addEdge(this);
    updatePosition();
}

void EdgeItem::updatePosition()
{
    setLine(QLineF(m_a->pos(), m_b->pos()));
}

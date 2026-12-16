#pragma once
#include "database.h"
#include <QGraphicsLineItem>
#include <QGraphicsPathItem>
#include <functional>

class EdgeItem;

// Графическая фигура на сцене (наследуем QGraphicsPathItem: одним классом рисуем все 3 типа)
class ShapeItem : public QGraphicsPathItem
{
public:
    explicit ShapeItem(const ShapeRec &rec);

    int id() const { return m_rec.id; }
    const QList<EdgeItem *> &edges() const { return m_edges; }
    void addEdge(EdgeItem *e) { m_edges << e; }
    void removeEdge(EdgeItem *e) { m_edges.removeAll(e); }

    std::function<void(ShapeItem *)> onMoved;   // вызывается после перетаскивания

    // Общая функция: путь фигуры нужного типа (используется и сценой, и делегатом)
    static QPainterPath makePath(const QString &type, const QRectF &box, int sides);

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;

private:
    ShapeRec m_rec;
    QList<EdgeItem *> m_edges;
};

// Связь между двумя фигурами: линия, которая следует за фигурами
class EdgeItem : public QGraphicsLineItem
{
public:
    EdgeItem(ShapeItem *a, ShapeItem *b);
    ShapeItem *a() const { return m_a; }
    ShapeItem *b() const { return m_b; }
    ShapeItem *other(ShapeItem *s) const { return s == m_a ? m_b : m_a; }
    void updatePosition();

private:
    ShapeItem *m_a;
    ShapeItem *m_b;
};

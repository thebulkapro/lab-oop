#include "shapeitem.h"
#include <QPainter>
#include <QtMath>

QString shapeName(int type)
{
    switch (type) {
    case 0: return QString::fromUtf8("Прямоугольник");
    case 1: return QString::fromUtf8("Эллипс");
    case 2: return QString::fromUtf8("Многоугольник");
    default: return QString();
    }
}

QColor shapeColor(int type)
{
    switch (type) {
    case 0: return QColor(173, 206, 244);
    case 1: return QColor(170, 223, 190);
    default: return QColor(247, 211, 154);
    }
}

QPainterPath shapePath(int type, const QRectF &rect)
{
    QPainterPath path;
    if (type == 0) path.addRect(rect);
    else if (type == 1) path.addEllipse(rect);
    else {
        // Пять вершин на эллипсе, ограниченном заданной шириной и высотой.
        for (int i = 0; i < 5; ++i) {
            double angle = qDegreesToRadians(-90.0 + i * 72.0);
            QPointF point(rect.center().x() + rect.width()/2 * qCos(angle),
                          rect.center().y() + rect.height()/2 * qSin(angle));
            if (i == 0) path.moveTo(point); else path.lineTo(point);
        }
        path.closeSubpath();
        // Подгоняем сам пятиугольник, а не описанный эллипс, под размеры.
        QRectF bounds = path.boundingRect();
        QTransform transform;
        transform.translate(rect.left(), rect.top());
        transform.scale(rect.width()/bounds.width(), rect.height()/bounds.height());
        transform.translate(-bounds.left(), -bounds.top());
        path = transform.map(path);
    }
    return path;
}

ShapeItem::ShapeItem(int id, int type, int width, int height)
    : figureId(id), figureType(type), figureRect(0, 0, width, height)
{
    setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
    setToolTip(QString("%1 №%2").arg(shapeName(type)).arg(id));
    setZValue(1);
}

QRectF ShapeItem::boundingRect() const { return figureRect.adjusted(-2,-2,2,2); }
QPainterPath ShapeItem::shape() const { return shapePath(figureType, figureRect); }

void ShapeItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(QPen(isSelected() ? QColor(200, 70, 35) : QColor(55, 65, 75),
                        isSelected() ? 3 : 1.5));
    painter->setBrush(shapeColor(figureType));
    painter->drawPath(shape());
    painter->setPen(Qt::black);
    painter->drawText(figureRect, Qt::AlignCenter, QString::number(figureId));
}

QVariant ShapeItem::itemChange(GraphicsItemChange change, const QVariant &value)
{
    if (change == ItemPositionHasChanged) emit positionChanged(figureId, value.toPointF());
    return QGraphicsObject::itemChange(change, value);
}

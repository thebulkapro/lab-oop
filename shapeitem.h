#ifndef SHAPEITEM_H
#define SHAPEITEM_H
#include <QGraphicsObject>
#include <QPainterPath>

QString shapeName(int type);
QPainterPath shapePath(int type, const QRectF &rect);
QColor shapeColor(int type);

class ShapeItem : public QGraphicsObject {
    Q_OBJECT
public:
    ShapeItem(int id, int type, int width, int height);
    int id() const { return figureId; }
    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) override;
signals:
    void positionChanged(int id, const QPointF &position);
protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;
private:
    int figureId;
    int figureType;
    QRectF figureRect;
};
#endif

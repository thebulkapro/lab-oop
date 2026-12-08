#include "countdelegate.h"
#include "shapeitem.h"
#include <QPainter>
#include <QApplication>

int CountDelegate::iconCount(int count)
{
    if (count <= 0) return 0;
    if (count <= 3) return 1;
    if (count <= 10) return 2;
    return 3;
}

void CountDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const
{
    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);
    opt.text.clear();
    const QWidget *widget = opt.widget;
    QStyle *style = widget ? widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, widget);
    int count = index.data().toInt();
    int type = index.sibling(index.row(), 1).data().toInt();
    painter->save();
    painter->setClipRect(option.rect);
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setBrush(shapeColor(type));
    painter->setPen(QColor(55, 65, 75));
    for (int i = 0; i < iconCount(count); ++i) {
        QRectF rect(option.rect.left()+8+i*26, option.rect.center().y()-9, 20, 18);
        painter->drawPath(shapePath(type, rect));
    }
    painter->setPen(option.palette.color((option.state & QStyle::State_Selected)
                                         ? QPalette::HighlightedText : QPalette::Text));
    painter->drawText(option.rect.adjusted(90, 0, -6, 0), Qt::AlignVCenter|Qt::AlignLeft,
                      QString::number(count));
    painter->restore();
}

QSize CountDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const
{ return QSize(140, 32); }

QString TypeDelegate::displayText(const QVariant &value, const QLocale &) const
{ return shapeName(value.toInt()); }

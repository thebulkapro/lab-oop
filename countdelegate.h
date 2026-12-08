#ifndef COUNTDELEGATE_H
#define COUNTDELEGATE_H
#include <QStyledItemDelegate>

class CountDelegate : public QStyledItemDelegate {
public:
    explicit CountDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}
    static int iconCount(int count);
    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override;
};

class TypeDelegate : public QStyledItemDelegate {
public:
    explicit TypeDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}
    QString displayText(const QVariant &value, const QLocale &) const override;
};
#endif

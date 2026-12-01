#include "delegates.h"

#include <QComboBox>
#include <QDate>

// ------------------------------------------------------------------
//  SexDelegate
// ------------------------------------------------------------------
SexDelegate::SexDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QString SexDelegate::sexText(int value)
{
    return value == 2 ? QObject::tr("女") : QObject::tr("男");
}

QWidget *SexDelegate::createEditor(QWidget *parent,
                                   const QStyleOptionViewItem &,
                                   const QModelIndex &) const
{
    auto *editor = new QComboBox(parent);
    editor->addItem(tr("男"), 1);
    editor->addItem(tr("女"), 2);
    return editor;
}

void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    auto *combo = qobject_cast<QComboBox *>(editor);
    if (!combo)
        return;
    const int value = index.data(Qt::EditRole).toInt();
    const int pos = combo->findData(value == 2 ? 2 : 1);
    combo->setCurrentIndex(pos < 0 ? 0 : pos);
}

void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                               const QModelIndex &index) const
{
    auto *combo = qobject_cast<QComboBox *>(editor);
    if (!combo)
        return;
    model->setData(index, combo->currentData().toInt(), Qt::EditRole);
}

void SexDelegate::initStyleOption(QStyleOptionViewItem *option,
                                  const QModelIndex &index) const
{
    QStyledItemDelegate::initStyleOption(option, index);
    if (index.isValid())
        option->text = sexText(index.data(Qt::DisplayRole).toInt());
}

// ------------------------------------------------------------------
//  DateDelegate
// ------------------------------------------------------------------
DateDelegate::DateDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

void DateDelegate::initStyleOption(QStyleOptionViewItem *option,
                                   const QModelIndex &index) const
{
    QStyledItemDelegate::initStyleOption(option, index);
    if (!index.isValid())
        return;
    const QDate date = index.data(Qt::DisplayRole).toDate();
    if (date.isValid())
        option->text = date.toString(QStringLiteral("yyyy-MM-dd"));
}

// ------------------------------------------------------------------
//  DecimalsDelegate
// ------------------------------------------------------------------
DecimalsDelegate::DecimalsDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

void DecimalsDelegate::initStyleOption(QStyleOptionViewItem *option,
                                       const QModelIndex &index) const
{
    QStyledItemDelegate::initStyleOption(option, index);
    if (!index.isValid())
        return;
    const QVariant value = index.data(Qt::DisplayRole);
    if (value.isValid() && value.canConvert<double>())
        option->text = QString::number(value.toDouble(), 'f', 1);
}

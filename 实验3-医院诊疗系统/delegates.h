#ifndef DELEGATES_H
#define DELEGATES_H

#include <QStyledItemDelegate>

/**
 * @brief 性别列的代理
 *
 * 数据库中 SEX 用 1/2 存储（1-男 2-女）。若不处理，表格直接显示数字，
 * 编辑时也只能输入数字。本代理完成三件事：
 *   1) 显示：把 1/2 转成“男/女”；
 *   2) 编辑：提供下拉框（QComboBox）；
 *   3) 回写：把下拉框的选择转回 1/2 存入模型。
 */
class SexDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit SexDelegate(QObject *parent = nullptr);

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;
    void initStyleOption(QStyleOptionViewItem *option,
                         const QModelIndex &index) const override;

    static QString sexText(int value);
};

/**
 * @brief 日期列代理：把 QDate 统一显示成 yyyy-MM-dd
 * （默认会按系统区域格式显示成 1985/3/12）
 */
class DateDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit DateDelegate(QObject *parent = nullptr);

    void initStyleOption(QStyleOptionViewItem *option,
                         const QModelIndex &index) const override;
};

/**
 * @brief 数值列代理：身高、体重固定保留 1 位小数
 */
class DecimalsDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit DecimalsDelegate(QObject *parent = nullptr);

    void initStyleOption(QStyleOptionViewItem *option,
                         const QModelIndex &index) const override;
};

#endif // DELEGATES_H

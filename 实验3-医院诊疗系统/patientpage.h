#ifndef PATIENTPAGE_H
#define PATIENTPAGE_H

#include <QWidget>
#include <QStringList>

class QLineEdit;
class QTableView;
class QLabel;
class QSqlTableModel;

/**
 * @brief 患者信息管理页
 *
 * Model/View 结构：
 *   QSqlTableModel（模型，直接映射 patient 表）
 *        ↕
 *   QTableView（视图，负责显示与就地编辑）
 *
 * 增删改通过模型完成并 submitAll() 提交，提交后重新 select() 让视图刷新；
 * 查询用 QSqlQuery 预处理语句做模糊匹配，再把命中的主键回填成模型的 filter，
 * 这样既能用上 QSqlQuery 的通用查询能力，又保持表格可编辑。
 */
class PatientPage : public QWidget
{
    Q_OBJECT

public:
    explicit PatientPage(QWidget *parent = nullptr);

    /// 重新从数据库加载数据（回到全部记录）
    void refresh();

    /// 供自动化测试/演示使用
    QSqlTableModel *model() const { return m_model; }
    void setSearchText(const QString &text);

    /// 删除确认提示的统一文案
    static QString deleteConfirmText(const QString &name, const QString &id);

signals:
    /// 底部状态栏提示
    void statusMessage(const QString &text);

private slots:
    void onSearch();
    void onReset();
    void onAdd();
    void onEdit();
    void onDelete();

private:
    void setupUi();
    void setupModel();
    void updateCountLabel(const QString &extra = QString());
    void applyFilterByIds(const QStringList &ids);
    QStringList searchIds(const QString &keyword, QString *errorString) const;
    bool idExists(const QString &id) const;
    void selectRowById(const QString &id);

    QLineEdit       *m_searchEdit = nullptr;
    QTableView      *m_tableView  = nullptr;
    QSqlTableModel  *m_model      = nullptr;
    QLabel          *m_countLabel = nullptr;
};

#endif // PATIENTPAGE_H

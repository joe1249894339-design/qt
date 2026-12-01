#include "patientpage.h"
#include "patientdialog.h"
#include "delegates.h"
#include "database.h"

#include <QLineEdit>
#include <QTableView>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSqlTableModel>
#include <QSqlRecord>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QItemSelectionModel>
#include <QDateTime>
#include <QVariant>

namespace {
// patient 表在模型中的列序号（与数据库字段顺序一致）
enum Column {
    ColId = 0, ColIdCard, ColName, ColSex, ColDob,
    ColHeight, ColWeight, ColMobile, ColAge, ColCreated
};
}

PatientPage::PatientPage(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    setupModel();
}

void PatientPage::setupUi()
{
    setObjectName(QStringLiteral("patientPage"));

    // —— 顶部操作条 ——
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(tr("输入姓名 / 身份证号 / 手机号 / 编号进行查询"));
    m_searchEdit->setClearButtonEnabled(true);

    auto *searchBtn = new QPushButton(tr("查找"), this);
    searchBtn->setObjectName(QStringLiteral("primaryButton"));
    auto *resetBtn  = new QPushButton(tr("显示全部"), this);
    auto *addBtn    = new QPushButton(tr("添加"), this);
    auto *editBtn   = new QPushButton(tr("修改"), this);
    auto *delBtn    = new QPushButton(tr("删除"), this);
    delBtn->setObjectName(QStringLiteral("dangerButton"));

    auto *toolLayout = new QHBoxLayout;
    toolLayout->setSpacing(10);
    toolLayout->addWidget(m_searchEdit, 1);
    toolLayout->addWidget(searchBtn);
    toolLayout->addWidget(resetBtn);
    toolLayout->addSpacing(16);
    toolLayout->addWidget(addBtn);
    toolLayout->addWidget(editBtn);
    toolLayout->addWidget(delBtn);

    // —— 表格视图 ——
    m_tableView = new QTableView(this);
    m_tableView->setAlternatingRowColors(true);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setEditTriggers(QAbstractItemView::DoubleClicked
                                 | QAbstractItemView::SelectedClicked);
    m_tableView->verticalHeader()->setDefaultSectionSize(32);
    m_tableView->horizontalHeader()->setHighlightSections(false);
    m_tableView->setSortingEnabled(true);

    m_countLabel = new QLabel(this);
    m_countLabel->setObjectName(QStringLiteral("countLabel"));

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 14, 16, 10);
    mainLayout->setSpacing(10);
    mainLayout->addLayout(toolLayout);
    mainLayout->addWidget(m_tableView, 1);
    mainLayout->addWidget(m_countLabel);

    connect(searchBtn, &QPushButton::clicked, this, &PatientPage::onSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &PatientPage::onSearch);
    connect(resetBtn, &QPushButton::clicked, this, &PatientPage::onReset);
    connect(addBtn,  &QPushButton::clicked, this, &PatientPage::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &PatientPage::onEdit);
    connect(delBtn,  &QPushButton::clicked, this, &PatientPage::onDelete);
}

void PatientPage::setupModel()
{
    m_model = new QSqlTableModel(this, Database::instance().database());
    m_model->setTable(QStringLiteral("patient"));
    // 手动提交：一组修改确认无误后再 write to database
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);

    const QStringList headers = {
        tr("患者编号"), tr("身份证号"), tr("姓名"), tr("性别"), tr("出生日期"),
        tr("身高(cm)"), tr("体重(kg)"), tr("手机号"), tr("年龄"), tr("创建时间")
    };
    for (int i = 0; i < headers.size(); ++i)
        m_model->setHeaderData(i, Qt::Horizontal, headers.at(i));

    m_model->select();

    m_tableView->setModel(m_model);

    // 自定义代理：性别显示“男/女”并可下拉编辑，日期、身高体重统一显示格式
    m_tableView->setItemDelegateForColumn(ColSex, new SexDelegate(this));
    m_tableView->setItemDelegateForColumn(ColDob, new DateDelegate(this));
    m_tableView->setItemDelegateForColumn(ColHeight, new DecimalsDelegate(this));
    m_tableView->setItemDelegateForColumn(ColWeight, new DecimalsDelegate(this));

    QHeaderView *header = m_tableView->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(ColName, QHeaderView::Stretch);  // 姓名列占满剩余宽度
    m_tableView->hideColumn(ColCreated);   // 创建时间默认不显示，避免列过宽
    m_tableView->verticalHeader()->setVisible(false);

    updateCountLabel();
}

void PatientPage::refresh()
{
    m_model->setFilter(QString());
    m_model->select();
    m_searchEdit->clear();
    updateCountLabel();
    emit statusMessage(tr("已重新加载患者数据"));
}

void PatientPage::setSearchText(const QString &text)
{
    m_searchEdit->setText(text);
}

void PatientPage::updateCountLabel(const QString &extra)
{
    const QString base = tr("共 %1 条记录").arg(m_model->rowCount());
    m_countLabel->setText(extra.isEmpty() ? base : base + QStringLiteral("    ") + extra);
}

QStringList PatientPage::searchIds(const QString &keyword, QString *errorString) const
{
    QStringList ids;
    // 通用查询：QSqlQuery + 预处理语句，模糊匹配多个字段
    QSqlQuery query(Database::instance().database());
    query.prepare(QStringLiteral(
        "SELECT ID FROM patient "
        "WHERE NAME LIKE :kw OR ID_CARD LIKE :kw OR MOBILEPHONE LIKE :kw OR ID LIKE :kw "
        "ORDER BY ID"));
    query.bindValue(QStringLiteral(":kw"), QStringLiteral("%") + keyword + QStringLiteral("%"));
    if (!query.exec()) {
        if (errorString)
            *errorString = query.lastError().text();
        return ids;
    }
    while (query.next())
        ids << query.value(0).toString();
    return ids;
}

void PatientPage::applyFilterByIds(const QStringList &ids)
{
    if (ids.isEmpty()) {
        // 查询无结果：用恒假条件让视图变空，并给出提示
        m_model->setFilter(QStringLiteral("1 = 0"));
        m_model->select();
        return;
    }

    QStringList quoted;
    quoted.reserve(ids.size());
    for (const QString &id : ids) {
        QString escaped = id;
        escaped.replace(QLatin1Char('\''), QLatin1String("''"));
        quoted << QStringLiteral("'%1'").arg(escaped);
    }
    m_model->setFilter(QStringLiteral("ID IN (%1)").arg(quoted.join(QLatin1Char(','))));
    m_model->select();
}

void PatientPage::onSearch()
{
    const QString keyword = m_searchEdit->text().trimmed();
    if (keyword.isEmpty()) {
        m_model->setFilter(QString());
        m_model->select();
        updateCountLabel(tr("未输入查询条件，已显示全部记录"));
        return;
    }

    QString error;
    const QStringList ids = searchIds(keyword, &error);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, tr("查询失败"),
                             tr("执行查询时出错：%1").arg(error));
        return;
    }

    applyFilterByIds(ids);
    if (ids.isEmpty()) {
        updateCountLabel(tr("未找到与“%1”匹配的患者记录").arg(keyword));
        emit statusMessage(tr("查询无结果：%1").arg(keyword));
    } else {
        updateCountLabel(tr("查询条件：%1").arg(keyword));
        emit statusMessage(tr("查询到 %1 条记录").arg(ids.size()));
    }
}

void PatientPage::onReset()
{
    refresh();
}

bool PatientPage::idExists(const QString &id) const
{
    QSqlQuery query(Database::instance().database());
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM patient WHERE ID = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    if (!query.exec())
        return false;
    return query.next() && query.value(0).toInt() > 0;
}

void PatientPage::selectRowById(const QString &id)
{
    for (int row = 0; row < m_model->rowCount(); ++row) {
        if (m_model->record(row).value(ColId).toString() == id) {
            m_tableView->selectRow(row);
            m_tableView->scrollTo(m_model->index(row, 0));
            return;
        }
    }
}

void PatientPage::onAdd()
{
    PatientDialog dlg(this);
    dlg.setWindowTitle(tr("新增患者信息"));
    dlg.setRecord(QSqlRecord());   // 空记录 = 新增

    if (dlg.exec() != QDialog::Accepted)
        return;

    const QSqlRecord rec = dlg.record();
    const QString id = rec.value(ColId).toString();

    // 主键唯一性检查（数据库也有唯一约束，这里提前给出友好提示）
    if (idExists(id)) {
        QMessageBox::warning(this, tr("编号重复"),
                             tr("患者编号“%1”已存在，请更换后重试。").arg(id));
        return;
    }

    const int row = m_model->rowCount();
    m_model->insertRow(row);
    for (int col = 0; col <= ColAge; ++col)
        m_model->setData(m_model->index(row, col), rec.value(col));
    m_model->setData(m_model->index(row, ColCreated),
                     QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));

    if (!m_model->submitAll()) {
        const QString err = m_model->lastError().text();
        m_model->revertAll();
        QMessageBox::critical(this, tr("新增失败"),
                              tr("写数据库失败：%1").arg(err));
        return;
    }

    m_model->setFilter(QString());
    m_model->select();
    selectRowById(id);
    updateCountLabel(tr("已新增患者：%1").arg(rec.value(ColName).toString()));
    emit statusMessage(tr("新增成功"));
}

void PatientPage::onEdit()
{
    const QModelIndex current = m_tableView->currentIndex();
    if (!current.isValid()) {
        QMessageBox::information(this, tr("提示"), tr("请先在表格中选择要修改的患者记录。"));
        return;
    }
    const int row = current.row();

    PatientDialog dlg(this);
    dlg.setWindowTitle(tr("编辑患者信息"));
    dlg.setRecord(m_model->record(row));
    dlg.setIdReadOnly(true);

    if (dlg.exec() != QDialog::Accepted)
        return;

    const QSqlRecord rec = dlg.record();
    for (int col = 0; col <= ColAge; ++col)
        m_model->setData(m_model->index(row, col), rec.value(col));

    if (!m_model->submitAll()) {
        const QString err = m_model->lastError().text();
        m_model->revertAll();
        QMessageBox::critical(this, tr("修改失败"),
                              tr("写数据库失败：%1").arg(err));
        return;
    }

    m_model->select();               // 提交后重新查询，保证视图与数据库一致
    selectRowById(rec.value(ColId).toString());
    updateCountLabel(tr("已修改患者：%1").arg(rec.value(ColName).toString()));
    emit statusMessage(tr("修改已保存"));
}

QString PatientPage::deleteConfirmText(const QString &name, const QString &id)
{
    return tr("确定要删除患者“%1”（编号 %2）的记录吗？\n删除后不可恢复。").arg(name, id);
}

void PatientPage::onDelete()
{
    const QModelIndex current = m_tableView->currentIndex();
    if (!current.isValid()) {
        QMessageBox::information(this, tr("提示"), tr("请先在表格中选择要删除的患者记录。"));
        return;
    }
    const int row = current.row();
    const QString id   = m_model->record(row).value(ColId).toString();
    const QString name = m_model->record(row).value(ColName).toString();

    const auto answer = QMessageBox::question(
        this, tr("删除确认"),
        deleteConfirmText(name, id),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    m_model->removeRow(row);
    if (!m_model->submitAll()) {
        const QString err = m_model->lastError().text();
        m_model->revertAll();
        QMessageBox::critical(this, tr("删除失败"),
                              tr("删除记录时出错：%1").arg(err));
        return;
    }

    if (!m_model->select())           // 重新查询，保证界面与数据库一致
        return;
    updateCountLabel(tr("已删除患者：%1").arg(name));
    emit statusMessage(tr("删除成功"));
}

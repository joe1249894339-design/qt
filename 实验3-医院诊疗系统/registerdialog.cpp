#include "registerdialog.h"
#include "database.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QStyle>
#include <QUuid>
#include <QVariant>

RegisterDialog::RegisterDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUi();
}

void RegisterDialog::setupUi()
{
    setWindowTitle(tr("用户注册"));
    setFixedSize(400, 340);

    auto *title = new QLabel(tr("新用户注册"), this);
    title->setObjectName(QStringLiteral("loginTitle"));
    title->setAlignment(Qt::AlignCenter);

    m_fullNameEdit = new QLineEdit(this);
    m_fullNameEdit->setPlaceholderText(tr("请输入真实姓名"));
    m_userEdit = new QLineEdit(this);
    m_userEdit->setPlaceholderText(tr("登录时使用的账号"));
    m_pwdEdit = new QLineEdit(this);
    m_pwdEdit->setEchoMode(QLineEdit::Password);
    m_pwd2Edit = new QLineEdit(this);
    m_pwd2Edit->setEchoMode(QLineEdit::Password);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(12);
    form->addRow(tr("姓    名："), m_fullNameEdit);
    form->addRow(tr("用户名："), m_userEdit);
    form->addRow(tr("密    码："), m_pwdEdit);
    form->addRow(tr("确认密码："), m_pwd2Edit);

    m_msgLabel = new QLabel(this);
    m_msgLabel->setObjectName(QStringLiteral("msgLabel"));
    m_msgLabel->setAlignment(Qt::AlignCenter);
    m_msgLabel->setMinimumHeight(20);

    auto *saveBtn = new QPushButton(tr("保存"), this);
    saveBtn->setObjectName(QStringLiteral("primaryButton"));
    auto *cancelBtn = new QPushButton(tr("取消"), this);

    auto *btnLayout = new QHBoxLayout;
    btnLayout->addStretch();
    btnLayout->addWidget(saveBtn);
    btnLayout->addWidget(cancelBtn);
    btnLayout->addStretch();

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(34, 20, 34, 20);
    mainLayout->addWidget(title);
    mainLayout->addSpacing(14);
    mainLayout->addLayout(form);
    mainLayout->addWidget(m_msgLabel);
    mainLayout->addLayout(btnLayout);

    connect(saveBtn, &QPushButton::clicked, this, &RegisterDialog::onSaveClicked);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void RegisterDialog::showMessage(const QString &text, bool isError)
{
    m_msgLabel->setText(text);
    m_msgLabel->setProperty("state", isError ? "error" : "ok");
    m_msgLabel->style()->unpolish(m_msgLabel);
    m_msgLabel->style()->polish(m_msgLabel);
}

bool RegisterDialog::userNameExists(const QString &userName)
{
    QSqlQuery query(Database::instance().database());
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM `user` WHERE USERNAME = :u"));
    query.bindValue(QStringLiteral(":u"), userName);
    if (!query.exec())
        return false;
    return query.next() && query.value(0).toInt() > 0;
}

void RegisterDialog::onSaveClicked()
{
    const QString fullName = m_fullNameEdit->text().trimmed();
    const QString userName = m_userEdit->text().trimmed();
    const QString pwd      = m_pwdEdit->text();
    const QString pwd2     = m_pwd2Edit->text();

    if (fullName.isEmpty() || userName.isEmpty() || pwd.isEmpty()) {
        showMessage(tr("姓名、用户名、密码均为必填项"), true);
        return;
    }
    if (userName.length() < 3) {
        showMessage(tr("用户名至少 3 个字符"), true);
        return;
    }
    if (pwd.length() < 6) {
        showMessage(tr("密码至少 6 位"), true);
        return;
    }
    if (pwd != pwd2) {
        showMessage(tr("两次输入的密码不一致"), true);
        return;
    }
    if (userNameExists(userName)) {
        showMessage(tr("用户名“%1”已被占用").arg(userName), true);
        return;
    }

    QSqlQuery query(Database::instance().database());
    query.prepare(QStringLiteral(
        "INSERT INTO `user` (ID, FULLNAME, USERNAME, PASSWORD) "
        "VALUES (:id, :fullname, :username, :pwd)"));
    query.bindValue(QStringLiteral(":id"), QStringLiteral("U") +
                    QUuid::createUuid().toString(QUuid::Id128).left(10).toUpper());
    query.bindValue(QStringLiteral(":fullname"), fullName);
    query.bindValue(QStringLiteral(":username"), userName);
    query.bindValue(QStringLiteral(":pwd"),      pwd);

    if (!query.exec()) {
        showMessage(tr("注册失败：%1").arg(query.lastError().text()), true);
        return;
    }

    QMessageBox::information(this, tr("注册成功"),
                             tr("用户“%1”注册成功，请使用该账号登录。").arg(userName));
    accept();
}

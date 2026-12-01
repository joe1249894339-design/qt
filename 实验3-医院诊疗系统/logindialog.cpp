#include "logindialog.h"
#include "registerdialog.h"
#include "database.h"
#include "appinfo.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QStyle>
#include <QVariant>

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUi();
}

void LoginDialog::setupUi()
{
    setWindowTitle(tr("登录 - 医院诊疗系统"));
    setObjectName(QStringLiteral("loginDialog"));
    setFixedSize(460, 400);

    auto *title = new QLabel(tr("医院诊疗信息管理系统"), this);
    title->setObjectName(QStringLiteral("loginTitle"));
    title->setAlignment(Qt::AlignCenter);

    auto *subtitle = new QLabel(tr("欢迎使用诊疗测试系统"), this);
    subtitle->setObjectName(QStringLiteral("loginSubtitle"));
    subtitle->setAlignment(Qt::AlignCenter);

    m_userEdit = new QLineEdit(this);
    m_userEdit->setPlaceholderText(tr("请输入用户名"));
    m_userEdit->setText(QStringLiteral("admin"));

    m_pwdEdit = new QLineEdit(this);
    m_pwdEdit->setPlaceholderText(tr("请输入密码"));
    m_pwdEdit->setEchoMode(QLineEdit::Password);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(14);
    form->addRow(tr("用户名："), m_userEdit);
    form->addRow(tr("密  码："), m_pwdEdit);

    m_msgLabel = new QLabel(this);
    m_msgLabel->setObjectName(QStringLiteral("msgLabel"));
    m_msgLabel->setAlignment(Qt::AlignCenter);
    m_msgLabel->setMinimumHeight(22);

    auto *registerBtn = new QPushButton(tr("注册"), this);
    m_loginBtn = new QPushButton(tr("登录"), this);
    m_loginBtn->setObjectName(QStringLiteral("primaryButton"));
    m_loginBtn->setDefault(true);

    auto *btnLayout = new QHBoxLayout;
    btnLayout->setSpacing(18);
    btnLayout->addStretch();
    btnLayout->addWidget(registerBtn);
    btnLayout->addWidget(m_loginBtn);
    btnLayout->addStretch();

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(48, 34, 48, 26);
    mainLayout->addWidget(title);
    mainLayout->addSpacing(6);
    mainLayout->addWidget(subtitle);
    mainLayout->addSpacing(26);
    mainLayout->addLayout(form);
    mainLayout->addWidget(m_msgLabel);
    mainLayout->addSpacing(8);
    mainLayout->addLayout(btnLayout);
    mainLayout->addStretch();

    connect(m_loginBtn, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);
    connect(registerBtn, &QPushButton::clicked, this, &LoginDialog::onRegisterClicked);
    connect(m_pwdEdit, &QLineEdit::returnPressed, this, &LoginDialog::onLoginClicked);
}

void LoginDialog::setCredential(const QString &userName, const QString &password)
{
    m_userEdit->setText(userName);
    m_pwdEdit->setText(password);
}

void LoginDialog::showMessage(const QString &text, bool isError)
{
    m_msgLabel->setText(text);
    m_msgLabel->setProperty("state", isError ? "error" : "ok");
    // 属性变化后重新应用样式表
    m_msgLabel->style()->unpolish(m_msgLabel);
    m_msgLabel->style()->polish(m_msgLabel);
}

void LoginDialog::onLoginClicked()
{
    const QString userName = m_userEdit->text().trimmed();
    const QString password = m_pwdEdit->text();

    // 1. 前端完整性检查
    if (userName.isEmpty()) {
        showMessage(tr("用户名不能为空"), true);
        m_userEdit->setFocus();
        return;
    }
    if (password.isEmpty()) {
        showMessage(tr("密码不能为空"), true);
        m_pwdEdit->setFocus();
        return;
    }
    if (!Database::instance().isOpen()) {
        showMessage(tr("数据库连接不可用，请检查数据库服务"), true);
        return;
    }

    // 2. 预处理语句查询，避免 SQL 注入
    QSqlQuery query(Database::instance().database());
    query.prepare(QStringLiteral(
        "SELECT FULLNAME FROM `user` WHERE USERNAME = :user AND PASSWORD = :pwd"));
    query.bindValue(QStringLiteral(":user"), userName);
    query.bindValue(QStringLiteral(":pwd"),  password);
    if (!query.exec()) {
        showMessage(tr("查询失败：%1").arg(query.lastError().text()), true);
        return;
    }

    // 3. 区分三种结果：登录成功 / 账号不存在 / 密码错误
    if (query.next()) {
        m_fullName = query.value(0).toString();
        m_userName = userName;
        accept();
        return;
    }

    QSqlQuery check(Database::instance().database());
    check.prepare(QStringLiteral("SELECT COUNT(*) FROM `user` WHERE USERNAME = :user"));
    check.bindValue(QStringLiteral(":user"), userName);
    check.exec();
    const int count = check.next() ? check.value(0).toInt() : 0;

    if (count == 0)
        showMessage(tr("用户名“%1”不存在，请先注册").arg(userName), true);
    else
        showMessage(tr("密码错误，请重新输入"), true);

    m_pwdEdit->clear();
    m_pwdEdit->setFocus();
}

void LoginDialog::onRegisterClicked()
{
    RegisterDialog dlg(this);
    dlg.exec();
}

#include "mainwindow.h"
#include "welcomepage.h"
#include "patientpage.h"
#include "database.h"
#include "appinfo.h"

#include <QStackedWidget>
#include <QToolBar>
#include <QStatusBar>
#include <QLabel>
#include <QAction>
#include <QWidget>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QSizePolicy>
#include <QStyle>
#include <QTimer>

namespace {
/// 生成一个可伸缩的空白控件，用来把标题挤到工具栏中间
QWidget *createSpacer(QWidget *parent)
{
    auto *spacer = new QWidget(parent);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    return spacer;
}
}

MainWindow::MainWindow(const QString &userName, const QString &fullName, QWidget *parent)
    : QMainWindow(parent)
    , m_userName(userName)
    , m_fullName(fullName)
{
    setupUi();
    switchPage(PageWelcome);
}

void MainWindow::setupUi()
{
    setWindowTitle(tr("医院诊疗信息管理系统"));
    resize(960, 640);
    setMinimumSize(820, 540);

    // ---------------- 工具栏（代码方式定制） ----------------
    auto *toolBar = addToolBar(tr("导航栏"));
    toolBar->setMovable(false);
    toolBar->setFloatable(false);
    toolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);
    toolBar->setObjectName(QStringLiteral("mainToolBar"));

    m_backAction = toolBar->addAction(tr("← 返回"));
    m_backAction->setEnabled(false);

    toolBar->addWidget(createSpacer(toolBar));

    m_titleLabel = new QLabel(tr("欢迎"), toolBar);
    m_titleLabel->setObjectName(QStringLiteral("toolBarTitle"));
    m_titleLabel->setAlignment(Qt::AlignCenter);
    toolBar->addWidget(m_titleLabel);

    toolBar->addWidget(createSpacer(toolBar));

    auto *userLabel = new QLabel(tr("当前用户：%1（%2）").arg(m_fullName, m_userName), toolBar);
    userLabel->setObjectName(QStringLiteral("userLabel"));
    toolBar->addWidget(userLabel);

    auto *logoutAction = toolBar->addAction(tr("退出登录"));
    connect(logoutAction, &QAction::triggered, this, &MainWindow::onLogoutClicked);
    connect(m_backAction, &QAction::triggered, this, &MainWindow::onBackClicked);

    // ---------------- 页面容器 ----------------
    m_stack = new QStackedWidget(this);
    m_welcomePage = new WelcomePage(this);
    m_patientPage = new PatientPage(this);
    m_stack->addWidget(m_welcomePage);   // PageWelcome = 0
    m_stack->addWidget(m_patientPage);   // PagePatient = 1
    setCentralWidget(m_stack);

    connect(m_welcomePage, &WelcomePage::patientModuleRequested, this, [this] {
        switchPage(PagePatient);
    });
    connect(m_patientPage, &PatientPage::statusMessage, this, &MainWindow::showStatusMessage);

    // ---------------- 状态栏 ----------------
    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    // 实验要求：界面上显示开发者学号与姓名（常驻，不会被操作提示覆盖）
    m_statusLabel->setText(tr("学号：%1    姓名：%2")
                           .arg(QStringLiteral(STUDENT_ID), QStringLiteral(STUDENT_NAME)));

    m_hintLabel = new QLabel(this);
    m_hintLabel->setObjectName(QStringLiteral("hintLabel"));

    m_dbLabel = new QLabel(this);
    m_dbLabel->setObjectName(QStringLiteral("dbLabel"));
    m_dbLabel->setText(Database::instance().isOpen()
                           ? tr("数据库：已连接")
                           : tr("数据库：未连接"));

    statusBar()->addPermanentWidget(m_statusLabel, 1);
    statusBar()->addPermanentWidget(m_hintLabel);
    statusBar()->addPermanentWidget(m_dbLabel);
}

void MainWindow::switchPage(int index)
{
    m_stack->setCurrentIndex(index);
    if (index == PageWelcome) {
        m_titleLabel->setText(tr("欢迎"));
        m_backAction->setEnabled(false);
        setWindowTitle(tr("医院诊疗信息管理系统"));
    } else if (index == PagePatient) {
        m_titleLabel->setText(tr("患者管理"));
        m_backAction->setEnabled(true);
        setWindowTitle(tr("患者管理 - 医院诊疗信息管理系统"));
        m_patientPage->refresh();
    }
}

void MainWindow::showPatientPage()
{
    switchPage(PagePatient);
}

void MainWindow::onBackClicked()
{
    switchPage(PageWelcome);
}

void MainWindow::onLogoutClicked()
{
    const auto answer = QMessageBox::question(
        this, tr("退出登录"), tr("确定要退出当前账号吗？"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer == QMessageBox::Yes)
        close();
}

void MainWindow::showStatusMessage(const QString &text)
{
    m_hintLabel->setText(text);
    QTimer::singleShot(4000, this, [this] { m_hintLabel->clear(); });
}

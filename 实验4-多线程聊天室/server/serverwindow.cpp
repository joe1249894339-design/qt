#include "serverwindow.h"

#include "chatserver.h"

#include <QCloseEvent>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QStyle>
#include <QTableWidget>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

namespace {

QLabel *makeSectionTitle(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("sectionTitle"));
    return label;
}

QFrame *makeCard(QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName(QStringLiteral("card"));
    return card;
}

} // namespace

ServerWindow::ServerWindow(QWidget *parent)
    : QWidget(parent)
    , m_server(new ChatServer(this))
{
    setWindowTitle(QStringLiteral("Qt 多线程聊天室 · 服务端"));
    resize(1040, 700);
    buildUi();

    connect(m_server, &ChatServer::stateChanged, this, &ServerWindow::onStateChanged);
    connect(m_server, &ChatServer::logLine, this, &ServerWindow::onLogLine);
    connect(m_server, &ChatServer::usersChanged, this, &ServerWindow::refreshUsers);
    connect(m_server, &ChatServer::logFileOpened, this, [this](const QString &path) {
        m_logPathLabel->setText(QStringLiteral("日志文件：%1").arg(QDir::toNativeSeparators(path)));
    });

    // 消息计数、在线时长每秒刷新一次，避免每来一条消息就重建表格
    auto *timer = new QTimer(this);
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, this, [this] { refreshUsers(m_server->onlineUsers()); });
    timer->start();

    onStateChanged(false, QStringLiteral("未启动"));
    appendLogHtml(QStringLiteral("INFO"),
                  QStringLiteral("服务器界面已就绪，默认监听端口 %1").arg(m_portBox->value()));
}

void ServerWindow::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(12);

    // ---------- 顶部：标题 + 控制区 ----------
    QFrame *header = makeCard(this);
    auto *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(18, 14, 18, 14);
    headerLayout->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("Qt 多线程聊天室 · 服务端"), header);
    title->setObjectName(QStringLiteral("titleLabel"));
    auto *subtitle = new QLabel(
        QStringLiteral("QTcpServer 接收连接 · QThreadPool 分配会话线程 · JSON 组帧 · QSemaphore 限制并发写"),
        header);
    subtitle->setObjectName(QStringLiteral("subtitleLabel"));
    headerLayout->addWidget(title);
    headerLayout->addWidget(subtitle);

    auto *controls = new QHBoxLayout;
    controls->setSpacing(10);

    controls->addWidget(new QLabel(QStringLiteral("监听端口"), header));
    m_portBox = new QSpinBox(header);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(8899);
    m_portBox->setFixedWidth(96);
    controls->addWidget(m_portBox);

    controls->addSpacing(8);
    controls->addWidget(new QLabel(QStringLiteral("线程池上限"), header));
    m_threadBox = new QSpinBox(header);
    m_threadBox->setRange(2, 64);
    m_threadBox->setValue(16);
    m_threadBox->setFixedWidth(80);
    controls->addWidget(m_threadBox);

    controls->addSpacing(8);
    m_toggleButton = new QPushButton(QStringLiteral("启动服务器"), header);
    m_toggleButton->setObjectName(QStringLiteral("primaryButton"));
    m_toggleButton->setMinimumWidth(120);
    connect(m_toggleButton, &QPushButton::clicked, this, &ServerWindow::toggleServer);
    controls->addWidget(m_toggleButton);

    controls->addStretch(1);

    m_stateLabel = new QLabel(header);
    m_stateLabel->setObjectName(QStringLiteral("statePill"));
    m_stateLabel->setAlignment(Qt::AlignCenter);
    controls->addWidget(m_stateLabel);

    m_countLabel = new QLabel(header);
    m_countLabel->setObjectName(QStringLiteral("countLabel"));
    controls->addWidget(m_countLabel);

    headerLayout->addLayout(controls);
    root->addWidget(header);

    // ---------- 中部：用户表 + 日志 ----------
    auto *splitter = new QSplitter(Qt::Horizontal, this);

    QFrame *userCard = makeCard(splitter);
    auto *userLayout = new QVBoxLayout(userCard);
    userLayout->setContentsMargins(16, 12, 16, 14);
    userLayout->setSpacing(8);
    userLayout->addWidget(makeSectionTitle(QStringLiteral("在线用户"), userCard));

    m_userTable = new QTableWidget(0, 4, userCard);
    m_userTable->setHorizontalHeaderLabels(
        {QStringLiteral("用户"), QStringLiteral("地址"), QStringLiteral("接入时间"), QStringLiteral("消息数")});
    m_userTable->verticalHeader()->setVisible(false);
    m_userTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_userTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_userTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_userTable->setShowGrid(false);
    m_userTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_userTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_userTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_userTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    userLayout->addWidget(m_userTable, 1);

    m_threadLabel = new QLabel(userCard);
    m_threadLabel->setObjectName(QStringLiteral("hintLabel"));
    userLayout->addWidget(m_threadLabel);

    QFrame *logCard = makeCard(splitter);
    auto *logLayout = new QVBoxLayout(logCard);
    logLayout->setContentsMargins(16, 12, 16, 14);
    logLayout->setSpacing(8);

    auto *logHeader = new QHBoxLayout;
    logHeader->addWidget(makeSectionTitle(QStringLiteral("服务器日志"), logCard));
    logHeader->addStretch(1);
    auto *clearButton = new QPushButton(QStringLiteral("清空显示"), logCard);
    clearButton->setObjectName(QStringLiteral("ghostButton"));
    connect(clearButton, &QPushButton::clicked, this, [this] { m_logView->clear(); });
    logHeader->addWidget(clearButton);
    auto *openButton = new QPushButton(QStringLiteral("日志目录"), logCard);
    openButton->setObjectName(QStringLiteral("ghostButton"));
    connect(openButton, &QPushButton::clicked, this, &ServerWindow::openLogFolder);
    logHeader->addWidget(openButton);
    logLayout->addLayout(logHeader);

    m_logView = new QPlainTextEdit(logCard);
    m_logView->setReadOnly(true);
    m_logView->setObjectName(QStringLiteral("logView"));
    logLayout->addWidget(m_logView, 1);

    m_logPathLabel = new QLabel(logCard);
    m_logPathLabel->setObjectName(QStringLiteral("hintLabel"));
    m_logPathLabel->setText(QStringLiteral("日志文件：启动服务器后生成于 logs 目录"));
    logLayout->addWidget(m_logPathLabel);

    splitter->addWidget(userCard);
    splitter->addWidget(logCard);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes({420, 600});
    root->addWidget(splitter, 1);
}

void ServerWindow::startListening(quint16 port, int maxThreads)
{
    m_portBox->setValue(port);
    m_threadBox->setValue(maxThreads);
    if (!m_server->isListening())
        toggleServer();
}

void ServerWindow::toggleServer()
{
    if (m_server->isListening()) {
        m_toggleButton->setEnabled(false);
        m_toggleButton->setText(QStringLiteral("正在停止…"));
        m_server->stop();
        m_toggleButton->setEnabled(true);
        return;
    }

    const quint16 port = quint16(m_portBox->value());
    const int threads = m_threadBox->value();
    if (!m_server->start(port, threads)) {
        QMessageBox::warning(this, QStringLiteral("启动失败"),
                             QStringLiteral("端口 %1 无法监听，可能已被占用。").arg(port));
    }
}

void ServerWindow::onStateChanged(bool listening, const QString &info)
{
    m_stateLabel->setText(listening ? QStringLiteral("● %1").arg(info)
                                    : QStringLiteral("● %1").arg(info));
    m_stateLabel->setProperty("state", listening ? "on" : "off");
    m_stateLabel->style()->unpolish(m_stateLabel);
    m_stateLabel->style()->polish(m_stateLabel);

    m_toggleButton->setText(listening ? QStringLiteral("停止服务器") : QStringLiteral("启动服务器"));
    m_portBox->setEnabled(!listening);
    m_threadBox->setEnabled(!listening);
    m_threadLabel->setText(
        QStringLiteral("线程池：最大并发会话 %1 个；每个会话由线程池线程独立收发数据")
            .arg(m_server->maxThreads()));
    refreshUsers(m_server->onlineUsers());
}

void ServerWindow::onLogLine(const QString &level, const QString &line)
{
    appendLogHtml(level, line);
}

void ServerWindow::appendLogHtml(const QString &level, const QString &line)
{
    QString color = QStringLiteral("#3d4450");
    if (level == QLatin1String("WARN"))
        color = QStringLiteral("#b26a00");
    else if (level == QLatin1String("ERROR"))
        color = QStringLiteral("#c0392b");

    QString escaped = line.toHtmlEscaped();
    m_logView->appendHtml(QStringLiteral("<span style=\"color:%1\">%2</span>").arg(color, escaped));
}

void ServerWindow::refreshUsers(const QStringList &users)
{
    const QVector<ChatServer::UserInfo> infos = m_server->userInfos();
    m_userTable->setRowCount(infos.size());
    for (int row = 0; row < infos.size(); ++row) {
        const ChatServer::UserInfo &info = infos.at(row);
        m_userTable->setItem(row, 0, new QTableWidgetItem(info.name));
        m_userTable->setItem(row, 1, new QTableWidgetItem(info.peer));
        m_userTable->setItem(row, 2,
                             new QTableWidgetItem(info.connectedAt.toString(QStringLiteral("hh:mm:ss"))));
        auto *countItem = new QTableWidgetItem(QString::number(info.messages));
        countItem->setTextAlignment(Qt::AlignCenter);
        m_userTable->setItem(row, 3, countItem);
    }
    m_countLabel->setText(QStringLiteral("在线 %1 人").arg(users.size()));
}

void ServerWindow::openLogFolder()
{
    const QString path = m_server->logFilePath();
    const QString folder = path.isEmpty() ? QCoreApplication::applicationDirPath() + QStringLiteral("/logs")
                                          : QFileInfo(path).absolutePath();
    QDir().mkpath(folder);
    QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
}

void ServerWindow::closeEvent(QCloseEvent *event)
{
    if (m_server->isListening()) {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("退出"),
            QStringLiteral("服务器仍在监听，退出将断开所有在线用户，确定退出吗？"));
        if (answer != QMessageBox::Yes) {
            event->ignore();
            return;
        }
        m_server->stop();
    }
    event->accept();
}

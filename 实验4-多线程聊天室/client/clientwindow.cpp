#include "clientwindow.h"

#include "chatclient.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QScrollBar>
#include <QStyle>
#include <QTextBrowser>
#include <QTimer>
#include <QVBoxLayout>

namespace {

QFrame *makeCard(QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName(QStringLiteral("card"));
    return card;
}

QLabel *makeSectionTitle(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("sectionTitle"));
    return label;
}

} // namespace

ClientWindow::ClientWindow(QWidget *parent)
    : QWidget(parent)
    , m_client(new ChatClient(this))
{
    setWindowTitle(QStringLiteral("Qt 多线程聊天室 · 客户端"));
    resize(980, 660);
    buildUi();

    connect(m_client, &ChatClient::loginSucceeded, this, &ClientWindow::onLoginSucceeded);
    connect(m_client, &ChatClient::loginFailed, this, &ClientWindow::onLoginFailed);
    connect(m_client, &ChatClient::connectionFailed, this, &ClientWindow::onConnectionFailed);
    connect(m_client, &ChatClient::disconnected, this, &ClientWindow::onDisconnected);
    connect(m_client, &ChatClient::userListChanged, this, &ClientWindow::onUserListChanged);
    connect(m_client, &ChatClient::chatMessage, this, &ClientWindow::onChatMessage);
    connect(m_client, &ChatClient::privateMessage, this, &ClientWindow::onPrivateMessage);
    connect(m_client, &ChatClient::systemMessage, this, &ClientWindow::onSystemMessage);
    connect(m_client, &ChatClient::logMessage, this, [this](const QString &level, const QString &text) {
        if (level == QLatin1String("ERROR") || level == QLatin1String("WARN"))
            setBanner(text, QStringLiteral("error"));
    });

    setConnectedUi(false);
}

void ClientWindow::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(12);

    // ---------- 顶部：连接栏 ----------
    QFrame *header = makeCard(this);
    auto *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(18, 14, 18, 14);
    headerLayout->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("Qt 多线程聊天室 · 客户端"), header);
    title->setObjectName(QStringLiteral("titleLabel"));
    auto *subtitle = new QLabel(
        QStringLiteral("QTcpSocket 异步收发 · JSON 分帧解析 · 广播与私聊 · 断线提示"),
        header);
    subtitle->setObjectName(QStringLiteral("subtitleLabel"));
    headerLayout->addWidget(title);
    headerLayout->addWidget(subtitle);

    auto *row = new QHBoxLayout;
    row->setSpacing(10);

    row->addWidget(new QLabel(QStringLiteral("昵称"), header));
    m_nameEdit = new QLineEdit(header);
    m_nameEdit->setPlaceholderText(QStringLiteral("如 alice"));
    m_nameEdit->setMaxLength(16);
    m_nameEdit->setFixedWidth(130);
    row->addWidget(m_nameEdit);

    row->addWidget(new QLabel(QStringLiteral("服务器"), header));
    m_hostEdit = new QLineEdit(header);
    m_hostEdit->setText(QStringLiteral("127.0.0.1"));
    m_hostEdit->setFixedWidth(140);
    row->addWidget(m_hostEdit);

    row->addWidget(new QLabel(QStringLiteral("端口"), header));
    m_portBox = new QSpinBox(header);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(8899);
    m_portBox->setFixedWidth(90);
    row->addWidget(m_portBox);

    m_toggleButton = new QPushButton(QStringLiteral("连接"), header);
    m_toggleButton->setObjectName(QStringLiteral("primaryButton"));
    m_toggleButton->setMinimumWidth(110);
    connect(m_toggleButton, &QPushButton::clicked, this, &ClientWindow::toggleConnection);
    row->addWidget(m_toggleButton);
    row->addStretch(1);

    headerLayout->addLayout(row);

    m_banner = new QLabel(header);
    m_banner->setObjectName(QStringLiteral("banner"));
    m_banner->setWordWrap(true);
    m_banner->hide();
    headerLayout->addWidget(m_banner);

    root->addWidget(header);

    // ---------- 中部：用户列表 + 聊天区 ----------
    auto *splitter = new QSplitter(Qt::Horizontal, this);

    QFrame *userCard = makeCard(splitter);
    auto *userLayout = new QVBoxLayout(userCard);
    userLayout->setContentsMargins(16, 12, 14, 14);
    userLayout->setSpacing(8);
    userLayout->addWidget(makeSectionTitle(QStringLiteral("在线用户"), userCard));

    m_userList = new QListWidget(userCard);
    m_userList->setObjectName(QStringLiteral("userList"));
    connect(m_userList, &QListWidget::itemSelectionChanged, this,
            &ClientWindow::onSelectionChanged);
    userLayout->addWidget(m_userList, 1);

    m_hintLabel = new QLabel(QStringLiteral("双击（或选中）用户即可私聊"), userCard);
    m_hintLabel->setObjectName(QStringLiteral("hintLabel"));
    m_hintLabel->setWordWrap(true);
    userLayout->addWidget(m_hintLabel);

    QFrame *chatCard = makeCard(splitter);
    auto *chatLayout = new QVBoxLayout(chatCard);
    chatLayout->setContentsMargins(16, 12, 16, 14);
    chatLayout->setSpacing(8);

    auto *chatHeader = new QHBoxLayout;
    chatHeader->addWidget(makeSectionTitle(QStringLiteral("聊天记录"), chatCard));
    chatHeader->addStretch(1);
    m_privateChip = new QLabel(chatCard);
    m_privateChip->setObjectName(QStringLiteral("privateChip"));
    m_privateChip->hide();
    chatHeader->addWidget(m_privateChip);
    chatLayout->addLayout(chatHeader);

    m_chatView = new QTextBrowser(chatCard);
    m_chatView->setOpenLinks(false);
    m_chatView->setObjectName(QStringLiteral("chatView"));
    chatLayout->addWidget(m_chatView, 1);

    auto *inputRow = new QHBoxLayout;
    inputRow->setSpacing(8);
    m_input = new QLineEdit(chatCard);
    m_input->setPlaceholderText(QStringLiteral("输入消息，回车发送"));
    connect(m_input, &QLineEdit::returnPressed, this, &ClientWindow::sendMessage);
    inputRow->addWidget(m_input, 1);

    m_sendButton = new QPushButton(QStringLiteral("发送"), chatCard);
    m_sendButton->setObjectName(QStringLiteral("primaryButton"));
    m_sendButton->setMinimumWidth(90);
    connect(m_sendButton, &QPushButton::clicked, this, &ClientWindow::sendMessage);
    inputRow->addWidget(m_sendButton);
    chatLayout->addLayout(inputRow);

    splitter->addWidget(userCard);
    splitter->addWidget(chatCard);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes({250, 700});
    root->addWidget(splitter, 1);
}

void ClientWindow::autoConnect(const QString &host, quint16 port, const QString &name)
{
    m_hostEdit->setText(host);
    m_portBox->setValue(port);
    m_nameEdit->setText(name);
    toggleConnection();
}

void ClientWindow::queueAutoSend(const QStringList &messages)
{
    m_autoMessages = messages;
}

void ClientWindow::toggleConnection()
{
    if (m_loggedIn || m_client->isConnected()) {
        m_client->disconnectFromServer();
        return;
    }

    const QString name = m_nameEdit->text().trimmed();
    if (name.isEmpty()) {
        setBanner(QStringLiteral("请先填写昵称"), QStringLiteral("error"));
        m_nameEdit->setFocus();
        return;
    }

    hideBanner();
    m_client->connectToServer(m_hostEdit->text().trimmed(), quint16(m_portBox->value()), name);
    m_toggleButton->setText(QStringLiteral("连接中…"));
}

void ClientWindow::onLoginSucceeded(const QString &name)
{
    m_loggedIn = true;
    setWindowTitle(QStringLiteral("Qt 多线程聊天室 · 客户端 - %1").arg(name));
    setConnectedUi(true);
    setBanner(QStringLiteral("已以“%1”身份登录，服务器 %2").arg(name, m_client->serverAddress()),
              QStringLiteral("info"));
    if (!m_autoMessages.isEmpty()) {
        QTimer::singleShot(600, this, &ClientWindow::sendNextAutoMessage);
    }
}

void ClientWindow::onLoginFailed(const QString &reason)
{
    m_loggedIn = false;
    setConnectedUi(false);
    setBanner(QStringLiteral("登录失败：%1").arg(reason), QStringLiteral("error"));
}

void ClientWindow::onConnectionFailed(const QString &reason)
{
    m_loggedIn = false;
    setConnectedUi(false);
    m_hintLabel->setText(QStringLiteral("未连接"));
    setBanner(reason, QStringLiteral("error"));
}

void ClientWindow::onDisconnected(const QString &reason)
{
    m_loggedIn = false;
    setConnectedUi(false);
    m_userList->clear();
    m_privateTarget.clear();
    m_privateChip->hide();
    m_hintLabel->setText(QStringLiteral("未连接"));
    setBanner(QStringLiteral("%1，可重新点击“连接”").arg(reason), QStringLiteral("error"));
}

void ClientWindow::onUserListChanged(const QStringList &users)
{
    const QString previous = m_privateTarget;

    m_userList->blockSignals(true);
    m_userList->clear();
    auto *allItem = new QListWidgetItem(QStringLiteral("【所有人】广播"), m_userList);
    allItem->setData(Qt::UserRole, QString());
    for (const QString &name : users) {
        auto *item = new QListWidgetItem(name, m_userList);
        item->setData(Qt::UserRole, name);
    }
    m_userList->setCurrentRow(0);
    m_userList->blockSignals(false);

    m_hintLabel->setText(QStringLiteral("当前在线 %1 人；选中某个用户即可私聊").arg(users.size()));

    // 私聊对象离线时自动退回广播，避免继续对着一个不存在的用户发消息
    if (!previous.isEmpty() && !users.contains(previous)) {
        m_privateTarget.clear();
        m_privateChip->hide();
        appendHtml(QStringLiteral("<div style='margin:6px 0;color:#b26a00'>对方已离线，已退出与“%1”的私聊</div>")
                       .arg(previous.toHtmlEscaped()));
    }
}

void ClientWindow::onSelectionChanged()
{
    const QListWidgetItem *item = m_userList->currentItem();
    if (!item)
        return;
    const QString name = item->data(Qt::UserRole).toString();

    if (name.isEmpty()) {
        m_privateTarget.clear();
        m_privateChip->hide();
        m_input->setPlaceholderText(QStringLiteral("输入消息，回车发送（广播给所有人）"));
        return;
    }
    if (name == m_client->userName()) {
        // 选中自己不算私聊对象
        m_privateTarget.clear();
        m_privateChip->hide();
        m_input->setPlaceholderText(QStringLiteral("输入消息，回车发送（广播给所有人）"));
        m_userList->setCurrentRow(0);
        return;
    }

    m_privateTarget = name;
    m_privateChip->setText(QStringLiteral("私聊 → %1").arg(name));
    m_privateChip->show();
    m_input->setPlaceholderText(QStringLiteral("正在私聊 %1，输入内容后回车").arg(name));
}

void ClientWindow::sendMessage()
{
    const QString text = m_input->text().trimmed();
    if (text.isEmpty())
        return;
    if (!m_loggedIn) {
        setBanner(QStringLiteral("尚未登录，无法发送消息"), QStringLiteral("error"));
        return;
    }

    if (m_privateTarget.isEmpty())
        m_client->sendChat(text);
    else
        m_client->sendPrivateMessage(m_privateTarget, text);
    m_input->clear();
    hideBanner();
}

void ClientWindow::onChatMessage(const QString &from, const QString &text, const QString &time)
{
    const bool self = (from == m_client->userName());
    const QString color = self ? QStringLiteral("#2f6bff") : colorForName(from);
    const QString name = self ? QStringLiteral("我") : from.toHtmlEscaped();
    appendHtml(QStringLiteral("<div style='margin:5px 0'><span style='color:#9aa3b2'>[%1]</span> "
                              "<b style='color:%2'>%3</b>：%4</div>")
                   .arg(time, color, name, text.toHtmlEscaped()));
}

void ClientWindow::onPrivateMessage(const QString &from, const QString &to, const QString &text,
                                    const QString &time)
{
    const bool outgoing = (from == m_client->userName());
    const QString head = outgoing
        ? QStringLiteral("我 → %1").arg(to.toHtmlEscaped())
        : QStringLiteral("%1 → 我").arg(from.toHtmlEscaped());

    appendHtml(QStringLiteral("<div style='margin:5px 0'><span style='color:#9aa3b2'>[%1]</span> "
                              "<span style='background:#fff4e5;color:#a8620a;padding:1px 6px;"
                              "border-radius:6px'>私聊</span> <b style='color:#a8620a'>%2</b>：%3</div>")
                   .arg(time, head, text.toHtmlEscaped()));
}

void ClientWindow::onSystemMessage(const QString &text, const QString &time)
{
    appendHtml(QStringLiteral("<div style='margin:5px 0;color:#8b94a4;font-style:italic'>"
                              "[%1] %2</div>")
                   .arg(time, text.toHtmlEscaped()));
}

void ClientWindow::sendNextAutoMessage()
{
    if (m_autoMessages.isEmpty() || !m_loggedIn)
        return;

    QString message = m_autoMessages.takeFirst();
    if (message.startsWith(QLatin1Char('@'))) {
        const int space = message.indexOf(QLatin1Char(' '));
        if (space > 1) {
            const QString target = message.mid(1, space - 1);
            m_client->sendPrivateMessage(target, message.mid(space + 1));
        }
    } else {
        m_client->sendChat(message);
    }

    if (!m_autoMessages.isEmpty())
        QTimer::singleShot(900, this, &ClientWindow::sendNextAutoMessage);
}

void ClientWindow::setBanner(const QString &text, const QString &level)
{
    m_banner->setText(text);
    m_banner->setProperty("level", level);
    m_banner->style()->unpolish(m_banner);
    m_banner->style()->polish(m_banner);
    m_banner->show();
}

void ClientWindow::hideBanner()
{
    m_banner->hide();
}

void ClientWindow::appendHtml(const QString &html)
{
    m_chatView->append(html);
    auto *bar = m_chatView->verticalScrollBar();
    bar->setValue(bar->maximum());
}

void ClientWindow::setConnectedUi(bool loggedIn)
{
    m_nameEdit->setEnabled(!loggedIn);
    m_hostEdit->setEnabled(!loggedIn);
    m_portBox->setEnabled(!loggedIn);
    m_toggleButton->setText(loggedIn ? QStringLiteral("断开") : QStringLiteral("连接"));
    m_input->setEnabled(loggedIn);
    m_sendButton->setEnabled(loggedIn);
    if (!loggedIn) {
        m_privateTarget.clear();
        m_privateChip->hide();
    }
}

QString ClientWindow::colorForName(const QString &name) const
{
    static const QStringList palette{QStringLiteral("#1e8e4e"), QStringLiteral("#8a4fd1"),
                                     QStringLiteral("#c0651c"), QStringLiteral("#0f7b8a"),
                                     QStringLiteral("#b03a6b"), QStringLiteral("#4a6fb3")};
    const uint hash = qHash(name) % uint(palette.size());
    return palette.at(int(hash));
}

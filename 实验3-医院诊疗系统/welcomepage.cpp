#include "welcomepage.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>

WelcomePage::WelcomePage(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void WelcomePage::setupUi()
{
    setObjectName(QStringLiteral("welcomePage"));

    auto *title = new QLabel(tr("欢迎使用医院诊疗信息管理系统"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    title->setAlignment(Qt::AlignCenter);

    auto *hint = new QLabel(tr("请选择需要进入的功能模块"), this);
    hint->setObjectName(QStringLiteral("pageHint"));
    hint->setAlignment(Qt::AlignCenter);

    // —— 功能模块卡片：患者管理 ——
    auto *card = new QPushButton(this);
    card->setObjectName(QStringLiteral("moduleCard"));
    card->setCursor(Qt::PointingHandCursor);
    card->setFixedSize(320, 160);
    card->setText(tr("患者管理\n\n查询 · 新增 · 修改 · 删除"));

    auto *cardLayout = new QHBoxLayout;
    cardLayout->addStretch();
    cardLayout->addWidget(card);
    cardLayout->addStretch();

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 34, 40, 34);
    mainLayout->addWidget(title);
    mainLayout->addSpacing(8);
    mainLayout->addWidget(hint);
    mainLayout->addStretch();
    mainLayout->addLayout(cardLayout);
    mainLayout->addStretch();

    connect(card, &QPushButton::clicked, this, &WelcomePage::patientModuleRequested);
}

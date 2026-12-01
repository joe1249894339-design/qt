#include "patientdialog.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QDateEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QDate>
#include <QRegularExpression>
#include <QSqlField>
#include <QVariant>
#include <QFocusEvent>
#include <QGridLayout>
#include <QVector>

namespace {

/**
 * @brief 改进版 QDateEdit
 *
 * 原生 QDateEdit 在“只改年份、不动月日”时，如果直接点窗口上的确定按钮，
 * 焦点离开该段并不会把年份输入提交（interpretText 未触发），
 * 结果就是必须再点一下月份/日期段才生效。
 *
 * 这里在失焦瞬间先把正在输入的内容解释成日期；若仍是无效日期
 * （例如把整个文本删掉后只输入了 2005），再按数字兜底补全为 2005-01-01。
 */
class CommitDateEdit : public QDateEdit
{
public:
    explicit CommitDateEdit(const QDate &date, QWidget *parent = nullptr)
        : QDateEdit(date, parent) {}

protected:
    void focusOutEvent(QFocusEvent *event) override
    {
        const QString raw = text();   // 失焦前用户实际输入的文本
        interpretText();              // 把正在输入的段提交为日期

        if (!date().isValid()) {
            QString digits;
            digits.reserve(8);
            for (const QChar &ch : raw)
                if (ch.isDigit())
                    digits.append(ch);

            if (digits.size() >= 4) {
                const int y  = digits.left(4).toInt();
                const int m  = digits.size() >= 6 ? digits.mid(4, 2).toInt() : 1;
                const int d  = digits.size() >= 8 ? digits.mid(6, 2).toInt() : 1;
                const QDate parsed(y, m, d);
                if (parsed.isValid())
                    setDate(parsed);
            }
        }

        QDateEdit::focusOutEvent(event);
    }
};

/**
 * @brief 自带“确定/取消”的月份日历对话框（一个月一页）
 *
 * 没有沿用 QCalendarWidget，原因有两个：
 * 1) 它的导航栏年份框敲完 2003 后不会真的跳转，点“确定”读到的还是旧日期；
 * 2) 它固定排 6 行 42 格，会把上个月末尾和下个月开头的日期填进来，看起来乱。
 * 这里自己排 7 列网格，只画本月日期：年份用微调框、月份用下拉框，
 * 一改就重排，“确定”取的就是当前显示的年月日。
 */
class DatePickerDialog : public QDialog
{
public:
    explicit DatePickerDialog(const QDate &current, QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(QObject::tr("选择出生日期"));

        const QDate init = current.isValid() ? current : QDate(2000, 1, 1);
        m_selDay = init.day();

        m_yearSpin = new QSpinBox(this);
        m_yearSpin->setRange(1900, QDate::currentDate().year());
        m_yearSpin->setSuffix(QObject::tr(" 年"));
        m_yearSpin->setValue(init.year());
        m_yearSpin->setFixedWidth(96);
        m_yearSpin->setAlignment(Qt::AlignCenter);

        m_monthBox = new QComboBox(this);
        for (int i = 1; i <= 12; ++i)
            m_monthBox->addItem(QObject::tr("%1 月").arg(i), i);
        m_monthBox->setCurrentIndex(init.month() - 1);
        m_monthBox->setFixedWidth(76);

        auto *titleBar = new QHBoxLayout;
        titleBar->setSpacing(8);
        titleBar->addWidget(m_yearSpin);
        titleBar->addWidget(m_monthBox);
        titleBar->addStretch();

        auto *dayArea = new QWidget(this);
        m_dayGrid = new QGridLayout(dayArea);
        m_dayGrid->setContentsMargins(0, 0, 0, 0);
        m_dayGrid->setHorizontalSpacing(4);
        m_dayGrid->setVerticalSpacing(4);

        auto *okBtn = new QPushButton(QObject::tr("确定"), this);
        okBtn->setDefault(true);
        okBtn->setMinimumWidth(86);
        auto *cancelBtn = new QPushButton(QObject::tr("取消"), this);
        cancelBtn->setMinimumWidth(86);

        auto *btnRow = new QHBoxLayout;
        btnRow->setSpacing(10);
        btnRow->addStretch();
        btnRow->addWidget(cancelBtn);
        btnRow->addWidget(okBtn);

        auto *mainLayout = new QVBoxLayout(this);
        mainLayout->setContentsMargins(14, 12, 14, 12);
        mainLayout->setSpacing(10);
        mainLayout->addLayout(titleBar);
        mainLayout->addWidget(dayArea);
        mainLayout->addLayout(btnRow);

        connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);
        connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
        connect(m_yearSpin, &QSpinBox::valueChanged, this, [this](int) { rebuild(); });
        connect(m_monthBox, &QComboBox::currentIndexChanged, this, [this](int) { rebuild(); });

        rebuild();
    }

    QDate selectedDate() const
    {
        const QDate d(m_yearSpin->value(), m_monthBox->currentData().toInt(), m_selDay);
        return d.isValid() ? d : QDate::currentDate();
    }

private:
    // 按当前的年、月重排整个网格，只放本月日期
    void rebuild()
    {
        while (QLayoutItem *item = m_dayGrid->takeAt(0)) {
            if (QWidget *w = item->widget())
                w->deleteLater();
            delete item;
        }
        m_dayButtons.clear();

        const int y = m_yearSpin->value();
        const int m = m_monthBox->currentData().toInt();
        const QDate first(y, m, 1);
        const int days = first.daysInMonth();
        const int offset = first.dayOfWeek() - 1;   // 周一 = 0

        if (m_selDay > days)
            m_selDay = days;

        static const char *kWeek[] = {"一", "二", "三", "四", "五", "六", "日"};
        for (int c = 0; c < 7; ++c) {
            auto *lab = new QLabel(QString::fromUtf8(kWeek[c]), this);
            lab->setAlignment(Qt::AlignCenter);
            lab->setFixedSize(38, 22);
            lab->setStyleSheet(QStringLiteral("color:%1;font-weight:bold;")
                                   .arg(c >= 5 ? QStringLiteral("#d9534f")
                                               : QStringLiteral("#57606a")));
            m_dayGrid->addWidget(lab, 0, c);
        }

        const QDate today = QDate::currentDate();
        for (int d = 1; d <= days; ++d) {
            auto *btn = new QPushButton(QString::number(d), this);
            btn->setCheckable(true);
            btn->setFixedSize(38, 30);
            btn->setCursor(Qt::PointingHandCursor);
            btn->setStyleSheet(QStringLiteral(
                "QPushButton{min-width:0px;max-width:38px;min-height:0px;max-height:30px;"
                "padding:0px;margin:0px;border:1px solid #d8dee4;border-radius:5px;"
                "background:#ffffff;color:#24292f;}"
                "QPushButton:hover{background:#eaf3ff;border-color:#7cb0f5;}"
                "QPushButton:checked{background:#2f80ed;color:#ffffff;"
                "border-color:#2f80ed;font-weight:bold;}"
                "QPushButton:disabled{color:#c9d1d9;background:#f6f8fa;border-color:#eaeef2;}"));

            if (QDate(y, m, d) > today)   // 出生日期不能是未来
                btn->setEnabled(false);

            btn->setChecked(d == m_selDay);
            connect(btn, &QPushButton::clicked, this, [this, d] {
                m_selDay = d;
                for (int i = 0; i < m_dayButtons.size(); ++i)
                    m_dayButtons.at(i)->setChecked(i + 1 == m_selDay);
            });

            const int idx = offset + d - 1;
            m_dayGrid->addWidget(btn, idx / 7 + 1, idx % 7);
            m_dayButtons.append(btn);
        }

        // 底部不足一行时补空，避免对话框高度跳变
        const int total = offset + days;
        for (int idx = total; idx % 7 != 0; ++idx)
            m_dayGrid->addWidget(new QWidget(this), idx / 7 + 1, idx % 7);

        adjustSize();
    }

    QSpinBox *m_yearSpin = nullptr;
    QComboBox *m_monthBox = nullptr;
    QGridLayout *m_dayGrid = nullptr;
    QVector<QPushButton *> m_dayButtons;
    int m_selDay = 1;
};

}  // namespace

PatientDialog::PatientDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUi();
}

void PatientDialog::setupUi()
{
    setWindowTitle(tr("患者信息"));
    setFixedWidth(420);

    m_idEdit = new QLineEdit(this);
    m_idEdit->setObjectName(QStringLiteral("idEdit"));
    m_idEdit->setPlaceholderText(tr("如 P0011（主键，不可重复）"));
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("nameEdit"));
    m_nameEdit->setPlaceholderText(tr("必填"));
    m_idCardEdit = new QLineEdit(this);
    m_idCardEdit->setObjectName(QStringLiteral("idCardEdit"));
    m_idCardEdit->setPlaceholderText(tr("18 位：17 位数字 + 末位数字或 X"));
    // 不限制输入长度，超长时由 validate() 明确提示，而不是悄悄吞掉字符

    m_sexBox = new QComboBox(this);
    m_sexBox->setObjectName(QStringLiteral("sexBox"));
    m_sexBox->addItem(tr("男"), 1);
    m_sexBox->addItem(tr("女"), 2);

    m_dobEdit = new CommitDateEdit(QDate(2000, 1, 1), this);
    m_dobEdit->setObjectName(QStringLiteral("dobEdit"));
    m_dobEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dobEdit->setMinimumDate(QDate(1900, 1, 1));
    m_dobEdit->setMaximumDate(QDate::currentDate());

    auto *dobPickBtn = new QPushButton(tr("选择"), this);
    dobPickBtn->setObjectName(QStringLiteral("dobPickButton"));
    dobPickBtn->setFixedWidth(60);
    dobPickBtn->setToolTip(tr("打开日历选择出生日期"));
    connect(dobPickBtn, &QPushButton::clicked, this, [this] {
        DatePickerDialog dlg(m_dobEdit->date(), this);
        if (dlg.exec() == QDialog::Accepted)
            m_dobEdit->setDate(dlg.selectedDate());
    });

    auto *dobRow = new QHBoxLayout;
    dobRow->setContentsMargins(0, 0, 0, 0);
    dobRow->setSpacing(6);
    dobRow->addWidget(m_dobEdit, 1);
    dobRow->addWidget(dobPickBtn);

    m_heightSpin = new QDoubleSpinBox(this);
    m_heightSpin->setObjectName(QStringLiteral("heightSpin"));
    m_heightSpin->setRange(0, 250);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSuffix(tr(" cm"));

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setObjectName(QStringLiteral("weightSpin"));
    m_weightSpin->setRange(0, 300);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSuffix(tr(" kg"));

    m_mobileEdit = new QLineEdit(this);
    m_mobileEdit->setObjectName(QStringLiteral("mobileEdit"));
    m_mobileEdit->setPlaceholderText(tr("11 位手机号，可留空"));
    m_mobileEdit->setMaxLength(11);

    m_ageSpin = new QSpinBox(this);
    m_ageSpin->setObjectName(QStringLiteral("ageSpin"));
    m_ageSpin->setRange(0, 120);
    m_ageSpin->setSuffix(tr(" 岁"));

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);
    form->addRow(tr("患者编号："), m_idEdit);
    form->addRow(tr("姓    名："), m_nameEdit);
    form->addRow(tr("身份证号："), m_idCardEdit);
    form->addRow(tr("性    别："), m_sexBox);
    form->addRow(tr("出生日期："), dobRow);
    form->addRow(tr("身    高："), m_heightSpin);
    form->addRow(tr("体    重："), m_weightSpin);
    form->addRow(tr("手机号码："), m_mobileEdit);
    form->addRow(tr("年    龄："), m_ageSpin);

    m_msgLabel = new QLabel(this);
    m_msgLabel->setObjectName(QStringLiteral("msgLabel"));
    m_msgLabel->setMinimumHeight(20);

    auto *saveBtn = new QPushButton(tr("保存"), this);
    saveBtn->setObjectName(QStringLiteral("primaryButton"));
    saveBtn->setDefault(true);
    auto *cancelBtn = new QPushButton(tr("取消"), this);

    auto *btnLayout = new QHBoxLayout;
    btnLayout->addStretch();
    btnLayout->addWidget(saveBtn);
    btnLayout->addWidget(cancelBtn);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(28, 20, 28, 18);
    mainLayout->addLayout(form);
    mainLayout->addWidget(m_msgLabel);
    mainLayout->addLayout(btnLayout);

    connect(saveBtn, &QPushButton::clicked, this, &PatientDialog::onSaveClicked);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_dobEdit, &QDateEdit::dateChanged, this, &PatientDialog::onDobChanged);
}

void PatientDialog::setIdReadOnly(bool readOnly)
{
    m_idEdit->setReadOnly(readOnly);
    m_idEdit->setEnabled(!readOnly);
}

void PatientDialog::setRecord(const QSqlRecord &record)
{
    if (record.count() == 0) {          // 新增：给一组默认值
        m_idEdit->clear();
        m_nameEdit->clear();
        m_idCardEdit->clear();
        m_sexBox->setCurrentIndex(0);
        m_dobEdit->setDate(QDate(2000, 1, 1));
        m_heightSpin->setValue(0);
        m_weightSpin->setValue(0);
        m_mobileEdit->clear();
        m_ageSpin->setValue(QDate::currentDate().year() - 2000);
        m_msgLabel->clear();
        return;
    }

    m_idEdit->setText(record.value(QStringLiteral("ID")).toString());
    m_nameEdit->setText(record.value(QStringLiteral("NAME")).toString());
    m_idCardEdit->setText(record.value(QStringLiteral("ID_CARD")).toString());
    m_sexBox->setCurrentIndex(record.value(QStringLiteral("SEX")).toInt() == 2 ? 1 : 0);
    const QDate dob = record.value(QStringLiteral("DOB")).toDate();
    if (dob.isValid())
        m_dobEdit->setDate(dob);
    m_heightSpin->setValue(record.value(QStringLiteral("HEIGHT")).toDouble());
    m_weightSpin->setValue(record.value(QStringLiteral("WEIGHT")).toDouble());
    m_mobileEdit->setText(record.value(QStringLiteral("MOBILEPHONE")).toString());
    m_ageSpin->setValue(record.value(QStringLiteral("AGE")).toInt());
    m_msgLabel->clear();
}

QSqlRecord PatientDialog::record() const
{
    QSqlRecord rec;
    rec.append(QSqlField(QStringLiteral("ID"), QMetaType(QMetaType::QString)));
    rec.append(QSqlField(QStringLiteral("ID_CARD"), QMetaType(QMetaType::QString)));
    rec.append(QSqlField(QStringLiteral("NAME"), QMetaType(QMetaType::QString)));
    rec.append(QSqlField(QStringLiteral("SEX"), QMetaType(QMetaType::Int)));
    rec.append(QSqlField(QStringLiteral("DOB"), QMetaType(QMetaType::QDate)));
    rec.append(QSqlField(QStringLiteral("HEIGHT"), QMetaType(QMetaType::Double)));
    rec.append(QSqlField(QStringLiteral("WEIGHT"), QMetaType(QMetaType::Double)));
    rec.append(QSqlField(QStringLiteral("MOBILEPHONE"), QMetaType(QMetaType::QString)));
    rec.append(QSqlField(QStringLiteral("AGE"), QMetaType(QMetaType::Int)));
    rec.append(QSqlField(QStringLiteral("CREATEDTIMESTAMP"), QMetaType(QMetaType::QDateTime)));

    rec.setValue(QStringLiteral("ID"), m_idEdit->text().trimmed());
    rec.setValue(QStringLiteral("ID_CARD"), m_idCardEdit->text().trimmed());
    rec.setValue(QStringLiteral("NAME"), m_nameEdit->text().trimmed());
    rec.setValue(QStringLiteral("SEX"), m_sexBox->currentData().toInt());
    rec.setValue(QStringLiteral("DOB"), m_dobEdit->date());
    rec.setValue(QStringLiteral("HEIGHT"), m_heightSpin->value());
    rec.setValue(QStringLiteral("WEIGHT"), m_weightSpin->value());
    rec.setValue(QStringLiteral("MOBILEPHONE"), m_mobileEdit->text().trimmed());
    rec.setValue(QStringLiteral("AGE"), m_ageSpin->value());
    return rec;
}

void PatientDialog::onDobChanged(const QDate &date)
{
    // 出生日期变化时自动推算年龄，减少手工输入错误
    if (!date.isValid())
        return;
    int age = QDate::currentDate().year() - date.year();
    if (QDate::currentDate() < date.addYears(age))
        --age;
    if (age >= 0)
        m_ageSpin->setValue(age);
}

void PatientDialog::showMessage(const QString &text)
{
    m_msgLabel->setText(text);
}

bool PatientDialog::validate(QString *errorString) const
{
    const QString id     = m_idEdit->text().trimmed();
    const QString name   = m_nameEdit->text().trimmed();
    const QString idCard = m_idCardEdit->text().trimmed();
    const QString mobile = m_mobileEdit->text().trimmed();

    if (id.isEmpty()) {
        *errorString = tr("患者编号不能为空");
        return false;
    }
    if (id.length() > 32) {
        *errorString = tr("患者编号长度不能超过 32 个字符");
        return false;
    }
    if (name.isEmpty()) {
        *errorString = tr("姓名不能为空");
        return false;
    }
    if (idCard.isEmpty()) {
        *errorString = tr("身份证号不能为空");
        return false;
    }
    static const QRegularExpression idPattern(QStringLiteral("^\\d{17}[\\dXx]$"));
    // 只接受 18 位：不足或超出都按错误处理
    if (idCard.length() != 18) {
        *errorString = tr("身份证号错误：必须是 18 位，当前输入 %1 位")
                           .arg(idCard.length());
        return false;
    }
    if (!idPattern.match(idCard).hasMatch()) {
        *errorString = tr("身份证号错误：前 17 位必须是数字，末位只能是数字或字母 X");
        return false;
    }
    if (!mobile.isEmpty()) {
        static const QRegularExpression mobilePattern(QStringLiteral("^1\\d{10}$"));
        if (!mobilePattern.match(mobile).hasMatch()) {
            *errorString = tr("手机号格式不正确（应为 1 开头的 11 位数字）");
            return false;
        }
    }
    if (m_heightSpin->value() <= 0 && m_weightSpin->value() <= 0) {
        // 身高、体重允许为 0（表示未测量），不作强制限制
    }
    return true;
}

void PatientDialog::onSaveClicked()
{
    QString error;
    if (!validate(&error)) {
        showMessage(error);
        return;
    }
    m_msgLabel->clear();
    accept();
}

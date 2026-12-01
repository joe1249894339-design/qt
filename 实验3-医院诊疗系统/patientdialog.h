#ifndef PATIENTDIALOG_H
#define PATIENTDIALOG_H

#include <QDialog>
#include <QSqlRecord>

class QLineEdit;
class QComboBox;
class QDateEdit;
class QSpinBox;
class QDoubleSpinBox;
class QLabel;

/**
 * @brief 患者信息录入/编辑对话框
 *
 * 新增与修改共用一个对话框：setRecord() 传入已有记录表示修改，
 * 传入空记录表示新增；record() 取出用户填写的结果。
 * 保存前对必填项、身份证格式、手机号格式、数值范围做完整校验。
 */
class PatientDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PatientDialog(QWidget *parent = nullptr);

    /// 载入记录（count()==0 表示新增）
    void setRecord(const QSqlRecord &record);

    /// 取出当前界面上的数据（字段顺序与 patient 表一致）
    QSqlRecord record() const;

    /// 修改时患者编号不允许改（主键）
    void setIdReadOnly(bool readOnly);

private slots:
    void onSaveClicked();
    void onDobChanged(const QDate &date);

private:
    void setupUi();
    void showMessage(const QString &text);
    bool validate(QString *errorString) const;

    QLineEdit      *m_idEdit     = nullptr;
    QLineEdit      *m_nameEdit   = nullptr;
    QLineEdit      *m_idCardEdit = nullptr;
    QComboBox      *m_sexBox     = nullptr;
    QDateEdit      *m_dobEdit    = nullptr;
    QDoubleSpinBox *m_heightSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
    QLineEdit      *m_mobileEdit = nullptr;
    QSpinBox       *m_ageSpin    = nullptr;
    QLabel         *m_msgLabel   = nullptr;
};

#endif // PATIENTDIALOG_H


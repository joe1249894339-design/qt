#ifndef REGISTERDIALOG_H
#define REGISTERDIALOG_H

#include <QDialog>

class QLineEdit;
class QLabel;

/**
 * @brief 用户注册窗口
 *
 * 校验：必填项、用户名重复、两次密码一致；通过 QSqlQuery 预处理 INSERT 写入
 * user 表，主键用 QUuid 生成 32 位唯一 ID。
 */
class RegisterDialog : public QDialog
{
    Q_OBJECT

public:
    explicit RegisterDialog(QWidget *parent = nullptr);

private slots:
    void onSaveClicked();

private:
    void setupUi();
    void showMessage(const QString &text, bool isError);
    bool userNameExists(const QString &userName);

    QLineEdit *m_fullNameEdit = nullptr;
    QLineEdit *m_userEdit     = nullptr;
    QLineEdit *m_pwdEdit      = nullptr;
    QLineEdit *m_pwd2Edit     = nullptr;
    QLabel    *m_msgLabel     = nullptr;
};

#endif // REGISTERDIALOG_H

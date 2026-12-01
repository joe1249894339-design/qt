#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>

class QLineEdit;
class QLabel;
class QPushButton;

/**
 * @brief 登录窗口
 *
 * 通过 QSqlQuery 预处理语句校验用户名/密码，并把“账号不存在”与“密码错误”
 * 区分提示；登录成功后保存用户姓名，供主界面显示。
 */
class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);

    /// 登录成功后的用户姓名（未登录时为空）
    QString fullName() const { return m_fullName; }
    QString userName() const { return m_userName; }

    /// 供自动化测试/演示使用：预填账号密码
    void setCredential(const QString &userName, const QString &password);

private slots:
    void onLoginClicked();
    void onRegisterClicked();

private:
    void setupUi();
    void showMessage(const QString &text, bool isError);

    QLineEdit *m_userEdit = nullptr;
    QLineEdit *m_pwdEdit  = nullptr;
    QLabel    *m_msgLabel = nullptr;
    QPushButton *m_loginBtn = nullptr;

    QString m_fullName;
    QString m_userName;
};

#endif // LOGINDIALOG_H

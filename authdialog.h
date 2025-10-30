#ifndef AUTHDIALOG_H
#define AUTHDIALOG_H

#include <QMouseEvent>
#include <QDialog>
#include <QStackedWidget>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QPixmap>
#include <QPoint>

// Предварительное объявление
class ParallaxWidget;

class AuthDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AuthDialog(QWidget *parent = nullptr);
    QString getUsername() const { return m_username; }
    QString getPassword() const { return m_password; }
    bool rememberMe() const { return m_rememberMe; }
    bool isNewUser() const { return m_isNewUser; }

protected:
    void mouseMoveEvent(QMouseEvent *event) override;

private slots:
    void onRegisterClicked();
    void onLoginClicked();
    void onSwitchToLogin();
    void onSwitchToRegister();
    void onShowPasswordClicked(bool checked);
    void onShowConfirmPasswordClicked(bool checked);
    void onShowLoginPasswordClicked(bool checked);

private:
    void saveCredentials();
    void loadCredentials();
    void clearCredentials();
    bool m_isNewUser = false;
    void updateParallax(const QPoint& offset);
    void setupRegisterPage();
    void setupLoginPage();
    bool validateRegistration();
    bool validateLogin();
    void setupBackground();
    void setupForeground();
    void enableMouseTrackingForChildren(QWidget* widget);
    void showStyledMessageBox(const QString& title, const QString& message);

    QStackedWidget *m_stackedWidget;
    ParallaxWidget *m_background;
    ParallaxWidget *m_foreground;
    QPoint m_lastMousePos;

    // Регистрация
    QLineEdit *m_registerUsername;
    QLineEdit *m_registerPassword;
    QLineEdit *m_registerConfirmPassword;
    QCheckBox *m_registerRememberMe;

    // Логин
    QLineEdit *m_loginUsername;
    QLineEdit *m_loginPassword;
    QCheckBox *m_loginRememberMe;

    // Данные пользователя
    QString m_username;
    QString m_password;
    bool m_rememberMe;
};

#endif // AUTHDIALOG_H

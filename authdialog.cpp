#include "authdialog.h"
#include "parallaxwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QtMath>
#include <QDebug>
#include <databasemanager.h>
#include <QSettings>

AuthDialog::AuthDialog(QWidget *parent)
    : QDialog(parent), m_rememberMe(false)
{
    setWindowTitle("Аутентификация");
    setFixedSize(1200, 800);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setMouseTracking(true);
    this->setAttribute(Qt::WA_MouseTracking, true);
    setupBackground();
    setupForeground();  // ← ДОБАВЬ эту строку
    setStyleSheet("background: transparent;");
    setMouseTracking(true);  // ← Включаем отслеживание мыши без нажатия

    m_stackedWidget = new QStackedWidget(this);
    m_stackedWidget->setGeometry(86, 160, 400, 500);

    setupRegisterPage();
    setupLoginPage();

    enableMouseTrackingForChildren(this);

    m_stackedWidget->setCurrentIndex(0);
    if (!DatabaseManager::instance().initializeDatabase()) {
        QMessageBox::critical(this, "Ошибка", "Не удалось инициализировать базу данных");
    }
    loadCredentials(); // Загружаем сохраненные данные
}

void AuthDialog::saveCredentials()
{
    QSettings settings("YourCompany", "EntrantsDiary");
    if (m_rememberMe) {
        settings.setValue("rememberMe", true);
        settings.setValue("username", m_username);
        settings.setValue("password", m_password);
        qDebug() << "Credentials saved for user:" << m_username;
    } else {
        settings.remove("username");
        settings.remove("password");
        settings.setValue("rememberMe", false);
    }
}

void AuthDialog::loadCredentials()
{
    QSettings settings("YourCompany", "EntrantsDiary");
    if (settings.value("rememberMe", false).toBool()) {
        QString savedUsername = settings.value("username").toString();
        QString savedPassword = settings.value("password").toString();

        if (!savedUsername.isEmpty() && !savedPassword.isEmpty()) {
            m_loginUsername->setText(savedUsername);
            m_loginPassword->setText(savedPassword);
            m_loginRememberMe->setChecked(true);
            qDebug() << "Credentials loaded for user:" << savedUsername;
        }
    }
}

void AuthDialog::clearCredentials()
{
    QSettings settings("YourCompany", "EntrantsDiary");
    settings.remove("username");
    settings.remove("password");
    settings.remove("rememberMe");
    qDebug() << "Credentials cleared";
}

void AuthDialog::setupRegisterPage()
{
    QWidget *registerPage = new QWidget();
    registerPage->setStyleSheet("background: transparent;");
    registerPage->setGeometry(0, 0, 400, 500);

    // Заголовок
    QLabel *titleLabel = new QLabel("Регистрация", registerPage);
    titleLabel->setGeometry(0, 20, 400, 40);
    titleLabel->setStyleSheet("font-size: 36px; font-weight: bold; color: #602F48;");
    titleLabel->setAlignment(Qt::AlignCenter);

    QLabel *usernameLabel = new QLabel("Имя", registerPage);
    usernameLabel->setGeometry(50, 80, 300, 20);
    usernameLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    usernameLabel->setAlignment(Qt::AlignLeft);

    m_registerUsername = new QLineEdit(registerPage);
    m_registerUsername->setGeometry(50, 105, 300, 45);
    m_registerUsername->setPlaceholderText("Введите имя");
    m_registerUsername->setStyleSheet(
        "QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 11px;"
        "    font-size: 15px;"
        "    font-weight: bold;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #602F48;"
        "}"
        );

    // Пароль с кнопкой показа
    QLabel *passwordLabel = new QLabel("Пароль", registerPage);
    passwordLabel->setGeometry(50, 165, 400, 20);
    passwordLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    passwordLabel->setAlignment(Qt::AlignLeft);

    m_registerPassword = new QLineEdit(registerPage);
    m_registerPassword->setGeometry(50, 190, 300, 45);
    m_registerPassword->setPlaceholderText("Введите пароль");
    m_registerPassword->setEchoMode(QLineEdit::Password);
    m_registerPassword->setStyleSheet(
        "QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 40px 0 11px;"  // ← ДОБАВИТЬ правый отступ для кнопки
        "    font-size: 15px;"
        "    font-weight: bold;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #602F48;"
        "}"
        );

    QPushButton *showPasswordButton = new QPushButton(registerPage);
    showPasswordButton->setGeometry(312, 198, 30, 30); // Позиция внутри поля
    showPasswordButton->setStyleSheet(
        "QPushButton {"
        "    border: none;"
        "    background: transparent url(:/images/cleye.png) center center no-repeat;"
        "    background-size: 20px 20px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(96, 47, 72, 0.1);"
        "    border-radius: 15px;"
        "}"
        );
    showPasswordButton->setCheckable(true); // Делаем кнопку переключаемой
    connect(showPasswordButton, &QPushButton::toggled, this, &AuthDialog::onShowPasswordClicked);

    // Подтверждение пароля
    QLabel *confirmPasswordLabel = new QLabel("Подтверждение пароля", registerPage);
    confirmPasswordLabel->setGeometry(50, 250, 400, 20);
    confirmPasswordLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    confirmPasswordLabel->setAlignment(Qt::AlignLeft);

    m_registerConfirmPassword = new QLineEdit(registerPage);
    m_registerConfirmPassword->setGeometry(50, 275, 300, 45);
    m_registerConfirmPassword->setPlaceholderText("Подтвердите пароль");
    m_registerConfirmPassword->setEchoMode(QLineEdit::Password);
    m_registerConfirmPassword->setStyleSheet(
        "QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 40px 0 11px;"  // ← ДОБАВИТЬ правый отступ для кнопки
        "    font-size: 15px;"
        "    font-weight: bold;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #602F48;"
        "}"
        );

    // Чекбокс "Запомнить меня"
    m_registerRememberMe = new QCheckBox("Запомнить меня", registerPage);
    m_registerRememberMe->setGeometry(50, 340, 150, 25);
    m_registerRememberMe->setStyleSheet(
        "QCheckBox {"
        "    color: #602F48;"
        "    font-size: 15px;"
        "    font-weight: bold;"
        "}"
        "QCheckBox::indicator {"
        "    width: 16px;"
        "    height: 16px;"
        "    color: #602F48;"
        "    font-weight: bold;"
        "}"
        );

    // Кнопка создания аккаунта
    QPushButton *registerButton = new QPushButton("Создать аккаунт", registerPage);
    registerButton->setGeometry(50, 385, 300, 50);
    registerButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-size: 16px;"
        "    font-weight: light;"
        "}"
        "QPushButton:hover {"
        "    background-color: #602F48;"
        "    font-weight: bold;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #602F48;"
        "    font-weight: bold;"
        "}"
        );
    connect(registerButton, &QPushButton::clicked, this, &AuthDialog::onRegisterClicked);

    QPushButton *showConfirmPasswordButton = new QPushButton(registerPage);
    showConfirmPasswordButton->setGeometry(312, 283, 30, 30); // Позиция внутри поля
    showConfirmPasswordButton->setStyleSheet(
        "QPushButton {"
        "    border: none;"
        "    background: transparent url(:/images/cleye.png) center center no-repeat;"
        "    background-size: 20px 20px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(96, 47, 72, 0.1);"
        "    border-radius: 15px;"
        "}"
        );
    showConfirmPasswordButton->setCheckable(true);
    connect(showConfirmPasswordButton, &QPushButton::toggled, this, &AuthDialog::onShowConfirmPasswordClicked);

    // Ссылка на вход
    QPushButton *switchToLogin = new QPushButton("У меня уже есть аккаунт", registerPage);
    switchToLogin->setGeometry(50, 450, 300, 30);
    switchToLogin->setStyleSheet(
        "QPushButton {"
        "    background-color: transparent;"
        "    color: #602F48;"
        "    border: none;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "    text-decoration: underline;"
        "}"
        "QPushButton:hover {"
        "    color: #502040;"
        "}"
        );
    connect(switchToLogin, &QPushButton::clicked, this, &AuthDialog::onSwitchToLogin);

    m_stackedWidget->addWidget(registerPage);
}

void AuthDialog::setupLoginPage()
{
    QWidget *loginPage = new QWidget();
    loginPage->setStyleSheet("background: transparent;");
    loginPage->setGeometry(0, 0, 400, 500);

    // Заголовок
    QLabel *titleLabel = new QLabel("Вход в аккаунт", loginPage);
    titleLabel->setGeometry(0, 20, 400, 40);
    titleLabel->setStyleSheet("font-size: 36px; font-weight: bold; color: #602F48;");
    titleLabel->setAlignment(Qt::AlignCenter);

    // Метка и поле имени пользователя
    QLabel *usernameLabel = new QLabel("Имя", loginPage);
    usernameLabel->setGeometry(50, 80, 300, 20);
    usernameLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    usernameLabel->setAlignment(Qt::AlignLeft);

    m_loginUsername = new QLineEdit(loginPage);
    m_loginUsername->setGeometry(50, 105, 300, 45);
    m_loginUsername->setPlaceholderText("Введите имя");
    m_loginUsername->setStyleSheet(
        "QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 11px;"
        "    font-size: 15px;"
        "    font-weight: bold;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #602F48;"
        "}"
        );

    // Пароль с кнопкой показа
    QLabel *passwordLabel = new QLabel("Пароль", loginPage);
    passwordLabel->setGeometry(50, 165, 300, 20);
    passwordLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    passwordLabel->setAlignment(Qt::AlignLeft);

    m_loginPassword = new QLineEdit(loginPage);
    m_loginPassword->setGeometry(50, 190, 300, 45);
    m_loginPassword->setPlaceholderText("Введите пароль");
    m_loginPassword->setEchoMode(QLineEdit::Password);
    m_loginPassword->setStyleSheet(
        "QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 40px 0 11px;"
        "    font-size: 15px;"
        "    font-weight: bold;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #602F48;"
        "}"
        );

    QPushButton *showLoginPasswordButton = new QPushButton(loginPage);
    showLoginPasswordButton->setGeometry(312, 198, 30, 30);
    showLoginPasswordButton->setStyleSheet(
        "QPushButton {"
        "    border: none;"
        "    background: transparent url(:/images/cleye.png) center center no-repeat;"
        "    background-size: 20px 20px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(96, 47, 72, 0.1);"
        "    border-radius: 15px;"
        "}"
        );
    showLoginPasswordButton->setCheckable(true);
    connect(showLoginPasswordButton, &QPushButton::toggled, this, &AuthDialog::onShowLoginPasswordClicked);

    // Чекбокс "Запомнить меня"
    m_loginRememberMe = new QCheckBox("Запомнить меня", loginPage);
    m_loginRememberMe->setGeometry(50, 255, 150, 25);
    m_loginRememberMe->setStyleSheet(
        "QCheckBox {"
        "    color: #602F48;"
        "    font-size: 15px;"
        "    font-weight: bold;"
        "}"
        "QCheckBox::indicator {"
        "    width: 16px;"
        "    height: 16px;"
        "}"
        );

    // Кнопка входа
    QPushButton *loginButton = new QPushButton("Войти", loginPage);
    loginButton->setGeometry(50, 300, 300, 50);
    loginButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-size: 16px;"
        "    font-weight: light;"
        "}"
        "QPushButton:hover {"
        "    background-color: #602F48;"
        "    font-weight: bold;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #602F48;"
        "    font-weight: bold;"
        "}"
        );
    connect(loginButton, &QPushButton::clicked, this, &AuthDialog::onLoginClicked);

    // Ссылка на регистрацию
    QPushButton *switchToRegister = new QPushButton("Создать новый аккаунт", loginPage);
    switchToRegister->setGeometry(50, 365, 300, 30);
    switchToRegister->setStyleSheet(
        "QPushButton {"
        "    background-color: transparent;"
        "    color: #602F48;"
        "    border: none;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "    text-decoration: underline;"
        "}"
        "QPushButton:hover {"
        "    color: #502040;"
        "}"
        );
    connect(switchToRegister, &QPushButton::clicked, this, &AuthDialog::onSwitchToRegister);

    m_stackedWidget->addWidget(loginPage);
}

void AuthDialog::showStyledMessageBox(const QString& title, const QString& message)
{
    QMessageBox msgBox;
    msgBox.setWindowTitle(title);
    msgBox.setText(message);
    msgBox.setIcon(QMessageBox::Warning);
    msgBox.setStyleSheet(
        "QMessageBox {"
        "    background-color: white;"
        "    color: #602F48;"
        "}"
        "QMessageBox QLabel {"
        "    color: #602F48;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "}"
        "QMessageBox QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 6px;"
        "    padding: 8px 16px;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "    min-width: 80px;"
        "}"
        );
    msgBox.exec();
}

void AuthDialog::onRegisterClicked()
{
    if (validateRegistration()) {
        QString username = m_registerUsername->text();
        QString password = m_registerPassword->text();

        if (DatabaseManager::instance().userExists(username)) {
            showStyledMessageBox("Ошибка", "Пользователь с таким именем уже существует");
            return;
        }

        if (DatabaseManager::instance().createUser(username, password)) {
            m_username = username;
            m_password = password;
            m_rememberMe = m_registerRememberMe->isChecked();

            // ДОБАВЬ ЗДЕСЬ
            if (m_rememberMe) {
                saveCredentials();
            } else {
                clearCredentials();
            }

            m_isNewUser = true;
            qDebug() << "Успешная регистрация пользователя:" << m_username;
            accept();
        } else {
            QMessageBox::warning(this, "Ошибка", "Не удалось создать пользователя");
        }
    }
}

void AuthDialog::onLoginClicked()
{
    if (validateLogin()) {
        QString username = m_loginUsername->text();
        QString password = m_loginPassword->text();

        if (DatabaseManager::instance().authenticateUser(username, password)) {
            m_username = username;
            m_password = password;
            m_rememberMe = m_loginRememberMe->isChecked();

            // ДОБАВЬ ЗДЕСЬ
            if (m_rememberMe) {
                saveCredentials();
            } else {
                clearCredentials();
            }

            m_isNewUser = false;
            qDebug() << "Успешный вход пользователя:" << m_username;
            accept();
        } else {
            showStyledMessageBox("Ошибка", "Неверное имя пользователя или пароль");
        }
    }
}


bool AuthDialog::validateRegistration()
{
    if (m_registerUsername->text().isEmpty()) {
        showStyledMessageBox("Ошибка", "Введите имя пользователя");
        return false;
    }

    if (m_registerPassword->text().isEmpty()) {
        showStyledMessageBox("Ошибка", "Введите пароль");
        return false;
    }

    if (m_registerPassword->text().length() < 6) {
        showStyledMessageBox("Ошибка", "Пароль должен содержать минимум 6 символов");
        return false;
    }

    if (m_registerPassword->text() != m_registerConfirmPassword->text()) {
        showStyledMessageBox("Ошибка", "Пароли не совпадают");
        return false;
    }

    return true;
}

bool AuthDialog::validateLogin()
{
    if (m_loginUsername->text().isEmpty()) {
        showStyledMessageBox("Ошибка", "Введите имя пользователя");
        return false;
    }

    if (m_loginPassword->text().isEmpty()) {
        showStyledMessageBox("Ошибка", "Введите пароль");
        return false;
    }

    return true;
}

void AuthDialog::onSwitchToLogin()
{
    m_stackedWidget->setCurrentIndex(1);
}

void AuthDialog::onSwitchToRegister()
{
    m_stackedWidget->setCurrentIndex(0);
}

void AuthDialog::setupBackground()
{
    m_background = new ParallaxWidget(QPixmap(":/images/Registr.png").scaled(1230, 830), this);
    m_background->setGeometry(0, 0, 1200, 800); // Занимает все окно
    m_background->setOffset(QPoint(-15, -15));   // Начальное смещение в минус!
    m_background->lower();
}

void AuthDialog::onShowPasswordClicked(bool checked)
{
    QPushButton *button = qobject_cast<QPushButton*>(sender());
    if (button) {
        if (checked) {
            m_registerPassword->setEchoMode(QLineEdit::Normal);
            button->setStyleSheet(
                "QPushButton {"
                "    border: none;"
                "    background: transparent url(:/images/opeye.png) center center no-repeat;"
                "    background-size: 20px 20px;"
                "}"
                "QPushButton:hover {"
                "    background-color: rgba(96, 47, 72, 0.1);"
                "    border-radius: 4px;"
                "}"
                );
        } else {
            m_registerPassword->setEchoMode(QLineEdit::Password);
            button->setStyleSheet(
                "QPushButton {"
                "    border: none;"
                "    background: transparent url(:/images/cleye.png) center center no-repeat;"
                "    background-size: 20px 20px;"
                "}"
                "QPushButton:hover {"
                "    background-color: rgba(96, 47, 72, 0.1);"
                "    border-radius: 4px;"
                "}"
                );
        }
    }
}

void AuthDialog::onShowConfirmPasswordClicked(bool checked)
{
    QPushButton *button = qobject_cast<QPushButton*>(sender());
    if (button) {
        if (checked) {
            m_registerConfirmPassword->setEchoMode(QLineEdit::Normal);
            button->setStyleSheet(
                "QPushButton {"
                "    border: none;"
                "    background: transparent url(:/images/opeye.png) center center no-repeat;"
                "    background-size: 20px 20px;"
                "}"
                "QPushButton:hover {"
                "    background-color: rgba(96, 47, 72, 0.1);"
                "    border-radius: 4px;"
                "}"
                );
        } else {
            m_registerConfirmPassword->setEchoMode(QLineEdit::Password);
            button->setStyleSheet(
                "QPushButton {"
                "    border: none;"
                "    background: transparent url(:/images/cleye.png) center center no-repeat;"
                "    background-size: 20px 20px;"
                "}"
                "QPushButton:hover {"
                "    background-color: rgba(96, 47, 72, 0.1);"
                "    border-radius: 4px;"
                "}"
                );
        }
    }
}

void AuthDialog::onShowLoginPasswordClicked(bool checked)
{
    QPushButton *button = qobject_cast<QPushButton*>(sender());
    if (button) {
        if (checked) {
            m_loginPassword->setEchoMode(QLineEdit::Normal);
            button->setStyleSheet(
                "QPushButton {"
                "    border: none;"
                "    background: transparent url(:/images/opeye.png) center center no-repeat;"
                "    background-size: 20px 20px;"
                "}"
                "QPushButton:hover {"
                "    background-color: rgba(96, 47, 72, 0.1);"
                "    border-radius: 4px;"
                "}"
                );
        } else {
            m_loginPassword->setEchoMode(QLineEdit::Password);
            button->setStyleSheet(
                "QPushButton {"
                "    border: none;"
                "    background: transparent url(:/images/cleye.png) center center no-repeat;"
                "    background-size: 20px 20px;"
                "}"
                "QPushButton:hover {"
                "    background-color: rgba(96, 47, 72, 0.1);"
                "    border-radius: 4px;"
                "}"
                );
        }
    }
}

// ДОБАВЬ новый метод для переднего плана:
void AuthDialog::setupForeground()
{
    m_foreground = new ParallaxWidget(QPixmap(":/images/groap.png").scaled(1230, 830), this);
    m_foreground->setGeometry(0, 0, 1200, 800); // Занимает все окно
    m_foreground->setOffset(QPoint(-22, -22));   // Начальное смещение в минус!
    m_foreground->setAttribute(Qt::WA_TransparentForMouseEvents); // Сквозные клики
    m_foreground->raise(); // Поверх фона, но под интерфейсом
}

// ДОБАВЬ обработчик движения мыши:
void AuthDialog::mouseMoveEvent(QMouseEvent *event)
{
    QPoint currentPos = event->pos();

    // Вычисляем смещение от центра окна
    QPoint centerDiff = currentPos - QPoint(600, 400); // Центр окна 1200x800

    // Нормализуем смещение (максимум 15 пикселей)
    qreal maxDistance = 8.0;
    qreal distance = sqrt(centerDiff.x() * centerDiff.x() + centerDiff.y() * centerDiff.y());

    if (distance > maxDistance) {
        centerDiff = centerDiff * (maxDistance / distance);
    }

    // Применяем параллакс
    updateParallax(centerDiff);

    m_lastMousePos = currentPos;
    QDialog::mouseMoveEvent(event);
}

void AuthDialog::updateParallax(const QPoint& offset)
{
    // Фон двигается в направлении курсора
    if (m_background) {
        m_background->setOffset(QPoint(-15 + offset.x(), -15 + offset.y()));
    }

    // Передний план двигается в обратном направлении
    if (m_foreground) {
        QPoint foregroundOffset = -offset * 2.5;

        qreal maxForegroundDistance = 22.5;
        qreal foregroundDistance = sqrt(foregroundOffset.x() * foregroundOffset.x() + foregroundOffset.y() * foregroundOffset.y());

        if (foregroundDistance > maxForegroundDistance) {
            foregroundOffset = foregroundOffset * (maxForegroundDistance / foregroundDistance);
        }

        m_foreground->setOffset(QPoint(-22 + foregroundOffset.x(), -22 + foregroundOffset.y()));
    }

    // Интерфейс двигается вместе с фоном
    if (m_stackedWidget) {
        m_stackedWidget->move(86 + offset.x(), 160 + offset.y());
    }
}

void AuthDialog::enableMouseTrackingForChildren(QWidget* widget)
{
    widget->setMouseTracking(true);
    widget->setAttribute(Qt::WA_MouseTracking, true);

    // Рекурсивно применяем ко всем дочерним виджетам
    for (QObject* child : widget->children()) {
        if (QWidget* childWidget = qobject_cast<QWidget*>(child)) {
            enableMouseTrackingForChildren(childWidget);
        }
    }
}


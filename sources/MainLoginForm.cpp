#include "MainLoginForm.h"
#include "ui_MainLoginForm.h"
#include <QMessageBox>
#include <QDebug>

// Конструкторы валидаторов
UsernameValidator::UsernameValidator(QObject* parent)
    : QValidator(parent)
{
}

PasswordValidator::PasswordValidator(QObject* parent)
    : QValidator(parent)
{
}

// Основной конструктор формы
MainLoginForm::MainLoginForm(QWidget* parent)
    : QWidget(parent),
    ui(new Ui::MainLoginForm),
    usernameValidator(new UsernameValidator(this)),
    passwordValidator(new PasswordValidator(this))
{
    ui->setupUi(this);

    // Установка валидаторов
    ui->usernameEdit->setValidator(usernameValidator);
    ui->passwordEdit->setValidator(passwordValidator);
    ui->registerUsernameEdit->setValidator(usernameValidator);
    ui->registerPasswordEdit->setValidator(passwordValidator);

    // Подключение сигналов
    connect(ui->loginButton, &QPushButton::clicked, this, &MainLoginForm::onLoginClicked);
    connect(ui->registerButton, &QPushButton::clicked, this, &MainLoginForm::onRegisterClicked);
    connect(ui->cancelButton, &QPushButton::clicked, this, &MainLoginForm::onCancelClicked);
}

MainLoginForm::~MainLoginForm()
{
    delete ui;
    delete usernameValidator;
    delete passwordValidator;
}

void MainLoginForm::setSecurityManager(SecurityManager* manager)
{
    securityManager = manager;
}

User MainLoginForm::getCurrentUser() const
{
    return currentUser;
}

// Обработка нажатия кнопки входа
void MainLoginForm::onLoginClicked()
{
    if (!validateInput())
        return;

    QString username = ui->usernameEdit->text();
    QString password = ui->passwordEdit->text();

    if (securityManager->authenticateUser(username, password)) {
        currentUser.setUsername(username);
        emit loginSuccessful(currentUser);
        clearFields();
    }
    else {
        showErrorMessage(tr("Неверное имя пользователя или пароль"));
    }
}

// Обработка нажатия кнопки регистрации
void MainLoginForm::onRegisterClicked()
{
    if (!validateInput())
        return;

    QString username = ui->registerUsernameEdit->text();
    QString password = ui->registerPasswordEdit->text();

    if (securityManager->registerUser(username, password)) {
        currentUser.setUsername(username);
        emit registrationSuccessful(currentUser);
        clearFields();
    }
    else {
        showErrorMessage(tr("Ошибка регистрации. Пользователь уже существует"));
    }
}

// Обработка отмены
void MainLoginForm::onCancelClicked()
{
    close();
}

// Валидация входных данных
bool MainLoginForm::validateInput() const
{
    if (ui->loginTab->isVisible()) {
        if (ui->usernameEdit->text().isEmpty() || ui->passwordEdit->text().isEmpty()) {
            showErrorMessage(tr("Пожалуйста, заполните все поля"));
            return false;
        }
    }
    else {
        if (ui->registerUsernameEdit->text().isEmpty() ||
            ui->registerPasswordEdit->text().isEmpty() ||
            ui->confirmPasswordEdit->text().isEmpty()) {
            showErrorMessage(tr("Пожалуйста, заполните все поля"));
            return false;
        }

        if (ui->registerPasswordEdit->text() != ui->confirmPasswordEdit->text()) {
            showErrorMessage(tr("Пароли не совпадают"));
            return false;
        }
    }

    return true;
}

// Отображение сообщения об ошибке
void MainLoginForm::showErrorMessage(const QString& message)
{
    QMessageBox::warning(this, tr("Ошибка"), message);
}

// Очистка полей ввода
void MainLoginForm::clearFields()
{
    ui->usernameEdit->clear();
    ui->passwordEdit->clear();
    ui->registerUsernameEdit->clear();
    ui->registerPasswordEdit->clear();
    ui->confirmPasswordEdit->clear();
}

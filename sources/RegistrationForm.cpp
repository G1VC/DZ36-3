#include "RegistrationForm.h"
#include "ui_RegistrationForm.h"
#include <QMessageBox>
#include <QDebug>

// Конструкторы валидаторов
EmailValidator::EmailValidator(QObject* parent)
    : QValidator(parent)
{
}

UsernameValidator::UsernameValidator(QObject* parent)
    : QValidator(parent)
{
}

PasswordValidator::PasswordValidator(QObject* parent)
    : QValidator(parent)
{
}

// Основной конструктор формы
RegistrationForm::RegistrationForm(QWidget* parent)
    : QDialog(parent),
    ui(new Ui::RegistrationForm),
    usernameValidator(new UsernameValidator(this)),
    passwordValidator(new PasswordValidator(this)),
    emailValidator(new EmailValidator(this))
{
    ui->setupUi(this);

    // Установка валидаторов
    ui->usernameEdit->setValidator(usernameValidator);
    ui->passwordEdit->setValidator(passwordValidator);
    ui->confirmPasswordEdit->setValidator(passwordValidator);
    ui->emailEdit->setValidator(emailValidator);

    // Подключение сигналов
    connect(ui->registerButton, &QPushButton::clicked, this, &RegistrationForm::onRegisterClicked);
    connect(ui->cancelButton, &QPushButton::clicked, this, &RegistrationForm::onCancelClicked);
}

RegistrationForm::~RegistrationForm()
{
    delete ui;
    delete usernameValidator;
    delete passwordValidator;
    delete emailValidator;
}

void RegistrationForm::setSecurityManager(SecurityManager* manager)
{
    securityManager = manager;
}

User RegistrationForm::getRegisteredUser() const
{
    return newUser;
}

// Обработка нажатия кнопки регистрации
void RegistrationForm::onRegisterClicked()
{
    if (!validateInput())
        return;

    QString username = ui->usernameEdit->text();
    QString password = ui->passwordEdit->text();
    QString email = ui->emailEdit->text();

    if (securityManager->registerUser(username, password, email)) {
        newUser.setUsername(username);
        newUser.setEmail(email);
        emit registrationCompleted(newUser);
        clearFields();
        accept();
    }
    else {
        showErrorMessage(tr("Ошибка регистрации. Пользователь уже существует"));
    }
}

// Обработка отмены
void RegistrationForm::onCancelClicked()
{
    reject();
}

// Валидация входных данных
bool RegistrationForm::validateInput() const
{
    if (ui->usernameEdit->text().isEmpty() ||
        ui->passwordEdit->text().isEmpty() ||
        ui->confirmPasswordEdit->text().isEmpty() ||
        ui->emailEdit->text().isEmpty()) {
        showErrorMessage(tr("Пожалуйста, заполните все поля"));
        return false;
    }

    if (ui->passwordEdit->text() != ui->confirmPasswordEdit->text()) {
        showErrorMessage(tr("Пароли не совпадают"));
        return false;
    }

    return true;
}

// Отображение сообщения об ошибке
void RegistrationForm::showErrorMessage(const QString& message)
{
    QMessageBox::warning(this, tr("Ошибка"), message);
}

// Очистка полей ввода
void RegistrationForm::clearFields()
{
    ui->usernameEdit->clear();
    ui->passwordEdit->clear();
    ui->confirmPasswordEdit->clear();
    ui->emailEdit->clear();
}

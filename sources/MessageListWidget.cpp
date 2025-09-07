#include "MessageListWidget.h"
#include <QPainter>
#include <QStyleOptionViewItem>
#include <QHelpEvent>
#include "MessageListItem.h"

// Конструктор виджета списка сообщений
MessageListWidget::MessageListWidget(QWidget* parent)
    : QListWidget(parent),
    contextMenu(new QMenu(this))
{
    // Настройка стилей
    messageStyle = "background-color: white; border: 1px solid #e0e0e0; padding: 5px;";
    systemMessageStyle = "background-color: #f0f0f0; border: 1px solid #d0d0d0; padding: 5px;";
    privateMessageStyle = "background-color: #f9f9f9; border: 1px solid #c0c0c0; padding: 5px;";

    // Создание действий для контекстного меню
    contextMenu->addAction(tr("Копировать"), this, SLOT(onCopyMessage()));
    contextMenu->addAction(tr("Удалить"), this, SLOT(onDeleteMessage()));
    contextMenu->addAction(tr("Подробнее"), this, SLOT(onShowDetails()));
}

MessageListWidget::~MessageListWidget()
{
    delete contextMenu;
}

// Добавление нового сообщения
void MessageListWidget::addMessage(const Message& message)
{
    MessageListItem* item = new MessageListItem(message, this);

    // Установка стилей
    if (message.isSystemMessage()) {
        item->setBackground(QBrush(QColor(240, 240, 240)));
    }
    else if (message.isPrivateMessage()) {
        item->setBackground(QBrush(QColor(249, 249, 249)));
    }

    addItem(item);
    scrollToBottom();
    currentMessage = message;
}

// Получение текущего сообщения
Message MessageListWidget::getCurrentMessage() const
{
    return currentMessage;
}

// Очистка списка сообщений
void MessageListWidget::clearMessages()
{
    clear();
}

// Обработка контекстного меню
void MessageListWidget::contextMenuEvent(QContextMenuEvent* event)
{
    QListWidgetItem* item = itemAt(event->pos());
    if (item) {
        currentMessage = static_cast<MessageListItem*>(item)->getMessage();
        contextMenu->exec(event->globalPos());
    }
}

// Обработка двойного клика
void MessageListWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    QListWidgetItem* item = itemAt(event->pos());
    if (item) {
        currentMessage = static_cast<MessageListItem*>(item)->getMessage();
        emit messageSelected(currentMessage);
    }
    QListWidget::mouseDoubleClickEvent(event);
}

// Обработка клика
void MessageListWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        QListWidgetItem* item = itemAt(event->pos());
        if (item) {
            currentMessage = static_cast<MessageListItem*>(item)->getMessage();
        }
    }
    QListWidget::mousePressEvent(event);
}

// Копирование сообщения
void MessageListWidget::onCopyMessage()
{
    QApplication::clipboard()->setText(currentMessage.getContent());
}

// Удаление сообщения
void MessageListWidget::onDeleteMessage()
{
    // Логика удаления
    emit contextMenuRequested(currentMessage);
}

// Просмотр деталей
void MessageListWidget::onShowDetails()
{
    // Логика показа деталей
    emit contextMenuRequested(currentMessage);
}

// Реализация MessageListMenu
MessageListMenu::MessageListMenu(QWidget* parent)
    : QMenu(parent)
{
    addAction(tr("Копировать"), this, SLOT(copyMessage()));
    addAction(tr("Удалить"), this, SLOT(deleteMessage()));
    addAction(tr("Подробнее"), this, SLOT(showDetails()));
}

// Слот копирования
void MessageListMenu::copyMessage()
{
    QApplication::clipboard()->setText(currentMessage.getContent());
}

// Слот удаления
void MessageListMenu::deleteMessage()
{
    // Реализация удаления
}

// Слот показа деталей
void MessageListMenu::showDetails()
{
    // Реализация показа деталей сообщения
    QMessageBox::information(this, tr("Детали сообщения"),
        QString("Отправитель: %1\n"
            "Получатель: %2\n"
            "Время: %3\n"
            "Тип: %4\n"
            "Сообщение: %5")
        .arg(currentMessage.getSender()->getUsername())
        .arg(currentMessage.getRecipient())
        .arg(currentMessage.getFormattedTimestamp())
        .arg(currentMessage.getMessageType() == Message::PrivateMessage ? tr("Частное") :
            (currentMessage.getMessageType() == Message::GroupMessage ? tr("Групповое") : tr("Системное")))
        .arg(currentMessage.getContent())
    );
}

// Переопределение рисования элементов
void MessageListWidget::paintEvent(QPaintEvent* event)
{
    QStyleOptionViewItem option;
    option.state = QStyle::State_Enabled;
    option.rect = visualRect(currentItem());

    QPainter painter(this);
    style()->drawPrimitive(QStyle::PE_PanelItemViewItem, &option, &painter, this);

    QListWidget::paintEvent(event);
}

// Обновление стилей
void MessageListWidget::updateItemStyle(QListWidgetItem* item, const Message& message)
{
    if (message.isSystemMessage()) {
        item->setBackground(QBrush(QColor(240, 240, 240)));
        item->setForeground(QBrush(QColor(128, 128, 128)));
    }
    else if (message.isPrivateMessage()) {
        item->setBackground(QBrush(QColor(249, 249, 249)));
        item->setForeground(QBrush(QColor(0, 0, 255)));
    }
    else {
        item->setBackground(QBrush(QColor(255, 255, 255)));
        item->setForeground(QBrush(QColor(0, 0, 0)));
    }
}

// Сохранение сообщения в файл
void MessageListWidget::saveMessageToFile(const Message& message)
{
    QFile file(QString("message_%1.txt").arg(message.getId()));
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << "Отправитель: " << message.getSender()->getUsername() << endl;
        out << "Получатель: " << message.getRecipient() << endl;
        out << "Время: " << message.getFormattedTimestamp() << endl;
        out << "Тип: " << (message.isPrivateMessage() ? "Частное" :
            (message.isGroupMessage() ? "Групповое" : "Системное")) << endl;
        out << "Сообщение: " << message.getContent() << endl;
        file.close();
    }
}

// Контекстное меню для элементов
void MessageListWidget::customContextMenuRequested(const QPoint& pos)
{
    QListWidgetItem* item = itemAt(pos);
    if (item) {
        currentMessage = static_cast<MessageListItem*>(item)->getMessage();
        contextMenu->exec(mapToGlobal(pos));
    }
}

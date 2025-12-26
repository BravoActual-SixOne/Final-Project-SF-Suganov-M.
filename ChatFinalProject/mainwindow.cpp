#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "tcpclient.h"

#include <QLineEdit>
#include <QPushButton>
#include <QTextBrowser>
#include <QTimer>          // ← ДОБАВЛЕНО
#include <exception>
#include <sstream>

MainWindow::MainWindow(const QString& login, const QString& nickname, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , currentUserLogin(login)
    , currentUserNickname(nickname)
    , lastChatContent("") // ← ИНИЦИАЛИЗАЦИЯ
{
    ui->setupUi(this);
    setWindowTitle("Чат — " + nickname);

    // Таймер автообновления
    chatUpdateTimer = new QTimer(this);
    connect(chatUpdateTimer, &QTimer::timeout, this, [this]() {
        if (isPublicChat) {
            loadChatHistory();
        } else {
            loadPrivateChat();
        }
    });
    chatUpdateTimer->start(3000); // каждые 3 сек

    // Подключаем сигналы
    connect(ui->sendButton, &QPushButton::clicked, this, &MainWindow::onSendClicked);
    connect(ui->messageEdit, &QLineEdit::returnPressed, this, &MainWindow::onSendClicked);

    loadUserList();
    loadChatHistory();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onSendClicked()
{
    QString text = ui->messageEdit->text().trimmed();
    if (text.isEmpty()) return;

    try {
        TcpClient client;
        std::string cmd;
        if (isPublicChat) {
            cmd = "send " + currentUserNickname.toStdString() + " ALL " + text.toStdString();
        } else {
            cmd = "send " + currentUserNickname.toStdString() + " " + currentChatTarget.toStdString() + " " + text.toStdString();
        }

        std::string resp = client.sendCommand(cmd);
        if (resp.find("OK:") != std::string::npos) {
            ui->messageEdit->clear();
            if (isPublicChat) {
                loadChatHistory();
            } else {
                loadPrivateChat();
            }
        }
    } catch (...) {
        // обработка ошибки
    }
}

void MainWindow::onChatSelected(QListWidgetItem* item)
{
    QString text = item->text();
    if (text == "💬 Общий чат") {
        isPublicChat = true;
        currentChatTarget.clear();
        loadChatHistory();
    } else {
        isPublicChat = false;
        currentChatTarget = text;
        loadPrivateChat();
    }
}

void MainWindow::loadUserList()
{
    try {
        TcpClient client;
        std::string resp = client.sendCommand("list_users");

        size_t begin = resp.find("USERS_BEGIN\n");
        size_t end = resp.find("\nUSERS_END");

        ui->chatListWidget->clear();
        ui->chatListWidget->addItem("💬 Общий чат");

        if (begin != std::string::npos && end != std::string::npos && end > begin) {
            size_t start = begin + 12;
            size_t len = end - start;
            std::string usersPart = resp.substr(start, len);

            std::istringstream iss(usersPart);
            std::string nick;
            while (std::getline(iss, nick)) {
                if (!nick.empty() && nick != currentUserNickname.toStdString()) {
                    ui->chatListWidget->addItem(QString::fromStdString(nick));
                }
            }
        }

        static bool connected = false;
        if (!connected) {
            connect(ui->chatListWidget, &QListWidget::itemClicked,
                    this, &MainWindow::onChatSelected);
            connected = true;
        }
    } catch (...) {
        ui->chatListWidget->addItem("⚠️ Не удалось загрузить пользователей");
    }
}

void MainWindow::loadChatHistory()
{
    try {
        TcpClient client;
        std::string resp = client.sendCommand("show_public");

        size_t beginPos = resp.find("MESSAGES_BEGIN\n");
        size_t endPos = resp.find("\nMESSAGES_END");

        QString content;
        if (beginPos != std::string::npos && endPos != std::string::npos && endPos > beginPos) {
            size_t start = beginPos + 14;
            size_t len = endPos - start;
            std::string messagesPart = resp.substr(start, len);
            content = QString::fromStdString(messagesPart);
        } else {
            content = "Общий чат пуст.";
        }

        // Обновляем только если изменилось
        if (content != lastChatContent) {
            ui->chatTextEdit->setPlainText(content);
            lastChatContent = content;
        }
    } catch (const std::exception& e) {
        QString error = "Ошибка загрузки чата.";
        if (error != lastChatContent) {
            ui->chatTextEdit->setPlainText(error);
            lastChatContent = error;
        }
    }
}

void MainWindow::loadPrivateChat()
{
    try {
        TcpClient client;
        std::string resp = client.sendCommand("show " + currentChatTarget.toStdString());

        size_t beginPos = resp.find("MESSAGES_BEGIN\n");
        size_t endPos = resp.find("\nMESSAGES_END");

        QString content;
        if (beginPos != std::string::npos && endPos != std::string::npos && endPos > beginPos) {
            size_t start = beginPos + 14;
            size_t len = endPos - start;
            std::string messagesPart = resp.substr(start, len);
            content = QString::fromStdString(messagesPart);
        } else {
            content = "Нет личных сообщений.";
        }

        if (content != lastChatContent) {
            ui->chatTextEdit->setPlainText(content);
            lastChatContent = content;
        }
    } catch (const std::exception& e) {
        QString error = "Ошибка загрузки личного чата.";
        if (error != lastChatContent) {
            ui->chatTextEdit->setPlainText(error);
            lastChatContent = error;
        }
    }
}

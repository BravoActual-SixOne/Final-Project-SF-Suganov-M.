#include "loginwindow.h"
#include "registerwindow.h"
#include "mainwindow.h"
#include <QApplication>
#include <QLibraryInfo>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Поддержка локализации Qt
    QTranslator qtTranslator;
    qtTranslator.load("qt_" + QLocale::system().name(),
                      QLibraryInfo::location(QLibraryInfo::TranslationsPath));
    a.installTranslator(&qtTranslator);

    // Наша локализация
    QTranslator appTranslator;
    appTranslator.load(":/lang_" + QLocale::system().name());
    a.installTranslator(&appTranslator);

    while (true) {
        LoginWindow login;
        int result = login.exec();

        if (result == QDialog::Accepted) {
            // Успешный вход
            MainWindow w(login.login(), login.nickname());
            w.show();
            return a.exec();
        }
        else if (result == QDialog::Rejected) {
            // Пользователь хочет зарегистрироваться
            RegisterWindow reg;
            int regResult = reg.exec();

            if (regResult == QDialog::Accepted) {
                // Успешная регистрация → автоматический вход
                MainWindow w(reg.registeredLogin(), reg.registeredNickname());
                w.show();
                return a.exec();
            }
            // Если отменил регистрацию — цикл продолжится (вернёмся к LoginWindow)
        }
        else {
            // Пользователь закрыл окно → выход
            return 0;
        }
    }
}

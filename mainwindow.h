#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include "classes.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void showMainMenu();
    void showCatalog();
    void showSearchMenu();
    void showLoginMenu();
    void showRegisterMenu();
    void showAdminLogin();
    void showUserMenu();
    void showUserSearchMenu();
    void showBuySubscription();
    void showRateFilmForFilm(Film* film);
    void logoutUser();
    void showAdminMenu();
    void showAddFilm();
    void showRemoveFilm();
    void showChangeFilmAccess();

private:
    void setupUi();
    void refreshCatalog();
    void handleBackFromCatalog();
    void handleBackFromSearch();

    enum MenuSource {
        MainMenu,
        UserMenu,
        AdminMenu
    };

    MenuSource catalogSource = MainMenu;
    MenuSource searchSource = MainMenu;

    QStackedWidget *stackedWidget;

    // Виджеты страниц
    QWidget *mainMenuWidget;
    QWidget *catalogWidget;
    QWidget *searchWidget;
    QWidget *loginWidget;
    QWidget *registerWidget;
    QWidget *adminLoginWidget;
    QWidget *userMenuWidget;
    QWidget *buySubscriptionWidget;
    QWidget *rateFilmWidget;
    QWidget *adminMenuWidget;
    QWidget *addFilmWidget;
    QWidget *removeFilmWidget;
    QWidget *changeAccessWidget;
    QWidget *userSearchWidget;
};

#endif // MAINWINDOW_H
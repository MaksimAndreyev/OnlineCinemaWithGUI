#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>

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
    void showBuySubscription();
    void showWatchFilm();
    void showRateFilm();
    void logoutUser();
    void showAdminMenu();
    void showAddFilm();
    void showRemoveFilm();
    void showChangeFilmAccess();
    void showUserSearchMenu();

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
    QWidget *watchFilmWidget;
    QWidget *rateFilmWidget;
    QWidget *adminMenuWidget;
    QWidget *addFilmWidget;
    QWidget *removeFilmWidget;
    QWidget *changeAccessWidget;
    QWidget *userSearchWidget;
};

#endif // MAINWINDOW_H
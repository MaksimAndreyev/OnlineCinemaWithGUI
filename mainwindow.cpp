#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QMessageBox>
#include <QGroupBox>
#include <QComboBox>
#include <QTextEdit>
#include <filesystem>
#include "classes.h"

// Внешние глобальные объекты (из main.cpp)
extern Catalog catalog;
extern std::vector<User> users;
extern std::vector<Review> reviews;
extern User* currentUser;
extern Administrator admin;
extern const std::vector<std::string> GENRES;
extern const std::string ADMIN_PASSWORD;

// Внешние функции (из main.cpp)
extern std::string hashString(const std::string& input);
extern void saveUsers();
extern void saveFilms();
extern void savePurchaseCodes(const std::vector<std::pair<std::string, int>>& codes);
extern std::vector<std::pair<std::string, int>> loadPurchaseCodes();
extern std::string toLower(const std::string& str);

// ==================== Конструктор и деструктор ====================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Online Cinema");
    resize(800, 600);
    setupUi();
    showMainMenu();
}

MainWindow::~MainWindow() {}

// ==================== Создание интерфейса ====================

void MainWindow::setupUi()
{
    stackedWidget = new QStackedWidget(this);
    setCentralWidget(stackedWidget);

    // ----- Главное меню -----
    mainMenuWidget = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(mainMenuWidget);
    mainLayout->setAlignment(Qt::AlignCenter);

    QLabel *titleLabel = new QLabel("ONLINE CINEMA");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 28px; font-weight: bold; margin-bottom: 30px;");
    mainLayout->addWidget(titleLabel);

    QPushButton *btnCatalog = new QPushButton("View Catalog");
    QPushButton *btnSearch = new QPushButton("Search Films");
    QPushButton *btnLogin = new QPushButton("Log in as User");
    QPushButton *btnAdmin = new QPushButton("Log in as Administrator");
    QPushButton *btnExit = new QPushButton("Exit");

    btnCatalog->setFixedSize(250, 50);
    btnSearch->setFixedSize(250, 50);
    btnLogin->setFixedSize(250, 50);
    btnAdmin->setFixedSize(250, 50);
    btnExit->setFixedSize(250, 50);

    mainLayout->addWidget(btnCatalog, 0, Qt::AlignCenter);
    mainLayout->addWidget(btnSearch, 0, Qt::AlignCenter);
    mainLayout->addWidget(btnLogin, 0, Qt::AlignCenter);
    mainLayout->addWidget(btnAdmin, 0, Qt::AlignCenter);
    mainLayout->addWidget(btnExit, 0, Qt::AlignCenter);

    connect(btnCatalog, &QPushButton::clicked, this, [this]() {
        catalogSource = MainMenu;
        showCatalog();
    });
    connect(btnSearch, &QPushButton::clicked, this, [this]() {
        searchSource = MainMenu;
        showSearchMenu();
    });
    connect(btnLogin, &QPushButton::clicked, this, &MainWindow::showLoginMenu);
    connect(btnAdmin, &QPushButton::clicked, this, &MainWindow::showAdminLogin);
    connect(btnExit, &QPushButton::clicked, this, &QWidget::close);

    stackedWidget->addWidget(mainMenuWidget);

    // ----- Каталог -----
    catalogWidget = new QWidget();
    QVBoxLayout *catalogLayout = new QVBoxLayout(catalogWidget);

    QLabel *catalogTitle = new QLabel("FILM CATALOG");
    catalogTitle->setAlignment(Qt::AlignCenter);
    catalogTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    catalogLayout->addWidget(catalogTitle);

    QListWidget *filmList = new QListWidget();
    filmList->setObjectName("filmList");
    catalogLayout->addWidget(filmList);

    QPushButton *btnBackFromCatalog = new QPushButton("Back to Main Menu");
    catalogLayout->addWidget(btnBackFromCatalog);
    connect(btnBackFromCatalog, &QPushButton::clicked, this, &MainWindow::handleBackFromCatalog);

    stackedWidget->addWidget(catalogWidget);

    // ----- Поиск -----
    searchWidget = new QWidget();
    QVBoxLayout *searchLayout = new QVBoxLayout(searchWidget);

    QLabel *searchTitle = new QLabel("SEARCH FILMS");
    searchTitle->setAlignment(Qt::AlignCenter);
    searchTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    searchLayout->addWidget(searchTitle);

    QGroupBox *searchTypeGroup = new QGroupBox("Search by:");
    QVBoxLayout *searchTypeLayout = new QVBoxLayout(searchTypeGroup);

    QPushButton *btnSearchByTitle = new QPushButton("Search by Title");
    QPushButton *btnSearchByGenre = new QPushButton("Search by Genre");
    QPushButton *btnSearchByYear = new QPushButton("Search by Year");

    searchTypeLayout->addWidget(btnSearchByTitle);
    searchTypeLayout->addWidget(btnSearchByGenre);
    searchTypeLayout->addWidget(btnSearchByYear);
    searchLayout->addWidget(searchTypeGroup);

    // Стек для разных видов поиска внутри страницы поиска
    QStackedWidget *searchStack = new QStackedWidget();
    searchStack->setObjectName("searchStack");

    // Поиск по названию
    QWidget *titleSearchPage = new QWidget();
    QVBoxLayout *titleSearchLayout = new QVBoxLayout(titleSearchPage);
    QLineEdit *titleInput = new QLineEdit();
    titleInput->setPlaceholderText("Enter film title...");
    titleInput->setObjectName("titleInput");
    QPushButton *btnSearchTitle = new QPushButton("Search");
    QListWidget *titleResults = new QListWidget();
    titleResults->setObjectName("titleResults");
    titleSearchLayout->addWidget(new QLabel("Film title:"));
    titleSearchLayout->addWidget(titleInput);
    titleSearchLayout->addWidget(btnSearchTitle);
    titleSearchLayout->addWidget(titleResults);

    // Поиск по жанру
    QWidget *genreSearchPage = new QWidget();
    QVBoxLayout *genreSearchLayout = new QVBoxLayout(genreSearchPage);
    QComboBox *genreCombo = new QComboBox();
    genreCombo->setObjectName("genreCombo");
    for (const auto& genre : GENRES) {
        genreCombo->addItem(QString::fromStdString(genre));
    }
    QPushButton *btnSearchGenre = new QPushButton("Search");
    QListWidget *genreResults = new QListWidget();
    genreResults->setObjectName("genreResults");
    genreSearchLayout->addWidget(new QLabel("Select genre:"));
    genreSearchLayout->addWidget(genreCombo);
    genreSearchLayout->addWidget(btnSearchGenre);
    genreSearchLayout->addWidget(genreResults);

    // Поиск по году
    QWidget *yearSearchPage = new QWidget();
    QVBoxLayout *yearSearchLayout = new QVBoxLayout(yearSearchPage);
    QLineEdit *yearInput = new QLineEdit();
    yearInput->setPlaceholderText("Enter year (e.g., 2023)...");
    yearInput->setObjectName("yearInput");
    QPushButton *btnSearchYear = new QPushButton("Search");
    QListWidget *yearResults = new QListWidget();
    yearResults->setObjectName("yearResults");
    yearSearchLayout->addWidget(new QLabel("Release year:"));
    yearSearchLayout->addWidget(yearInput);
    yearSearchLayout->addWidget(btnSearchYear);
    yearSearchLayout->addWidget(yearResults);

    searchStack->addWidget(titleSearchPage);
    searchStack->addWidget(genreSearchPage);
    searchStack->addWidget(yearSearchPage);
    searchLayout->addWidget(searchStack);

    QPushButton *btnBackFromSearch = new QPushButton("Back to Main Menu");
    searchLayout->addWidget(btnBackFromSearch);
    connect(btnBackFromSearch, &QPushButton::clicked, this, &MainWindow::handleBackFromSearch);

    // Подключаем кнопки переключения типа поиска
    connect(btnSearchByTitle, &QPushButton::clicked, this, [searchStack]() {
        searchStack->setCurrentIndex(0);
    });
    connect(btnSearchByGenre, &QPushButton::clicked, this, [searchStack]() {
        searchStack->setCurrentIndex(1);
    });
    connect(btnSearchByYear, &QPushButton::clicked, this, [searchStack]() {
        searchStack->setCurrentIndex(2);
    });

    // Подключаем кнопки выполнения поиска
    connect(btnSearchTitle, &QPushButton::clicked, this, [this, titleInput, titleResults]() {
        titleResults->clear();
        QString query = titleInput->text();
        if (query.isEmpty()) return;

        std::string queryLower = toLower(query.toStdString());
        for (auto& film : catalog.getAllFilms()) {
            std::string filmTitleLower = toLower(film.getTitle());
            if (filmTitleLower == queryLower) {
                QString entry = QString("ID: %1 | %2 | Genre: %3 | Year: %4 | Rating: %5 | Access: %6")
                .arg(film.getId())
                    .arg(QString::fromStdString(film.getTitle()))
                    .arg(QString::fromStdString(film.getGenre()))
                    .arg(film.getYear())
                    .arg(film.getRating())
                    .arg(film.isAccessible() ? "open" : "subscription");
                titleResults->addItem(entry);
            }
        }
        if (titleResults->count() == 0) {
            titleResults->addItem("No films found.");
        }
    });

    connect(btnSearchGenre, &QPushButton::clicked, this, [this, genreCombo, genreResults]() {
        genreResults->clear();
        std::string genre = genreCombo->currentText().toStdString();
        auto found = catalog.findFilmsByGenre(genre);
        if (found.empty()) {
            genreResults->addItem("No films found.");
        } else {
            for (auto* film : found) {
                QString entry = QString("ID: %1 | %2 | Year: %3 | Rating: %4 | Access: %5")
                .arg(film->getId())
                    .arg(QString::fromStdString(film->getTitle()))
                    .arg(film->getYear())
                    .arg(film->getRating())
                    .arg(film->isAccessible() ? "open" : "subscription");
                genreResults->addItem(entry);
            }
        }
    });

    connect(btnSearchYear, &QPushButton::clicked, this, [this, yearInput, yearResults]() {
        yearResults->clear();
        bool ok;
        int year = yearInput->text().toInt(&ok);
        if (!ok) {
            yearResults->addItem("Invalid year format.");
            return;
        }
        auto found = catalog.findFilmsByYear(year);
        if (found.empty()) {
            yearResults->addItem("No films found.");
        } else {
            for (auto* film : found) {
                QString entry = QString("ID: %1 | %2 | Genre: %3 | Rating: %4 | Access: %5")
                .arg(film->getId())
                    .arg(QString::fromStdString(film->getTitle()))
                    .arg(QString::fromStdString(film->getGenre()))
                    .arg(film->getRating())
                    .arg(film->isAccessible() ? "open" : "subscription");
                yearResults->addItem(entry);
            }
        }
    });

    stackedWidget->addWidget(searchWidget);

    // ----- Вход пользователя -----
    loginWidget = new QWidget();
    QVBoxLayout *loginLayout = new QVBoxLayout(loginWidget);
    loginLayout->setAlignment(Qt::AlignCenter);

    QLabel *loginTitle = new QLabel("USER LOGIN");
    loginTitle->setAlignment(Qt::AlignCenter);
    loginTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    loginLayout->addWidget(loginTitle);

    QLineEdit *loginInput = new QLineEdit();
    loginInput->setPlaceholderText("Login");
    loginInput->setObjectName("loginInput");
    loginInput->setFixedWidth(300);

    QLineEdit *passwordInput = new QLineEdit();
    passwordInput->setPlaceholderText("Password");
    passwordInput->setEchoMode(QLineEdit::Password);
    passwordInput->setObjectName("passwordInput");
    passwordInput->setFixedWidth(300);

    QPushButton *btnLoginUser = new QPushButton("Log In");
    QPushButton *btnGoRegister = new QPushButton("Register New User");
    QPushButton *btnBackFromLogin = new QPushButton("Back to Main Menu");

    btnLoginUser->setFixedWidth(300);
    btnGoRegister->setFixedWidth(300);
    btnBackFromLogin->setFixedWidth(300);

    loginLayout->addWidget(loginInput, 0, Qt::AlignCenter);
    loginLayout->addWidget(passwordInput, 0, Qt::AlignCenter);
    loginLayout->addWidget(btnLoginUser, 0, Qt::AlignCenter);
    loginLayout->addWidget(btnGoRegister, 0, Qt::AlignCenter);
    loginLayout->addWidget(btnBackFromLogin, 0, Qt::AlignCenter);

    connect(btnBackFromLogin, &QPushButton::clicked, this, &MainWindow::showMainMenu);
    connect(btnGoRegister, &QPushButton::clicked, this, &MainWindow::showRegisterMenu);

    connect(btnLoginUser, &QPushButton::clicked, this, [this, loginInput, passwordInput]() {
        std::string login = loginInput->text().toStdString();
        std::string password = passwordInput->text().toStdString();
        std::string passwordHash = hashString(password);

        for (auto& user : users) {
            user.loginUser(login, passwordHash);
            if (user.isAuthorized()) {
                currentUser = &user;
                QMessageBox::information(this, "Success", "Login successful!");
                showUserMenu();
                return;
            }
        }
        QMessageBox::warning(this, "Error", "Invalid login or password.");
    });

    stackedWidget->addWidget(loginWidget);

    // ----- Регистрация -----
    registerWidget = new QWidget();
    QVBoxLayout *registerLayout = new QVBoxLayout(registerWidget);
    registerLayout->setAlignment(Qt::AlignCenter);

    QLabel *registerTitle = new QLabel("REGISTER");
    registerTitle->setAlignment(Qt::AlignCenter);
    registerTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    registerLayout->addWidget(registerTitle);

    QLineEdit *regLoginInput = new QLineEdit();
    regLoginInput->setPlaceholderText("Login");
    regLoginInput->setObjectName("regLoginInput");
    regLoginInput->setFixedWidth(300);

    QLineEdit *regPasswordInput = new QLineEdit();
    regPasswordInput->setPlaceholderText("Password");
    regPasswordInput->setEchoMode(QLineEdit::Password);
    regPasswordInput->setObjectName("regPasswordInput");
    regPasswordInput->setFixedWidth(300);

    QPushButton *btnRegister = new QPushButton("Register");
    QPushButton *btnBackFromRegister = new QPushButton("Back to Login");

    btnRegister->setFixedWidth(300);
    btnBackFromRegister->setFixedWidth(300);

    registerLayout->addWidget(regLoginInput, 0, Qt::AlignCenter);
    registerLayout->addWidget(regPasswordInput, 0, Qt::AlignCenter);
    registerLayout->addWidget(btnRegister, 0, Qt::AlignCenter);
    registerLayout->addWidget(btnBackFromRegister, 0, Qt::AlignCenter);

    connect(btnBackFromRegister, &QPushButton::clicked, this, &MainWindow::showLoginMenu);

    connect(btnRegister, &QPushButton::clicked, this, [this, regLoginInput, regPasswordInput]() {
        std::string login = regLoginInput->text().toStdString();
        std::string password = regPasswordInput->text().toStdString();

        if (login.empty() || password.empty()) {
            QMessageBox::warning(this, "Error", "Login and password cannot be empty.");
            return;
        }

        for (const auto& user : users) {
            if (user.getLogin() == login) {
                QMessageBox::warning(this, "Error", "A user with this login already exists!");
                return;
            }
        }

        std::string passwordHash = hashString(password);
        users.emplace_back();
        users.back().registerUser(login, passwordHash);
        currentUser = &users.back();

        std::string userDir = "users/" + login;
        std::filesystem::create_directory(userDir);

        saveUsers();

        QMessageBox::information(this, "Success", "Registration successful! You are now logged in.");
        showUserMenu();
    });

    stackedWidget->addWidget(registerWidget);

    // ----- Вход администратора -----
    adminLoginWidget = new QWidget();
    QVBoxLayout *adminLoginLayout = new QVBoxLayout(adminLoginWidget);
    adminLoginLayout->setAlignment(Qt::AlignCenter);

    QLabel *adminTitle = new QLabel("ADMIN LOGIN");
    adminTitle->setAlignment(Qt::AlignCenter);
    adminTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    adminLoginLayout->addWidget(adminTitle);

    QLineEdit *adminPasswordInput = new QLineEdit();
    adminPasswordInput->setPlaceholderText("Admin Password");
    adminPasswordInput->setEchoMode(QLineEdit::Password);
    adminPasswordInput->setObjectName("adminPasswordInput");
    adminPasswordInput->setFixedWidth(300);

    QPushButton *btnAdminLogin = new QPushButton("Log In");
    QPushButton *btnBackFromAdmin = new QPushButton("Back to Main Menu");

    btnAdminLogin->setFixedWidth(300);
    btnBackFromAdmin->setFixedWidth(300);

    adminLoginLayout->addWidget(adminPasswordInput, 0, Qt::AlignCenter);
    adminLoginLayout->addWidget(btnAdminLogin, 0, Qt::AlignCenter);
    adminLoginLayout->addWidget(btnBackFromAdmin, 0, Qt::AlignCenter);

    connect(btnBackFromAdmin, &QPushButton::clicked, this, &MainWindow::showMainMenu);

    connect(btnAdminLogin, &QPushButton::clicked, this, [this, adminPasswordInput]() {
        std::string password = adminPasswordInput->text().toStdString();
        std::string passwordHash = hashString(password);
        if (passwordHash == ADMIN_PASSWORD) {
            QMessageBox::information(this, "Success", "Access granted.");
            adminPasswordInput->clear();
            showAdminMenu();
        } else {
            QMessageBox::warning(this, "Error", "Incorrect password!");
        }
    });

    stackedWidget->addWidget(adminLoginWidget);
    // ==================== МЕНЮ ПОЛЬЗОВАТЕЛЯ ====================
    userMenuWidget = new QWidget();
    QVBoxLayout *userMenuLayout = new QVBoxLayout(userMenuWidget);
    userMenuLayout->setAlignment(Qt::AlignCenter);

    QLabel *userMenuTitle = new QLabel();
    userMenuTitle->setObjectName("userMenuTitle");
    userMenuTitle->setAlignment(Qt::AlignCenter);
    userMenuTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    userMenuLayout->addWidget(userMenuTitle);

    QPushButton *btnUserCatalog = new QPushButton("View Catalog");
    QPushButton *btnUserSearch = new QPushButton("Search Films");
    QPushButton *btnBuySub = new QPushButton("Buy Subscription");
    QPushButton *btnWatch = new QPushButton("Watch a Film");
    QPushButton *btnRate = new QPushButton("Rate a Film");
    QPushButton *btnLogout = new QPushButton("Log out");

    btnUserCatalog->setFixedSize(300, 50);
    btnUserSearch->setFixedSize(300, 50);
    btnBuySub->setFixedSize(300, 50);
    btnWatch->setFixedSize(300, 50);
    btnRate->setFixedSize(300, 50);
    btnLogout->setFixedSize(300, 50);

    userMenuLayout->addWidget(btnUserCatalog, 0, Qt::AlignCenter);
    userMenuLayout->addWidget(btnUserSearch, 0, Qt::AlignCenter);
    userMenuLayout->addWidget(btnBuySub, 0, Qt::AlignCenter);
    userMenuLayout->addWidget(btnWatch, 0, Qt::AlignCenter);
    userMenuLayout->addWidget(btnRate, 0, Qt::AlignCenter);
    userMenuLayout->addWidget(btnLogout, 0, Qt::AlignCenter);

    connect(btnUserCatalog, &QPushButton::clicked, this, [this]() {
        catalogSource = UserMenu;
        showCatalog();
    });
    connect(btnUserSearch, &QPushButton::clicked, this, &MainWindow::showUserSearchMenu);
    connect(btnBuySub, &QPushButton::clicked, this, &MainWindow::showBuySubscription);
    connect(btnWatch, &QPushButton::clicked, this, &MainWindow::showWatchFilm);
    connect(btnRate, &QPushButton::clicked, this, &MainWindow::showRateFilm);
    connect(btnLogout, &QPushButton::clicked, this, &MainWindow::logoutUser);

    stackedWidget->addWidget(userMenuWidget);

    // ==================== ПОКУПКА ПОДПИСКИ ====================
    buySubscriptionWidget = new QWidget();
    QVBoxLayout *buySubLayout = new QVBoxLayout(buySubscriptionWidget);
    buySubLayout->setAlignment(Qt::AlignCenter);

    QLabel *buySubTitle = new QLabel("BUY SUBSCRIPTION");
    buySubTitle->setAlignment(Qt::AlignCenter);
    buySubTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    buySubLayout->addWidget(buySubTitle);

    QComboBox *periodCombo = new QComboBox();
    periodCombo->setObjectName("periodCombo");
    periodCombo->addItem("1 month (30 days)", 1);
    periodCombo->addItem("6 months (180 days)", 6);
    periodCombo->addItem("1 year (365 days)", 12);
    periodCombo->setFixedWidth(300);

    QLineEdit *activationCodeInput = new QLineEdit();
    activationCodeInput->setObjectName("activationCodeInput");
    activationCodeInput->setPlaceholderText("Enter activation code (6 digits)");
    activationCodeInput->setFixedWidth(300);

    QPushButton *btnConfirmBuy = new QPushButton("Activate Subscription");
    QPushButton *btnBackFromBuy = new QPushButton("Back to User Menu");

    btnConfirmBuy->setFixedWidth(300);
    btnBackFromBuy->setFixedWidth(300);

    buySubLayout->addWidget(periodCombo, 0, Qt::AlignCenter);
    buySubLayout->addWidget(activationCodeInput, 0, Qt::AlignCenter);
    buySubLayout->addWidget(btnConfirmBuy, 0, Qt::AlignCenter);
    buySubLayout->addWidget(btnBackFromBuy, 0, Qt::AlignCenter);

    connect(btnBackFromBuy, &QPushButton::clicked, this, &MainWindow::showUserMenu);

    connect(btnConfirmBuy, &QPushButton::clicked, this, [this, periodCombo, activationCodeInput]() {
        int months = periodCombo->currentData().toInt();
        int choice = (months == 1) ? 1 : ((months == 6) ? 2 : 3);

        std::string code = activationCodeInput->text().toStdString();
        if (code.length() != 6) {
            QMessageBox::warning(this, "Error", "Activation code must be 6 digits.");
            return;
        }

        auto codes = loadPurchaseCodes();
        std::string codeHash = hashString(code);

        bool found = false;
        for (auto it = codes.begin(); it != codes.end(); ++it) {
            if (it->first == codeHash && it->second == choice) {
                codes.erase(it);
                savePurchaseCodes(codes);
                found = true;
                break;
            }
        }

        if (!found) {
            QMessageBox::warning(this, "Error", "Invalid activation code or it doesn't match the selected period.");
            return;
        }

        currentUser->buySubscription(months);
        saveUsers();
        activationCodeInput->clear();
        QMessageBox::information(this, "Success",
                                 QString("Subscription purchased for %1!").arg(periodCombo->currentText()));
    });

    stackedWidget->addWidget(buySubscriptionWidget);

    // ==================== ПРОСМОТР ФИЛЬМА ====================
    watchFilmWidget = new QWidget();
    QVBoxLayout *watchFilmLayout = new QVBoxLayout(watchFilmWidget);
    watchFilmLayout->setAlignment(Qt::AlignCenter);

    QLabel *watchTitle = new QLabel("WATCH A FILM");
    watchTitle->setAlignment(Qt::AlignCenter);
    watchTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    watchFilmLayout->addWidget(watchTitle);

    QLineEdit *watchFilmInput = new QLineEdit();
    watchFilmInput->setObjectName("watchFilmInput");
    watchFilmInput->setPlaceholderText("Enter film title...");
    watchFilmInput->setFixedWidth(400);

    QPushButton *btnSearchFilm = new QPushButton("Search");
    QListWidget *watchResults = new QListWidget();
    watchResults->setObjectName("watchResults");

    QPushButton *btnWatchSelected = new QPushButton("Watch Selected Film");
    btnWatchSelected->setObjectName("btnWatchSelected");
    QPushButton *btnBackFromWatch = new QPushButton("Back to User Menu");

    btnSearchFilm->setFixedWidth(400);
    btnWatchSelected->setFixedWidth(400);
    btnBackFromWatch->setFixedWidth(400);

    watchFilmLayout->addWidget(watchFilmInput, 0, Qt::AlignCenter);
    watchFilmLayout->addWidget(btnSearchFilm, 0, Qt::AlignCenter);
    watchFilmLayout->addWidget(watchResults);
    watchFilmLayout->addWidget(btnWatchSelected, 0, Qt::AlignCenter);
    watchFilmLayout->addWidget(btnBackFromWatch, 0, Qt::AlignCenter);

    connect(btnBackFromWatch, &QPushButton::clicked, this, &MainWindow::showUserMenu);

    connect(btnSearchFilm, &QPushButton::clicked, this, [this, watchFilmInput, watchResults]() {
        watchResults->clear();
        QString query = watchFilmInput->text();
        if (query.isEmpty()) return;

        auto found = catalog.findFilms(query.toStdString());
        if (found.empty()) {
            watchResults->addItem("Film not found.");
        } else {
            for (size_t i = 0; i < found.size(); ++i) {
                QString entry = QString("%1. ID: %2 | Genre: %3 | Year: %4 | Rating: %5 | Access: %6")
                .arg(i + 1)
                    .arg(found[i]->getId())
                    .arg(QString::fromStdString(found[i]->getGenre()))
                    .arg(found[i]->getYear())
                    .arg(found[i]->getRating())
                    .arg(found[i]->isAccessible() ? "open" : "subscription");
                watchResults->addItem(entry);
            }
        }
    });

    connect(btnWatchSelected, &QPushButton::clicked, this, [this, watchFilmInput, watchResults]() {
        int row = watchResults->currentRow();
        if (row < 0) {
            QMessageBox::warning(this, "Error", "Please select a film from the list.");
            return;
        }

        auto found = catalog.findFilms(watchFilmInput->text().toStdString());
        if (row >= (int)found.size()) return;

        Film* selected = found[row];

        if (!selected->isAccessible() && !currentUser->hasSubscription()) {
            QMessageBox::warning(this, "Error", "Film is unavailable. Subscription required.");
            return;
        }

        std::string sourcePath = selected->getMetadata();
        std::string userDir = "users/" + currentUser->getLogin();
        std::string fileName = std::filesystem::path(sourcePath).filename().string();
        std::string destPath = userDir + "/" + fileName;

        try {
            std::filesystem::copy(sourcePath, destPath,
                                  std::filesystem::copy_options::overwrite_existing);
            QString msg = QString("Film copied to your folder:\n%1").arg(QString::fromStdString(destPath));
            if (!selected->isAccessible()) {
                msg += "\n(subscription access)";
            }
            QMessageBox::information(this, "Success", msg);
        } catch (const std::filesystem::filesystem_error& e) {
            QMessageBox::warning(this, "Error",
                                 QString("Could not copy film file.\n%1").arg(e.what()));
        }
    });

    stackedWidget->addWidget(watchFilmWidget);

    // ==================== ОЦЕНКА ФИЛЬМА ====================
    rateFilmWidget = new QWidget();
    QVBoxLayout *rateFilmLayout = new QVBoxLayout(rateFilmWidget);
    rateFilmLayout->setAlignment(Qt::AlignCenter);

    QLabel *rateTitle = new QLabel("RATE A FILM");
    rateTitle->setAlignment(Qt::AlignCenter);
    rateTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    rateFilmLayout->addWidget(rateTitle);

    QLineEdit *rateFilmInput = new QLineEdit();
    rateFilmInput->setObjectName("rateFilmInput");
    rateFilmInput->setPlaceholderText("Enter film title...");
    rateFilmInput->setFixedWidth(400);

    QPushButton *btnRateSearch = new QPushButton("Search");
    QListWidget *rateResults = new QListWidget();
    rateResults->setObjectName("rateResults");

    QComboBox *scoreCombo = new QComboBox();
    scoreCombo->setObjectName("scoreCombo");
    for (int i = 1; i <= 10; ++i) {
        scoreCombo->addItem(QString::number(i), i);
    }
    scoreCombo->setFixedWidth(100);

    QTextEdit *reviewText = new QTextEdit();
    reviewText->setObjectName("reviewText");
    reviewText->setPlaceholderText("Write your review (max 500 characters, optional)...");
    reviewText->setMaximumHeight(150);
    reviewText->setFixedWidth(400);

    QPushButton *btnSubmitReview = new QPushButton("Submit Review");
    QPushButton *btnBackFromRate = new QPushButton("Back to User Menu");

    btnRateSearch->setFixedWidth(400);
    btnSubmitReview->setFixedWidth(400);
    btnBackFromRate->setFixedWidth(400);

    rateFilmLayout->addWidget(rateFilmInput, 0, Qt::AlignCenter);
    rateFilmLayout->addWidget(btnRateSearch, 0, Qt::AlignCenter);
    rateFilmLayout->addWidget(rateResults);
    rateFilmLayout->addWidget(new QLabel("Your rating (1-10):"), 0, Qt::AlignCenter);
    rateFilmLayout->addWidget(scoreCombo, 0, Qt::AlignCenter);
    rateFilmLayout->addWidget(new QLabel("Your review (optional):"), 0, Qt::AlignCenter);
    rateFilmLayout->addWidget(reviewText, 0, Qt::AlignCenter);
    rateFilmLayout->addWidget(btnSubmitReview, 0, Qt::AlignCenter);
    rateFilmLayout->addWidget(btnBackFromRate, 0, Qt::AlignCenter);

    connect(btnBackFromRate, &QPushButton::clicked, this, &MainWindow::showUserMenu);

    connect(btnRateSearch, &QPushButton::clicked, this, [this, rateFilmInput, rateResults]() {
        rateResults->clear();
        QString query = rateFilmInput->text();
        if (query.isEmpty()) return;

        auto found = catalog.findFilms(query.toStdString());
        if (found.empty()) {
            rateResults->addItem("Film not found.");
        } else {
            for (size_t i = 0; i < found.size(); ++i) {
                QString entry = QString("%1. ID: %2 | Genre: %3 | Year: %4 | Rating: %5")
                .arg(i + 1)
                    .arg(found[i]->getId())
                    .arg(QString::fromStdString(found[i]->getGenre()))
                    .arg(found[i]->getYear())
                    .arg(found[i]->getRating());
                rateResults->addItem(entry);
            }
        }
    });

    connect(btnSubmitReview, &QPushButton::clicked, this, [this, rateFilmInput, rateResults, scoreCombo, reviewText]() {
        int row = rateResults->currentRow();
        if (row < 0) {
            QMessageBox::warning(this, "Error", "Please select a film from the list.");
            return;
        }

        auto found = catalog.findFilms(rateFilmInput->text().toStdString());
        if (row >= (int)found.size()) return;

        Film* selected = found[row];
        int score = scoreCombo->currentData().toInt();
        std::string text = reviewText->toPlainText().toStdString();

        // Проверяем, не оставлял ли уже отзыв
        for (const auto& review : reviews) {
            if (review.getFilmId() == selected->getId() &&
                review.getAuthorLogin() == currentUser->getLogin()) {
                QMessageBox::warning(this, "Error", "You have already reviewed this film!");
                return;
            }
        }

        // Обрезаем текст до 500 символов
        if (text.length() > 500) {
            text = text.substr(0, 500);
        }

        currentUser->rateFilm(catalog, reviews, selected->getTitle(), selected->getId(), score, text);
        QMessageBox::information(this, "Success",
                                 QString("Review added! Film rating updated to %1").arg(selected->getRating()));

        rateResults->clear();
        rateFilmInput->clear();
        reviewText->clear();
    });

    stackedWidget->addWidget(rateFilmWidget);
    // ==================== МЕНЮ АДМИНИСТРАТОРА ====================
    adminMenuWidget = new QWidget();
    QVBoxLayout *adminMenuLayout = new QVBoxLayout(adminMenuWidget);
    adminMenuLayout->setAlignment(Qt::AlignCenter);

    QLabel *adminMenuTitle = new QLabel("ADMIN MENU");
    adminMenuTitle->setAlignment(Qt::AlignCenter);
    adminMenuTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    adminMenuLayout->addWidget(adminMenuTitle);

    QPushButton *btnAdminCatalog = new QPushButton("View Catalog");
    QPushButton *btnAdminSearch = new QPushButton("Search Films");
    QPushButton *btnAddFilm = new QPushButton("Add Film");
    QPushButton *btnRemoveFilm = new QPushButton("Remove Film");
    QPushButton *btnChangeAccess = new QPushButton("Change Film Access");
    QPushButton *btnAdminLogout = new QPushButton("Back to Main Menu");

    btnAdminCatalog->setFixedSize(300, 50);
    btnAdminSearch->setFixedSize(300, 50);
    btnAddFilm->setFixedSize(300, 50);
    btnRemoveFilm->setFixedSize(300, 50);
    btnChangeAccess->setFixedSize(300, 50);
    btnAdminLogout->setFixedSize(300, 50);

    adminMenuLayout->addWidget(btnAdminCatalog, 0, Qt::AlignCenter);
    adminMenuLayout->addWidget(btnAdminSearch, 0, Qt::AlignCenter);
    adminMenuLayout->addWidget(btnAddFilm, 0, Qt::AlignCenter);
    adminMenuLayout->addWidget(btnRemoveFilm, 0, Qt::AlignCenter);
    adminMenuLayout->addWidget(btnChangeAccess, 0, Qt::AlignCenter);
    adminMenuLayout->addWidget(btnAdminLogout, 0, Qt::AlignCenter);

    connect(btnAdminCatalog, &QPushButton::clicked, this, [this]() {
        catalogSource = AdminMenu;
        showCatalog();
    });
    connect(btnAdminSearch, &QPushButton::clicked, this, [this]() {
        searchSource = AdminMenu;
        showSearchMenu();
    });
    connect(btnAddFilm, &QPushButton::clicked, this, &MainWindow::showAddFilm);
    connect(btnRemoveFilm, &QPushButton::clicked, this, &MainWindow::showRemoveFilm);
    connect(btnChangeAccess, &QPushButton::clicked, this, &MainWindow::showChangeFilmAccess);
    connect(btnAdminLogout, &QPushButton::clicked, this, &MainWindow::showMainMenu);

    stackedWidget->addWidget(adminMenuWidget);

    // ==================== ДОБАВЛЕНИЕ ФИЛЬМА ====================
    addFilmWidget = new QWidget();
    QVBoxLayout *addFilmLayout = new QVBoxLayout(addFilmWidget);
    addFilmLayout->setAlignment(Qt::AlignCenter);

    QLabel *addFilmTitle = new QLabel("ADD FILM");
    addFilmTitle->setAlignment(Qt::AlignCenter);
    addFilmTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    addFilmLayout->addWidget(addFilmTitle);

    QLineEdit *addTitleInput = new QLineEdit();
    addTitleInput->setObjectName("addTitleInput");
    addTitleInput->setPlaceholderText("Title");
    addTitleInput->setFixedWidth(400);

    QComboBox *addGenreCombo = new QComboBox();
    addGenreCombo->setObjectName("addGenreCombo");
    for (const auto& genre : GENRES) {
        addGenreCombo->addItem(QString::fromStdString(genre));
    }
    addGenreCombo->setFixedWidth(400);

    QLineEdit *addYearInput = new QLineEdit();
    addYearInput->setObjectName("addYearInput");
    addYearInput->setPlaceholderText("Release year (1900-2026)");
    addYearInput->setFixedWidth(400);

    QLineEdit *addIsanInput = new QLineEdit();
    addIsanInput->setObjectName("addIsanInput");
    addIsanInput->setPlaceholderText("ISAN (e.g., 0000-0000-0000-0000-X)");
    addIsanInput->setFixedWidth(400);

    QLineEdit *addMetadataInput = new QLineEdit();
    addMetadataInput->setObjectName("addMetadataInput");
    addMetadataInput->setPlaceholderText("File path (metadata)");
    addMetadataInput->setFixedWidth(400);

    QPushButton *btnConfirmAdd = new QPushButton("Add Film");
    QPushButton *btnBackFromAdd = new QPushButton("Back to Admin Menu");

    btnConfirmAdd->setFixedWidth(400);
    btnBackFromAdd->setFixedWidth(400);

    addFilmLayout->addWidget(addTitleInput, 0, Qt::AlignCenter);
    addFilmLayout->addWidget(addGenreCombo, 0, Qt::AlignCenter);
    addFilmLayout->addWidget(addYearInput, 0, Qt::AlignCenter);
    addFilmLayout->addWidget(addIsanInput, 0, Qt::AlignCenter);
    addFilmLayout->addWidget(addMetadataInput, 0, Qt::AlignCenter);
    addFilmLayout->addWidget(btnConfirmAdd, 0, Qt::AlignCenter);
    addFilmLayout->addWidget(btnBackFromAdd, 0, Qt::AlignCenter);

    connect(btnBackFromAdd, &QPushButton::clicked, this, &MainWindow::showAdminMenu);

    connect(btnConfirmAdd, &QPushButton::clicked, this, [this, addTitleInput, addGenreCombo, addYearInput, addIsanInput, addMetadataInput]() {
        std::string title = addTitleInput->text().toStdString();
        std::string genre = addGenreCombo->currentText().toStdString();
        std::string yearStr = addYearInput->text().toStdString();
        std::string isan = addIsanInput->text().toStdString();
        std::string metadata = addMetadataInput->text().toStdString();

        // Проверки
        if (title.empty() || metadata.empty() || isan.empty()) {
            QMessageBox::warning(this, "Error", "All fields must be filled.");
            return;
        }

        bool ok;
        int year = QString::fromStdString(yearStr).toInt(&ok);
        if (!ok || year < 1900 || year > 2026) {
            QMessageBox::warning(this, "Error", "Invalid year. Must be between 1900 and 2026.");
            return;
        }

        if (catalog.findFilmByIsan(isan) != nullptr) {
            QMessageBox::warning(this, "Error", "A film with this ISAN already exists!");
            return;
        }

        admin.addFilm(catalog, title, genre, year, metadata, isan);
        saveFilms();

        QMessageBox::information(this, "Success",
                                 QString("Film added! ID: %1").arg(catalog.getAllFilms().size()));

        addTitleInput->clear();
        addYearInput->clear();
        addIsanInput->clear();
        addMetadataInput->clear();
    });

    stackedWidget->addWidget(addFilmWidget);

    // ==================== УДАЛЕНИЕ ФИЛЬМА ====================
    removeFilmWidget = new QWidget();
    QVBoxLayout *removeFilmLayout = new QVBoxLayout(removeFilmWidget);
    removeFilmLayout->setAlignment(Qt::AlignCenter);

    QLabel *removeFilmTitle = new QLabel("REMOVE FILM");
    removeFilmTitle->setAlignment(Qt::AlignCenter);
    removeFilmTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    removeFilmLayout->addWidget(removeFilmTitle);

    QLineEdit *removeTitleInput = new QLineEdit();
    removeTitleInput->setObjectName("removeTitleInput");
    removeTitleInput->setPlaceholderText("Enter film title...");
    removeTitleInput->setFixedWidth(400);

    QPushButton *btnRemoveSearch = new QPushButton("Search");
    QListWidget *removeResults = new QListWidget();
    removeResults->setObjectName("removeResults");

    QPushButton *btnConfirmRemove = new QPushButton("Remove Selected Film");
    QPushButton *btnBackFromRemove = new QPushButton("Back to Admin Menu");

    btnRemoveSearch->setFixedWidth(400);
    btnConfirmRemove->setFixedWidth(400);
    btnBackFromRemove->setFixedWidth(400);

    removeFilmLayout->addWidget(removeTitleInput, 0, Qt::AlignCenter);
    removeFilmLayout->addWidget(btnRemoveSearch, 0, Qt::AlignCenter);
    removeFilmLayout->addWidget(removeResults);
    removeFilmLayout->addWidget(btnConfirmRemove, 0, Qt::AlignCenter);
    removeFilmLayout->addWidget(btnBackFromRemove, 0, Qt::AlignCenter);

    connect(btnBackFromRemove, &QPushButton::clicked, this, &MainWindow::showAdminMenu);

    connect(btnRemoveSearch, &QPushButton::clicked, this, [this, removeTitleInput, removeResults]() {
        removeResults->clear();
        QString query = removeTitleInput->text();
        if (query.isEmpty()) return;

        auto found = catalog.findFilms(query.toStdString());
        if (found.empty()) {
            removeResults->addItem("Film not found.");
        } else {
            for (size_t i = 0; i < found.size(); ++i) {
                QString entry = QString("%1. ID: %2 | Genre: %3 | Year: %4 | Rating: %5")
                .arg(i + 1)
                    .arg(found[i]->getId())
                    .arg(QString::fromStdString(found[i]->getGenre()))
                    .arg(found[i]->getYear())
                    .arg(found[i]->getRating());
                removeResults->addItem(entry);
            }
        }
    });

    connect(btnConfirmRemove, &QPushButton::clicked, this, [this, removeTitleInput, removeResults]() {
        int row = removeResults->currentRow();
        if (row < 0) {
            QMessageBox::warning(this, "Error", "Please select a film from the list.");
            return;
        }

        auto found = catalog.findFilms(removeTitleInput->text().toStdString());
        if (row >= (int)found.size()) return;

        int idToRemove = found[row]->getId();
        admin.removeFilm(catalog, found[row]->getTitle(), idToRemove);
        saveFilms();

        QMessageBox::information(this, "Success", "Film removed.");
        removeResults->clear();
        removeTitleInput->clear();
    });

    stackedWidget->addWidget(removeFilmWidget);

    // ==================== ИЗМЕНЕНИЕ ДОСТУПА ====================
    changeAccessWidget = new QWidget();
    QVBoxLayout *changeAccessLayout = new QVBoxLayout(changeAccessWidget);
    changeAccessLayout->setAlignment(Qt::AlignCenter);

    QLabel *changeAccessTitle = new QLabel("CHANGE FILM ACCESS");
    changeAccessTitle->setAlignment(Qt::AlignCenter);
    changeAccessTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    changeAccessLayout->addWidget(changeAccessTitle);

    QLineEdit *accessTitleInput = new QLineEdit();
    accessTitleInput->setObjectName("accessTitleInput");
    accessTitleInput->setPlaceholderText("Enter film title...");
    accessTitleInput->setFixedWidth(400);

    QPushButton *btnAccessSearch = new QPushButton("Search");
    QListWidget *accessResults = new QListWidget();
    accessResults->setObjectName("accessResults");

    QComboBox *accessCombo = new QComboBox();
    accessCombo->setObjectName("accessCombo");
    accessCombo->addItem("Open (everyone)", true);
    accessCombo->addItem("Subscription only", false);
    accessCombo->setFixedWidth(300);

    QPushButton *btnConfirmAccess = new QPushButton("Change Access");
    QPushButton *btnBackFromAccess = new QPushButton("Back to Admin Menu");

    btnAccessSearch->setFixedWidth(400);
    btnConfirmAccess->setFixedWidth(400);
    btnBackFromAccess->setFixedWidth(400);

    changeAccessLayout->addWidget(accessTitleInput, 0, Qt::AlignCenter);
    changeAccessLayout->addWidget(btnAccessSearch, 0, Qt::AlignCenter);
    changeAccessLayout->addWidget(accessResults);
    changeAccessLayout->addWidget(new QLabel("New access level:"), 0, Qt::AlignCenter);
    changeAccessLayout->addWidget(accessCombo, 0, Qt::AlignCenter);
    changeAccessLayout->addWidget(btnConfirmAccess, 0, Qt::AlignCenter);
    changeAccessLayout->addWidget(btnBackFromAccess, 0, Qt::AlignCenter);

    connect(btnBackFromAccess, &QPushButton::clicked, this, &MainWindow::showAdminMenu);

    connect(btnAccessSearch, &QPushButton::clicked, this, [this, accessTitleInput, accessResults]() {
        accessResults->clear();
        QString query = accessTitleInput->text();
        if (query.isEmpty()) return;

        auto found = catalog.findFilms(query.toStdString());
        if (found.empty()) {
            accessResults->addItem("Film not found.");
        } else {
            for (size_t i = 0; i < found.size(); ++i) {
                QString entry = QString("%1. ID: %2 | Genre: %3 | Year: %4 | Current Access: %5")
                .arg(i + 1)
                    .arg(found[i]->getId())
                    .arg(QString::fromStdString(found[i]->getGenre()))
                    .arg(found[i]->getYear())
                    .arg(found[i]->isAccessible() ? "open" : "subscription");
                accessResults->addItem(entry);
            }
        }
    });

    connect(btnConfirmAccess, &QPushButton::clicked, this, [this, accessTitleInput, accessResults, accessCombo]() {
        int row = accessResults->currentRow();
        if (row < 0) {
            QMessageBox::warning(this, "Error", "Please select a film from the list.");
            return;
        }

        auto found = catalog.findFilms(accessTitleInput->text().toStdString());
        if (row >= (int)found.size()) return;

        bool newAccess = accessCombo->currentData().toBool();
        admin.changeFilmAccess(catalog, found[row]->getTitle(), found[row]->getId(), newAccess);
        saveFilms();

        QMessageBox::information(this, "Success",
                                 QString("Access to \"%1\" (ID: %2) has been changed.")
                                     .arg(QString::fromStdString(found[row]->getTitle()))
                                     .arg(found[row]->getId()));

        accessResults->clear();
        accessTitleInput->clear();
    });

    stackedWidget->addWidget(changeAccessWidget);
    // ==================== ПОИСК ДЛЯ ПОЛЬЗОВАТЕЛЯ ====================
    userSearchWidget = new QWidget();
    QVBoxLayout *userSearchOuterLayout = new QVBoxLayout(userSearchWidget);

    QLabel *userSearchTitle = new QLabel("SEARCH FILMS");
    userSearchTitle->setAlignment(Qt::AlignCenter);
    userSearchTitle->setStyleSheet("font-size: 22px; font-weight: bold;");
    userSearchOuterLayout->addWidget(userSearchTitle);

    // Выбор типа поиска
    QGroupBox *userSearchTypeGroup = new QGroupBox("Search by:");
    QHBoxLayout *userSearchTypeLayout = new QHBoxLayout(userSearchTypeGroup);

    QPushButton *btnUserSearchByTitle = new QPushButton("Title");
    QPushButton *btnUserSearchByGenre = new QPushButton("Genre");
    QPushButton *btnUserSearchByYear = new QPushButton("Year");

    btnUserSearchByTitle->setCheckable(true);
    btnUserSearchByGenre->setCheckable(true);
    btnUserSearchByYear->setCheckable(true);
    btnUserSearchByTitle->setChecked(true);

    userSearchTypeLayout->addWidget(btnUserSearchByTitle);
    userSearchTypeLayout->addWidget(btnUserSearchByGenre);
    userSearchTypeLayout->addWidget(btnUserSearchByYear);
    userSearchOuterLayout->addWidget(userSearchTypeGroup);

    // Стек для разных видов поиска
    QStackedWidget *userSearchStack = new QStackedWidget();
    userSearchStack->setObjectName("userSearchStack");

    // --- Поиск по названию ---
    QWidget *userTitlePage = new QWidget();
    QVBoxLayout *userTitleLayout = new QVBoxLayout(userTitlePage);
    QHBoxLayout *userTitleInputLayout = new QHBoxLayout();
    QLineEdit *userTitleInput = new QLineEdit();
    userTitleInput->setObjectName("userTitleInput");
    userTitleInput->setPlaceholderText("Enter film title...");
    QPushButton *btnUserTitleSearch = new QPushButton("Search");
    userTitleInputLayout->addWidget(userTitleInput);
    userTitleInputLayout->addWidget(btnUserTitleSearch);
    userTitleLayout->addLayout(userTitleInputLayout);
    userSearchStack->addWidget(userTitlePage);

    // --- Поиск по жанру ---
    QWidget *userGenrePage = new QWidget();
    QVBoxLayout *userGenreLayout = new QVBoxLayout(userGenrePage);
    QHBoxLayout *userGenreInputLayout = new QHBoxLayout();
    QComboBox *userGenreCombo = new QComboBox();
    userGenreCombo->setObjectName("userGenreCombo");
    for (const auto& genre : GENRES) {
        userGenreCombo->addItem(QString::fromStdString(genre));
    }
    QPushButton *btnUserGenreSearch = new QPushButton("Search");
    userGenreInputLayout->addWidget(userGenreCombo);
    userGenreInputLayout->addWidget(btnUserGenreSearch);
    userGenreLayout->addLayout(userGenreInputLayout);
    userSearchStack->addWidget(userGenrePage);

    // --- Поиск по году ---
    QWidget *userYearPage = new QWidget();
    QVBoxLayout *userYearLayout = new QVBoxLayout(userYearPage);
    QHBoxLayout *userYearInputLayout = new QHBoxLayout();
    QLineEdit *userYearInput = new QLineEdit();
    userYearInput->setObjectName("userYearInput");
    userYearInput->setPlaceholderText("Enter year (e.g., 2023)...");
    QPushButton *btnUserYearSearch = new QPushButton("Search");
    userYearInputLayout->addWidget(userYearInput);
    userYearInputLayout->addWidget(btnUserYearSearch);
    userYearLayout->addLayout(userYearInputLayout);
    userSearchStack->addWidget(userYearPage);

    userSearchOuterLayout->addWidget(userSearchStack);

    // Основная область: результаты слева, детали справа
    QHBoxLayout *resultsAndDetailsLayout = new QHBoxLayout();

    // Левая часть — список результатов
    QVBoxLayout *leftLayout = new QVBoxLayout();
    QLabel *resultsLabel = new QLabel("Search results:");
    resultsLabel->setStyleSheet("font-weight: bold;");
    QListWidget *userSearchResults = new QListWidget();
    userSearchResults->setObjectName("userSearchResults");
    userSearchResults->setFixedWidth(350);
    leftLayout->addWidget(resultsLabel);
    leftLayout->addWidget(userSearchResults);

    // Правая часть — детали выбранного фильма
    QVBoxLayout *rightLayout = new QVBoxLayout();
    QLabel *detailsLabel = new QLabel("Film details:");
    detailsLabel->setStyleSheet("font-weight: bold;");

    QLabel *detailTitle = new QLabel();
    detailTitle->setObjectName("detailTitle");
    detailTitle->setStyleSheet("font-size: 16px; font-weight: bold;");
    detailTitle->setWordWrap(true);

    QLabel *detailYear = new QLabel();
    detailYear->setObjectName("detailYear");

    QLabel *detailRating = new QLabel();
    detailRating->setObjectName("detailRating");

    QLabel *detailGenre = new QLabel();
    detailGenre->setObjectName("detailGenre");
    detailGenre->setWordWrap(true);

    QLabel *detailAccess = new QLabel();
    detailAccess->setObjectName("detailAccess");

    QPushButton *btnWatchFromSearch = new QPushButton("Watch Film");
    btnWatchFromSearch->setObjectName("btnWatchFromSearch");
    btnWatchFromSearch->setEnabled(false);  // изначально неактивна, пока фильм не выбран
    btnWatchFromSearch->setFixedWidth(200);

    rightLayout->addSpacing(15);
    rightLayout->addWidget(btnWatchFromSearch, 0, Qt::AlignLeft);
    rightLayout->addStretch();

    rightLayout->addWidget(detailsLabel);
    rightLayout->addWidget(detailTitle);
    rightLayout->addWidget(detailYear);
    rightLayout->addWidget(detailRating);
    rightLayout->addWidget(detailGenre);
    rightLayout->addWidget(detailAccess);
    rightLayout->addStretch();

    resultsAndDetailsLayout->addLayout(leftLayout);
    resultsAndDetailsLayout->addLayout(rightLayout, 1);
    userSearchOuterLayout->addLayout(resultsAndDetailsLayout);

    QPushButton *btnBackFromUserSearch = new QPushButton("Back to User Menu");
    userSearchOuterLayout->addWidget(btnBackFromUserSearch);
    connect(btnBackFromUserSearch, &QPushButton::clicked, this, &MainWindow::showUserMenu);

    // Переключение типа поиска (делаем кнопки взаимоисключающими)
    auto uncheckAllSearchButtons = [btnUserSearchByTitle, btnUserSearchByGenre, btnUserSearchByYear]() {
        btnUserSearchByTitle->setChecked(false);
        btnUserSearchByGenre->setChecked(false);
        btnUserSearchByYear->setChecked(false);
    };

    connect(btnUserSearchByTitle, &QPushButton::clicked, this, [=]() {
        uncheckAllSearchButtons();
        btnUserSearchByTitle->setChecked(true);
        userSearchStack->setCurrentIndex(0);
    });
    connect(btnUserSearchByGenre, &QPushButton::clicked, this, [=]() {
        uncheckAllSearchButtons();
        btnUserSearchByGenre->setChecked(true);
        userSearchStack->setCurrentIndex(1);
    });
    connect(btnUserSearchByYear, &QPushButton::clicked, this, [=]() {
        uncheckAllSearchButtons();
        btnUserSearchByYear->setChecked(true);
        userSearchStack->setCurrentIndex(2);
    });

    // Функция для отображения деталей фильма
    auto showFilmDetails = [this, detailTitle, detailYear, detailRating, detailGenre, detailAccess]
        (Film* film) {
            if (!film) {
                detailTitle->clear();
                detailYear->clear();
                detailRating->clear();
                detailGenre->clear();
                detailAccess->clear();
                QPushButton *btnWatch = userSearchWidget->findChild<QPushButton*>("btnWatchFromSearch");
                if (btnWatch) btnWatch->setEnabled(false);
                return;
            }
            detailTitle->setText(QString("Title: %1").arg(QString::fromStdString(film->getTitle())));
            detailYear->setText(QString("Year: %1").arg(film->getYear()));
            detailRating->setText(QString("Rating: %1 / 10").arg(film->getRating()));
            detailGenre->setText(QString("Genre: %1").arg(QString::fromStdString(film->getGenre())));
            detailAccess->setText(QString("Access: %1").arg(film->isAccessible() ? "Open" : "Subscription"));

            QPushButton *btnWatch = userSearchWidget->findChild<QPushButton*>("btnWatchFromSearch");
            if (btnWatch) btnWatch->setEnabled(true);
        };

    // Обработчик клика по результату — показываем детали
    connect(userSearchResults, &QListWidget::currentRowChanged, this,
            [this, userSearchResults, showFilmDetails](int row) {
                if (row < 0) {
                    showFilmDetails(nullptr);
                    return;
                }
                QListWidgetItem *item = userSearchResults->item(row);
                if (!item) return;
                QVariant filmId = item->data(Qt::UserRole);
                if (!filmId.isValid()) return;
                Film* film = catalog.getFilmById(filmId.toInt());
                showFilmDetails(film);
            });

    connect(btnWatchFromSearch, &QPushButton::clicked, this, [this, userSearchResults]() {
        int row = userSearchResults->currentRow();
        if (row < 0) return;

        QListWidgetItem *item = userSearchResults->item(row);
        if (!item) return;

        QVariant filmId = item->data(Qt::UserRole);
        if (!filmId.isValid()) return;

        Film* selected = catalog.getFilmById(filmId.toInt());
        if (!selected) return;

        // Проверка доступа
        if (!selected->isAccessible() && !currentUser->hasSubscription()) {
            QMessageBox::warning(this, "Access Denied",
                                 "This film requires a subscription.\nPlease buy a subscription first.");
            return;
        }

        // Копирование файла
        std::string sourcePath = selected->getMetadata();
        std::string userDir = "users/" + currentUser->getLogin();
        std::string fileName = std::filesystem::path(sourcePath).filename().string();
        std::string destPath = userDir + "/" + fileName;

        if (std::filesystem::exists(destPath)) {
            QMessageBox::information(this, "Already Downloaded",
                                     QString("You already have this film in your folder:\n%1").arg(QString::fromStdString(destPath)));
            return;
        }

        try {
            std::filesystem::copy(sourcePath, destPath,
                                  std::filesystem::copy_options::overwrite_existing);
            QString msg = QString("Film copied to your folder:\n%1").arg(QString::fromStdString(destPath));
            if (!selected->isAccessible()) {
                msg += "\n(subscription access)";
            }
            QMessageBox::information(this, "Success", msg);
        } catch (const std::filesystem::filesystem_error& e) {
            QMessageBox::warning(this, "Error",
                                 QString("Could not copy film file.\n%1").arg(e.what()));
        }
    });

    // Функция для заполнения результатов (общая для всех типов поиска)
    auto fillUserSearchResults = [this, userSearchResults, showFilmDetails]
        (const std::vector<Film*>& found) {
            userSearchResults->clear();
            showFilmDetails(nullptr);
            if (found.empty()) {
                QListWidgetItem *emptyItem = new QListWidgetItem("No films found.");
                emptyItem->setData(Qt::UserRole, QVariant());  // невалидный id
                userSearchResults->addItem(emptyItem);
            } else {
                for (size_t i = 0; i < found.size(); ++i) {
                    QString entry = QString("%1. %2 (%3)")
                    .arg(i + 1)
                        .arg(QString::fromStdString(found[i]->getTitle()))
                        .arg(found[i]->getYear());
                    QListWidgetItem *item = new QListWidgetItem(entry);
                    item->setData(Qt::UserRole, found[i]->getId());
                    userSearchResults->addItem(item);
                }
            }
        };

    // Подключаем поиск по названию
    connect(btnUserTitleSearch, &QPushButton::clicked, this, [this, userTitleInput, fillUserSearchResults]() {
        QString query = userTitleInput->text();
        if (query.isEmpty()) return;
        auto found = catalog.findFilms(query.toStdString());
        fillUserSearchResults(found);
    });

    // Подключаем поиск по жанру
    connect(btnUserGenreSearch, &QPushButton::clicked, this, [this, userGenreCombo, fillUserSearchResults]() {
        std::string genre = userGenreCombo->currentText().toStdString();
        auto found = catalog.findFilmsByGenre(genre);
        fillUserSearchResults(found);
    });

    // Подключаем поиск по году
    connect(btnUserYearSearch, &QPushButton::clicked, this, [this, userYearInput, fillUserSearchResults]() {
        bool ok;
        int year = userYearInput->text().toInt(&ok);
        if (!ok) {
            QMessageBox::warning(this, "Error", "Invalid year format.");
            return;
        }
        auto found = catalog.findFilmsByYear(year);
        fillUserSearchResults(found);
    });

    stackedWidget->addWidget(userSearchWidget);
}

void MainWindow::showUserMenu()
{
    QLabel *title = userMenuWidget->findChild<QLabel*>("userMenuTitle");
    if (title) {
        title->setText(QString("USER MENU [%1]").arg(QString::fromStdString(currentUser->getLogin())));
    }
    stackedWidget->setCurrentWidget(userMenuWidget);
}

void MainWindow::showBuySubscription()
{
    stackedWidget->setCurrentWidget(buySubscriptionWidget);
}

void MainWindow::showWatchFilm()
{
    QLineEdit *input = watchFilmWidget->findChild<QLineEdit*>("watchFilmInput");
    QListWidget *results = watchFilmWidget->findChild<QListWidget*>("watchResults");
    if (input) input->clear();
    if (results) results->clear();
    stackedWidget->setCurrentWidget(watchFilmWidget);
}

void MainWindow::showRateFilm()
{
    QLineEdit *input = rateFilmWidget->findChild<QLineEdit*>("rateFilmInput");
    QListWidget *results = rateFilmWidget->findChild<QListWidget*>("rateResults");
    QTextEdit *text = rateFilmWidget->findChild<QTextEdit*>("reviewText");
    if (input) input->clear();
    if (results) results->clear();
    if (text) text->clear();
    stackedWidget->setCurrentWidget(rateFilmWidget);
}

void MainWindow::logoutUser()
{
    currentUser->logout();
    currentUser = nullptr;
    showMainMenu();
}

// ==================== Слоты переключения страниц ====================
void MainWindow::handleBackFromCatalog()
{
    switch (catalogSource) {
    case UserMenu:
        showUserMenu();
        break;
    case AdminMenu:
        showAdminMenu();
        break;
    case MainMenu:
    default:
        showMainMenu();
        break;
    }
}

void MainWindow::handleBackFromSearch()
{
    switch (searchSource) {
    case UserMenu:
        showUserMenu();
        break;
    case AdminMenu:
        showAdminMenu();
        break;
    case MainMenu:
    default:
        showMainMenu();
        break;
    }
}

void MainWindow::showMainMenu()
{
    stackedWidget->setCurrentWidget(mainMenuWidget);

    // Обновляем заголовок окна в зависимости от авторизации
    if (currentUser != nullptr && currentUser->isAuthorized()) {
        setWindowTitle(QString("Online Cinema - Logged in as %1")
                           .arg(QString::fromStdString(currentUser->getLogin())));
    } else {
        setWindowTitle("Online Cinema");
    }
}

void MainWindow::showCatalog()
{
    QListWidget *filmList = catalogWidget->findChild<QListWidget*>("filmList");
    if (filmList) {
        filmList->clear();
        auto& films = catalog.getAllFilms();
        if (films.empty()) {
            filmList->addItem("The catalog is empty.");
        } else {
            for (const auto& film : films) {
                QString entry = QString("ID: %1 | %2 | Genre: %3 | Year: %4 | ISAN: %5 | Rating: %6 | Access: %7")
                .arg(film.getId())
                    .arg(QString::fromStdString(film.getTitle()))
                    .arg(QString::fromStdString(film.getGenre()))
                    .arg(film.getYear())
                    .arg(QString::fromStdString(film.getIsan()))
                    .arg(film.getRating())
                    .arg(film.isAccessible() ? "open" : "subscription");
                filmList->addItem(entry);
            }
        }
    }

    QPushButton *backBtn = catalogWidget->findChild<QPushButton*>("btnBackFromCatalog");
    if (backBtn) {
        switch (catalogSource) {
        case UserMenu:
            backBtn->setText("Back to User Menu");
            break;
        case AdminMenu:
            backBtn->setText("Back to Admin Menu");
            break;
        case MainMenu:
        default:
            backBtn->setText("Back to Main Menu");
            break;
        }
    }

    stackedWidget->setCurrentWidget(catalogWidget);
}

void MainWindow::showSearchMenu()
{
    QPushButton *backBtn = searchWidget->findChild<QPushButton*>("btnBackFromSearch");
    if (backBtn) {
        switch (searchSource) {
        case UserMenu:
            backBtn->setText("Back to User Menu");
            break;
        case AdminMenu:
            backBtn->setText("Back to Admin Menu");
            break;
        case MainMenu:
        default:
            backBtn->setText("Back to Main Menu");
            break;
        }
    }

    stackedWidget->setCurrentWidget(searchWidget);

    QStackedWidget *searchStack = searchWidget->findChild<QStackedWidget*>("searchStack");
    if (searchStack) {
        searchStack->setCurrentIndex(0);
    }
}

void MainWindow::showLoginMenu()
{
    QLineEdit *loginInput = loginWidget->findChild<QLineEdit*>("loginInput");
    QLineEdit *passwordInput = loginWidget->findChild<QLineEdit*>("passwordInput");
    if (loginInput) loginInput->clear();
    if (passwordInput) passwordInput->clear();

    stackedWidget->setCurrentWidget(loginWidget);
}

void MainWindow::showRegisterMenu()
{
    QLineEdit *regLoginInput = registerWidget->findChild<QLineEdit*>("regLoginInput");
    QLineEdit *regPasswordInput = registerWidget->findChild<QLineEdit*>("regPasswordInput");
    if (regLoginInput) regLoginInput->clear();
    if (regPasswordInput) regPasswordInput->clear();

    stackedWidget->setCurrentWidget(registerWidget);
}

void MainWindow::showAdminLogin()
{
    QLineEdit *adminPasswordInput = adminLoginWidget->findChild<QLineEdit*>("adminPasswordInput");
    if (adminPasswordInput) adminPasswordInput->clear();

    stackedWidget->setCurrentWidget(adminLoginWidget);
}

void MainWindow::showAdminMenu()
{
    setWindowTitle("Online Cinema - Administrator");
    stackedWidget->setCurrentWidget(adminMenuWidget);
}

void MainWindow::showAddFilm()
{
    QLineEdit *addTitleInput = addFilmWidget->findChild<QLineEdit*>("addTitleInput");
    QLineEdit *addYearInput = addFilmWidget->findChild<QLineEdit*>("addYearInput");
    QLineEdit *addIsanInput = addFilmWidget->findChild<QLineEdit*>("addIsanInput");
    QLineEdit *addMetadataInput = addFilmWidget->findChild<QLineEdit*>("addMetadataInput");
    if (addTitleInput) addTitleInput->clear();
    if (addYearInput) addYearInput->clear();
    if (addIsanInput) addIsanInput->clear();
    if (addMetadataInput) addMetadataInput->clear();
    stackedWidget->setCurrentWidget(addFilmWidget);
}

void MainWindow::showRemoveFilm()
{
    QLineEdit *removeTitleInput = removeFilmWidget->findChild<QLineEdit*>("removeTitleInput");
    QListWidget *removeResults = removeFilmWidget->findChild<QListWidget*>("removeResults");
    if (removeTitleInput) removeTitleInput->clear();
    if (removeResults) removeResults->clear();
    stackedWidget->setCurrentWidget(removeFilmWidget);
}

void MainWindow::showChangeFilmAccess()
{
    QLineEdit *accessTitleInput = changeAccessWidget->findChild<QLineEdit*>("accessTitleInput");
    QListWidget *accessResults = changeAccessWidget->findChild<QListWidget*>("accessResults");
    if (accessTitleInput) accessTitleInput->clear();
    if (accessResults) accessResults->clear();
    stackedWidget->setCurrentWidget(changeAccessWidget);
}

void MainWindow::showUserSearchMenu()
{
    QLineEdit *userTitleInput = userSearchWidget->findChild<QLineEdit*>("userTitleInput");
    QLineEdit *userYearInput = userSearchWidget->findChild<QLineEdit*>("userYearInput");
    QListWidget *userSearchResults = userSearchWidget->findChild<QListWidget*>("userSearchResults");
    QStackedWidget *userSearchStack = userSearchWidget->findChild<QStackedWidget*>("userSearchStack");

    if (userTitleInput) userTitleInput->clear();
    if (userYearInput) userYearInput->clear();
    if (userSearchResults) userSearchResults->clear();
    if (userSearchStack) userSearchStack->setCurrentIndex(0);

    // Очищаем детали
    QLabel *detailTitle = userSearchWidget->findChild<QLabel*>("detailTitle");
    QLabel *detailYear = userSearchWidget->findChild<QLabel*>("detailYear");
    QLabel *detailRating = userSearchWidget->findChild<QLabel*>("detailRating");
    QLabel *detailGenre = userSearchWidget->findChild<QLabel*>("detailGenre");
    QLabel *detailIsan = userSearchWidget->findChild<QLabel*>("detailIsan");
    QLabel *detailAccess = userSearchWidget->findChild<QLabel*>("detailAccess");
    if (detailTitle) detailTitle->clear();
    if (detailYear) detailYear->clear();
    if (detailRating) detailRating->clear();
    if (detailGenre) detailGenre->clear();
    if (detailIsan) detailIsan->clear();
    if (detailAccess) detailAccess->clear();

    stackedWidget->setCurrentWidget(userSearchWidget);
}
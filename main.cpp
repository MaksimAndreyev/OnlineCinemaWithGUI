#include <QApplication>
#include <fstream>
#include <filesystem>
#include <sstream>
#include <iomanip>
#include <cctype>
#include "mainwindow.h"
#include "classes.h"

// Глобальные объекты системы (были в старом main.cpp)
inline const std::string ADMIN_PASSWORD = "2da1eed431f8991b";
inline const std::string USER_DATA_FILE = "data/userData.txt";
inline const std::string FILM_DATA_FILE = "data/filmsData.txt";
inline const std::string PURCHASE_CODES_FILE = "data/purchaseCodes.txt";

inline const std::vector<std::string> GENRES = {
    "Action",
    "Comedy",
    "Drama",
    "Horror",
    "Science Fiction",
    "Thriller",
    "Romance",
    "Documentary",
    "Animation",
    "Adventure"
};

Catalog catalog;
std::vector<User> users;
std::vector<Review> reviews;
User* currentUser = nullptr;
Administrator admin;

std::string hashString(const std::string& input) {
    std::hash<std::string> hasher;
    size_t hashValue = hasher(input);

    std::stringstream ss;
    ss << std::hex << std::setfill('0') << std::setw(16) << hashValue;
    return ss.str();
}

std::string toLower(const std::string& str) {
    std::string result = str;
    for (char& c : result) {
        c = std::tolower(c);
    }
    return result;
}

void loadUsers() {
    std::ifstream file(USER_DATA_FILE);
    if (!file.is_open()) return;

    std::string login, passwordHash;
    std::time_t subEnd;

    while (file >> login >> passwordHash >> subEnd) {
        users.emplace_back();
        users.back().registerUser(login, passwordHash);
        users.back().setSubscriptionEnd(subEnd);
        users.back().logout();
    }
    file.close();
}

void saveUsers() {
    std::ofstream file(USER_DATA_FILE);
    if (!file.is_open()) return;

    for (const auto& user : users) {
        file << user.getLogin() << " "
             << user.getPasswordHash() << " "
             << user.getSubscriptionEnd() << "\n";
    }
    file.close();
}

void loadFilms() {
    std::ifstream file(FILM_DATA_FILE);
    if (!file.is_open()) return;

    std::string line;
    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string token;
        std::vector<std::string> tokens;

        while (std::getline(ss, token, '|')) {
            tokens.push_back(token);
        }

        if (tokens.size() >= 8) {
            int id = std::stoi(tokens[0]);
            std::string title = tokens[1];
            std::string genre = tokens[2];
            int year = std::stoi(tokens[3]);
            double rating = std::stod(tokens[4]);
            bool accessible = (std::stoi(tokens[5]) == 1);
            std::string isan = tokens[6];
            std::string metadata = tokens[7];

            Film film(id, title, genre, year, metadata, isan);
            film.setAccessible(accessible);
            film.updateRating(rating);
            catalog.addFilm(film);
        }
    }
    file.close();
}

void saveFilms() {
    std::ofstream file(FILM_DATA_FILE);
    if (!file.is_open()) return;

    for (const auto& film : catalog.getAllFilms()) {
        file << film.getId() << "|"
             << film.getTitle() << "|"
             << film.getGenre() << "|"
             << film.getYear() << "|"
             << film.getRating() << "|"
             << (film.isAccessible() ? "1" : "0") << "|"
             << film.getIsan() << "|"
             << film.getMetadata() << "\n";
    }
    file.close();
}

std::vector<std::pair<std::string, int>> loadPurchaseCodes() {
    std::vector<std::pair<std::string, int>> codes;
    std::ifstream file(PURCHASE_CODES_FILE);
    if (!file.is_open()) return codes;

    std::string hash;
    int durationType;
    while (file >> hash >> durationType) {
        codes.emplace_back(hash, durationType);
    }
    file.close();
    return codes;
}

void savePurchaseCodes(const std::vector<std::pair<std::string, int>>& codes) {
    std::ofstream file(PURCHASE_CODES_FILE);
    if (!file.is_open()) return;

    for (const auto& code : codes) {
        file << code.first << " " << code.second << "\n";
    }
    file.close();
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Создаём необходимые директории
    std::filesystem::create_directory("data");
    std::filesystem::create_directory("users");
    std::filesystem::create_directory("films");

    // Загружаем данные из файлов
    loadUsers();
    loadFilms();

    // Создаём и показываем главное окно
    MainWindow mainWindow;
    mainWindow.show();

    return app.exec();
}
#include <iostream>
#include <fstream>
#include <vector>
#include <memory>
#include <string>
#include <algorithm>
#include <sstream>
#include <windows.h>

// Базовый абстрактный класс
class WisdomBase {
protected:
    std::string content;
public:
    WisdomBase(const std::string& c) : content(c) {}
    virtual ~WisdomBase() = default;
    virtual void print() const = 0;
    std::string getContent() const { return content; }
};

// Афоризм
class Aphorism : public WisdomBase {
    std::string author;
public:
    Aphorism(const std::string& c, const std::string& a)
        : WisdomBase(c), author(a) {
    }
    void print() const override {
        std::cout << "Афоризм \"" << content << "\" — " << author << std::endl;
    }
};

// Пословица
class Proverb : public WisdomBase {
    std::string country;
public:
    Proverb(const std::string& c, const std::string& cnt)
        : WisdomBase(c), country(cnt) {
    }
    void print() const override {
        std::cout << "Пословица \"" << content << "\" (" << country << ")" << std::endl;
    }
};

// Контейнер
class WisdomStorage {
    std::vector<std::unique_ptr<WisdomBase>> items;
public:
    void add(std::unique_ptr<WisdomBase> item) {
        items.push_back(std::move(item));
    }
    void removeIf(const std::string& condition) {
        items.erase(std::remove_if(items.begin(), items.end(),
            [&condition](const std::unique_ptr<WisdomBase>& ptr) {
                return ptr->getContent().find(condition) != std::string::npos;
            }), items.end());
    }
    void printAll() const {
        if (items.empty()) {
            std::cout << "Контейнер пуст." << std::endl;
            return;
        }
        for (const auto& item : items) {
            item->print();
        }
    }
};

// Вспомогательные функции
std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\n\r");
    return s.substr(start, end - start + 1);
}

std::string removeQuotes(const std::string& s) {
    if (s.length() >= 2 && s.front() == '"' && s.back() == '"') {
        return s.substr(1, s.length() - 2);
    }
    return s;
}

// Обработка файла
void processFile(const std::string& filename, WisdomStorage& storage) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Ошибка открытия файла: " << filename << std::endl;
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;

        // Удаление BOM
        if (line.length() >= 3 && (unsigned char)line[0] == 0xEF &&
            (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) {
            line = line.substr(3);
        }

        // Разбиение на части
        std::vector<std::string> parts;
        std::stringstream ss(line);
        std::string part;
        bool inQuotes = false;
        std::string current;

        for (char c : line) {
            if (c == '"') {
                inQuotes = !inQuotes;
                current += c;
            }
            else if (c == ' ' && !inQuotes) {
                if (!current.empty()) {
                    parts.push_back(current);
                    current.clear();
                }
            }
            else {
                current += c;
            }
        }
        if (!current.empty()) parts.push_back(current);
        if (parts.empty()) continue;

        if (parts[0] == "ADD" && parts.size() >= 4) {
            std::string type = parts[1];
            std::string content = removeQuotes(parts[2]);
            std::string param = parts[3];

            if (type == "Афоризм") {
                storage.add(std::make_unique<Aphorism>(content, param));
                std::cout << "[OK] Добавлен афоризм: \"" << content << "\" (" << param << ")" << std::endl;
            }
            else if (type == "Пословица") {
                storage.add(std::make_unique<Proverb>(content, param));
                std::cout << "[OK] Добавлена пословица: \"" << content << "\" (" << param << ")" << std::endl;
            }
        }
        else if (parts[0] == "REM" && parts.size() >= 2) {
            std::string condition = parts[1];
            storage.removeIf(condition);
            std::cout << "[OK] Удалены элементы, содержащие: \"" << condition << "\"" << std::endl;
        }
        else if (parts[0] == "PRINT") {
            storage.printAll();
        }
    }
}

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    WisdomStorage storage;
    processFile("commands.txt", storage);

    return 0;
}
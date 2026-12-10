#include "Contact.hpp"
#include "FileStorage.hpp"
#include "PhoneBook.hpp"
#include "Validator.hpp"
#include <iostream>
#include <limits>
#include <string>

namespace {

void clearInputLine() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

int readInt(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        int value = 0;
        if (std::cin >> value) {
            clearInputLine();
            return value;
        }
        std::cout << "Введите целое число.\n";
        clearInputLine();
    }
}

PhoneType readPhoneType() {
    while (true) {
        std::cout << "Тип телефона (1 - Рабочий, 2 - Домашний, 3 - Служебный): ";
        int choice = 0;
        if (std::cin >> choice) {
            clearInputLine();
            if (choice == 1) return PhoneType::Work;
            if (choice == 2) return PhoneType::Home;
            if (choice == 3) return PhoneType::Service;
        } else {
            clearInputLine();
        }
        std::cout << "Неверный выбор, попробуйте снова.\n";
    }
}

std::string phoneTypeLabel(PhoneType type) {
    switch (type) {
        case PhoneType::Work:    return "Рабочий";
        case PhoneType::Home:    return "Домашний";
        case PhoneType::Service: return "Служебный";
    }
    return "Рабочий";
}

void printContact(const Contact& c) {
    std::cout << "----------------------------------------\n";
    std::cout << "ID: " << c.id << "\n";
    std::cout << "ФИО: " << c.lastName << " " << c.firstName;
    if (!c.patronymic.empty()) {
        std::cout << " " << c.patronymic;
    }
    std::cout << "\n";
    std::cout << "Email: " << c.email << "\n";
    std::cout << "Адрес: " << (c.address.empty() ? "(не указан)" : c.address) << "\n";
    std::cout << "Дата рождения: ";
    if (c.birthday.isSet) {
        std::cout << c.birthday.day << "." << c.birthday.month << "." << c.birthday.year << "\n";
    } else {
        std::cout << "(не указана)\n";
    }
    std::cout << "Телефоны:\n";
    for (const auto& p : c.phoneNumbers) {
        std::cout << "  - [" << phoneTypeLabel(p.type) << "] " << p.number << "\n";
    }
}

void printContactList(const std::vector<Contact>& list) {
    if (list.empty()) {
        std::cout << "Список контактов пуст.\n";
        return;
    }
    for (const auto& c : list) {
        printContact(c);
    }
    std::cout << "----------------------------------------\n";
}

Date inputBirthDateOptional() {
    std::string ans = readLine("Указать дату рождения? (y/n): ");
    Date d;
    if (ans == "y" || ans == "Y" || ans == "д" || ans == "Д") {
        d.isSet = true;
        d.day = readInt("  День (1-31): ");
        d.month = readInt("  Месяц (1-12): ");
        d.year = readInt("  Год (например, 2002): ");
    }
    return d;
}

void addContactFlow(PhoneBook& book) {
    Contact c;
    c.lastName = readLine("Фамилия (обязательно): ");
    c.firstName = readLine("Имя (обязательно): ");
    c.patronymic = readLine("Отчество: ");
    c.address = readLine("Адрес: ");
    c.birthday = inputBirthDateOptional();
    c.email = readLine("Email (обязательно): ");

    std::cout << "Добавление телефонов (нужен минимум 1 номер):\n";
    while (true) {
        PhoneType t = readPhoneType();
        std::string num = readLine("Номер телефона: ");
        c.phoneNumbers.push_back({num, t});

        if (!c.phoneNumbers.empty()) {
            std::string more = readLine("Добавить ещё телефон? (y/n): ");
            if (!(more == "y" || more == "Y" || more == "д" || more == "Д")) {
                break;
            }
        }
    }

    std::string err;
    if (book.addContact(c, err, true)) {
        std::cout << "Контакт успешно добавлен и сохранён в файл.\n";
    } else {
        std::cout << "Ошибка: " << err << "\n";
    }
}

void editContactFlow(PhoneBook& book) {
    int id = readInt("Введите ID контакта для редактирования: ");
    Contact found;
    bool exists = false;
    for (const auto& c : book.getAll()) {
        if (c.id == id) {
            found = c;
            exists = true;
            break;
        }
    }
    if (!exists) {
        std::cout << "Контакт с ID " << id << " не найден.\n";
        return;
    }

    while (true) {
        printContact(found);
        std::cout << "Что отредактировать?\n"
                  << "1 - Фамилия\n"
                  << "2 - Имя\n"
                  << "3 - Отчество\n"
                  << "4 - Адрес\n"
                  << "5 - Дата рождения\n"
                  << "6 - Email\n"
                  << "7 - Перезадать список телефонов\n"
                  << "0 - Сохранить и выйти из редактирования\n";
        int field = readInt("Выбор: ");

        if (field == 0) break;
        if (field == 1) found.lastName = readLine("Новая фамилия: ");
        else if (field == 2) found.firstName = readLine("Новое имя: ");
        else if (field == 3) found.patronymic = readLine("Новое отчество: ");
        else if (field == 4) found.address = readLine("Новый адрес: ");
        else if (field == 5) found.birthday = inputBirthDateOptional();
        else if (field == 6) found.email = readLine("Новый email: ");
        else if (field == 7) {
            found.phoneNumbers.clear();
            while (true) {
                PhoneType t = readPhoneType();
                std::string num = readLine("Номер телефона: ");
                found.phoneNumbers.push_back({num, t});
                std::string more = readLine("Добавить ещё телефон? (y/n): ");
                if (!(more == "y" || more == "Y" || more == "д" || more == "Д")) {
                    break;
                }
            }
        } else {
            std::cout << "Неизвестный пункт.\n";
        }
    }

    std::string err;
    if (book.updateContact(id, found, err, true)) {
        std::cout << "Контакт обновлён.\n";
    } else {
        std::cout << "Не удалось сохранить изменения: " << err << "\n";
    }
}

void deleteContactFlow(PhoneBook& book) {
    int id = readInt("Введите ID контакта для удаления: ");
    if (book.removeContact(id, true)) {
        std::cout << "Контакт удалён.\n";
    } else {
        std::cout << "Контакт с таким ID не найден.\n";
    }
}

void searchFlow(const PhoneBook& book) {
    std::string q = readLine("Введите строку для поиска (по ФИО, адресу, email или телефону): ");
    auto results = book.search(q);
    std::cout << "Найдено записей: " << results.size() << "\n";
    printContactList(results);
}

void sortFlow(PhoneBook& book) {
    std::cout << "По какому полю сортировать?\n"
              << "1 - ID\n"
              << "2 - Фамилия\n"
              << "3 - Имя\n"
              << "4 - Email\n"
              << "5 - Дата рождения\n";
    int choice = readInt("Выбор: ");
    SortField field = SortField::Id;
    if (choice == 2) field = SortField::LastName;
    else if (choice == 3) field = SortField::FirstName;
    else if (choice == 4) field = SortField::Email;
    else if (choice == 5) field = SortField::BirthDate;

    book.sortBy(field, true);
    book.save();
    std::cout << "Список отсортирован.\n";
}

} // namespace

int main() {
    FileStorage storage("contacts.txt");
    PhoneBook book(storage);

    while (true) {
        std::cout << "\n=== Телефонный справочник (Задача 1) ===\n"
                  << "1. Показать все контакты\n"
                  << "2. Добавить контакт\n"
                  << "3. Редактировать контакт\n"
                  << "4. Удалить контакт\n"
                  << "5. Поиск по нескольким полям\n"
                  << "6. Сортировка\n"
                  << "0. Выход\n";
        int cmd = readInt("Выберите действие: ");

        if (cmd == 0) break;
        else if (cmd == 1) printContactList(book.getAll());
        else if (cmd == 2) addContactFlow(book);
        else if (cmd == 3) editContactFlow(book);
        else if (cmd == 4) deleteContactFlow(book);
        else if (cmd == 5) searchFlow(book);
        else if (cmd == 6) sortFlow(book);
        else std::cout << "Неизвестная команда.\n";
    }

    return 0;
}
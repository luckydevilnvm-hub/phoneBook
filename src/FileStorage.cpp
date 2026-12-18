#include <fstream>
#include <sstream>
#include <string>

#include "../include/FileStorage.hpp"

namespace {

// Переводим тип телефона в короткую букву для записи в файл
std::string typeToCode(PhoneType type) {
    switch (type) {
        case PhoneType::Work:    return "W";
        case PhoneType::Home:    return "H";
        case PhoneType::Service: return "S";
    }
    return "W";
}

// Переводим букву из файла обратно в тип телефона
PhoneType codeToType(const std::string& code) {
    if (code == "H") return PhoneType::Home;
    if (code == "S") return PhoneType::Service;
    return PhoneType::Work;
}

// Собираем все телефоны в одну строку вида: W:+78121234567;H:88121234567
std::string phonesToString(const std::vector<PhoneNumber>& phones) {
    std::string result;

    for (size_t i = 0; i < phones.size(); ++i) {
        if (i > 0) {
            result += ";";
        }
        result += typeToCode(phones[i].type) + ":" + phones[i].number;
    }

    return result;
}

// Разбираем строку с телефонами обратно в список структур PhoneNumber
std::vector<PhoneNumber> stringToPhones(const std::string& rawPhones) {
    std::vector<PhoneNumber> phones;
    if (rawPhones.empty()) {
        return phones;
    }

    std::stringstream stream(rawPhones);
    std::string onePhone;

    while (std::getline(stream, onePhone, ';')) {
        if (onePhone.empty()) {
            continue;
        }

        size_t colonPos = onePhone.find(':');
        if (colonPos == std::string::npos) {
            // Если двоеточия нет, считаем номер рабочим по умолчанию
            phones.push_back({onePhone, PhoneType::Work});
        } else {
            std::string code = onePhone.substr(0, colonPos);
            std::string number = onePhone.substr(colonPos + 1);
            phones.push_back({number, codeToType(code)});
        }
    }

    return phones;
}

// Превращаем один контакт в строку с разделителем '|'
std::string contactToLine(const Contact& contact) {
    std::ostringstream line;

    line << contact.id << '|'
         << contact.firstName << '|'
         << contact.lastName << '|'
         << contact.patronymic << '|'
         << contact.address << '|'
         << (contact.birthday.isSet ? 1 : 0) << '|'
         << contact.birthday.day << '|'
         << contact.birthday.month << '|'
         << contact.birthday.year << '|'
         << contact.email << '|'
         << phonesToString(contact.phoneNumbers);

    return line.str();
}

// Режем строку по символу '|' на отдельные поля
std::vector<std::string> splitByPipe(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;

    while (std::getline(stream, field, '|')) {
        fields.push_back(field);
    }

    return fields;
}

// Восстанавливаем контакт из строки файла; возвращает false, если строка повреждена
bool lineToContact(const std::string& line, Contact& outContact) {
    if (line.empty()) {
        return false;
    }

    std::vector<std::string> fields = splitByPipe(line);
    // Ожидаем минимум 10 полей (11-е — список телефонов, может отсутствовать, если пуст)
    if (fields.size() < 10) {
        return false;
    }

    try {
        Contact contact;
        contact.id = std::stoi(fields[0]);
        contact.firstName = fields[1];
        contact.lastName = fields[2];
        contact.patronymic = fields[3];
        contact.address = fields[4];
        contact.birthday.isSet = (std::stoi(fields[5]) != 0);
        contact.birthday.day = std::stoi(fields[6]);
        contact.birthday.month = std::stoi(fields[7]);
        contact.birthday.year = std::stoi(fields[8]);
        contact.email = fields[9];

        if (fields.size() >= 11) {
            contact.phoneNumbers = stringToPhones(fields[10]);
        }

        outContact = contact;
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace

FileStorage::FileStorage(const std::string& filePath)
    : filePath_(filePath) {}

std::vector<Contact> FileStorage::loadAll() const {
    std::vector<Contact> contacts;

    std::ifstream file(filePath_);
    if (!file.is_open()) {
        // Если файла ещё нет (например, при первом запуске), возвращаем пустой список
        return contacts;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        Contact contact;
        if (lineToContact(line, contact)) {
            contacts.push_back(contact);
        }
    }

    return contacts;
}

bool FileStorage::saveAll(const std::vector<Contact>& contacts) const {
    // Открываем файл с очисткой старого содержимого
    std::ofstream file(filePath_, std::ios::out | std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }

    for (const auto& contact : contacts) {
        file << contactToLine(contact) << '\n';
    }

    return file.good();
}

bool FileStorage::appendContact(const Contact& contact) const {
    // Открываем файл на дозапись в конец
    std::ofstream file(filePath_, std::ios::out | std::ios::app);
    if (!file.is_open()) {
        return false;
    }

    file << contactToLine(contact) << '\n';
    return file.good();
};
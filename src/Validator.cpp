#include "Validator.hpp"
#include <algorithm>
#include <cctype>
#include <ctime>
#include <regex>

namespace {

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int month, int year) {
    switch (month) {
        case 1: case 3: case 5: case 7: case 8: case 10: case 12:
            return 31;
        case 4: case 6: case 9: case 11:
            return 30;
        case 2:
            return isLeapYear(year) ? 29 : 28;
        default:
            return 0;
    }
}

void getCurrentDate(int& year, int& month, int& day) {
    std::time_t now = std::time(nullptr);
    std::tm localTm{};
#if defined(_WIN32)
    localtime_s(&localTm, &now);
#else
    localtime_r(&now, &localTm);
#endif
    year = localTm.tm_year + 1900;
    month = localTm.tm_mon + 1;
    day = localTm.tm_mday;
}

bool isBeforeCurrentDate(int year, int month, int day) {
    int curY = 0, curM = 0, curD = 0;
    getCurrentDate(curY, curM, curD);

    if (year != curY) return year < curY;
    if (month != curM) return month < curM;
    return day < curD;
}

// Проверяет, что первый символ строки — буква (ASCII или UTF-8 многобайтовый символ)
bool startsWithLetter(const std::string& s) {
    if (s.empty()) return false;
    unsigned char c = static_cast<unsigned char>(s[0]);
    if (std::isalpha(c)) return true;
    // Для UTF-8 кириллицы/других букв старший бит равен 1 (байты >= 0x80),
    // при этом дефис '-' (0x2D), пробел ' ' (0x20) и цифры '0'-'9' (0x30-0x39) имеют код < 0x80.
    return c >= 0x80;
}

// Проверяет допустимость каждого символа в ФИО (ASCII-символы + UTF-8 байты >= 0x80)
bool hasAllowedNameChars(const std::string& s) {
    for (unsigned char c : s) {
        if (c >= 0x80) continue; // многобайтовые UTF-8 символы (например, кириллица)
        if (std::isalnum(c) || c == '-' || c == ' ') continue;
        return false;
    }
    return true;
}

} // namespace

std::string Validator::trim(const std::string& str) {
    const std::string spaces = " \t\r\n";
    size_t start = str.find_first_not_of(spaces);
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(spaces);
    return str.substr(start, end - start + 1);
}

std::string Validator::removeAllSpaces(const std::string& str) {
    std::string result;
    result.reserve(str.size());
    for (char ch : str) {
        if (!std::isspace(static_cast<unsigned char>(ch))) {
            result.push_back(ch);
        }
    }
    return result;
}

ValidationResult Validator::validateNamePart(std::string& value, const std::string& fieldName) {
    value = trim(value);

    if (value.empty()) {
        return {false, "Поле \"" + fieldName + "\" не может быть пустым."};
    }
    if (value.front() == '-') {
        return {false, "Поле \"" + fieldName + "\" не может начинаться на дефис."};
    }
    if (value.back() == '-') {
        return {false, "Поле \"" + fieldName + "\" не может заканчиваться на дефис."};
    }
    if (!startsWithLetter(value)) {
        return {false, "Поле \"" + fieldName + "\" должно начинаться только на букву."};
    }
    if (!hasAllowedNameChars(value)) {
        return {false, "Поле \"" + fieldName + "\" может содержать только буквы, цифры, дефис и пробел."};
    }

    // Дополнительная проверка регулярным выражением для ASCII-части
    static const std::regex asciiPattern(R"(^[A-Za-z][A-Za-z0-9\- ]*$)");
    bool allAscii = std::all_of(value.begin(), value.end(), [](unsigned char c) {
        return c < 0x80;
    });
    if (allAscii && !std::regex_match(value, asciiPattern)) {
        return {false, "Поле \"" + fieldName + "\" не прошло проверку формата."};
    }

    return {true, ""};
}

ValidationResult Validator::validateAddress(std::string& value, bool allowEmpty) {
    value = trim(value);
    if (value.empty() && !allowEmpty) {
        return {false, "Адрес не может быть пустым."};
    }
    return {true, ""};
}

ValidationResult Validator::validateEmail(std::string& email) {
    email = removeAllSpaces(email);
    static const std::regex emailPattern(
        R"(^[A-Za-z0-9]+(\.[A-Za-z0-9]+)*@[A-Za-z0-9]+(\.[A-Za-z0-9]+)*$)"
    );
    if (!std::regex_match(email, emailPattern)) {
        return {false, "Некорректный email. Формат: <имя>@<домен> (допускаются латинские буквы, цифры и точки)."};
    }
    return {true, ""};
}

ValidationResult Validator::validatePhone(std::string& phone) {
    phone = trim(phone);

    // 6 форматов с кодами 812 или 921 и любыми 7 цифрами номера:
    // 1) +7(812|921)XXXXXXX
    // 2) 8(812|921)XXXXXXX
    // 3) +7((812|921))XXXXXXX
    // 4) 8((812|921))XXXXXXX
    // 5) +7((812|921))XXX-XX-XX
    // 6) 8((812|921))XXX-XX-XX
    static const std::regex phonePattern(
        R"(^(\+7|8)(812|921)\d{7}$|^(\+7|8)\((812|921)\)\d{7}$|^(\+7|8)\((812|921)\)\d{3}-\d{2}-\d{2}$)"
    );

    if (!std::regex_match(phone, phonePattern)) {
        return {
            false,
            "Некорректный формат телефона. Допустимы коды 812 и 921 в форматах +7/8 с номером или скобками/дефисами."
        };
    }

    return {true, ""};
}

ValidationResult Validator::validateBirthDate(const Date& date, bool allowUnset) {
    if (!date.isSet) {
        if (allowUnset) return {true, ""};
        return {false, "Дата рождения не задана."};
    }

    if (date.month < 1 || date.month > 12) {
        return {false, "Месяц даты рождения должен быть от 1 до 12."};
    }

    int maxDay = daysInMonth(date.month, date.year);
    if (date.day < 1 || date.day > maxDay) {
        return {false, "Некорректный день месяца для указанной даты/года."};
    }

    if (!isBeforeCurrentDate(date.year, date.month, date.day)) {
        return {false, "Дата рождения должна быть строго меньше текущей даты."};
    }

    return {true, ""};
}

ValidationResult Validator::validateContact(Contact& contact, bool requireMandatory) {
    // 1. Обязательные при создании поля: Имя, Фамилия, email, >= 1 телефон
    if (requireMandatory || !contact.firstName.empty()) {
        auto r = validateNamePart(contact.firstName, "Имя");
        if (!r.ok) return r;
    }

    if (requireMandatory || !contact.lastName.empty()) {
        auto r = validateNamePart(contact.lastName, "Фамилия");
        if (!r.ok) return r;
    }

    // Отчество — обязательно для хранения в структуре, но может быть пустым при создании
    if (!contact.patronymic.empty()) {
        auto r = validateNamePart(contact.patronymic, "Отчество");
        if (!r.ok) return r;
    }

    // Адрес — очищаем пробелы по краям
    {
        auto r = validateAddress(contact.address, true);
        if (!r.ok) return r;
    }

    // Email — обязателен при создании
    if (requireMandatory || !contact.email.empty()) {
        auto r = validateEmail(contact.email);
        if (!r.ok) return r;
    }

    // Телефоны — при создании нужен хотя бы один
    if (requireMandatory && contact.phoneNumbers.empty()) {
        return {false, "Необходимо указать хотя бы один телефонный номер."};
    }
    for (auto& p : contact.phoneNumbers) {
        auto r = validatePhone(p.number);
        if (!r.ok) return r;
    }

    // Дата рождения — проверяем, если задана
    {
        auto r = validateBirthDate(contact.birthday, true);
        if (!r.ok) return r;
    }

    return {true, ""};
}
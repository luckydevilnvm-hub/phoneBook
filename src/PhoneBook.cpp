#include "PhoneBook.hpp"
#include "Validator.hpp"
#include <algorithm>
#include <cctype>

namespace {

// Приводим строку к нижнему регистру для простого поиска по подстроке
std::string toLowerAscii(const std::string& str) {
    std::string out = str;
    for (char& ch : out) {
        unsigned char uch = static_cast<unsigned char>(ch);
        if (uch < 0x80) {
            ch = static_cast<char>(std::tolower(uch));
        }
    }
    return out;
}

bool containsIgnoreCase(const std::string& hay, const std::string& needle) {
    if (needle.empty()) return true;
    // Сначала пробуем точное вхождение (полезно для кириллицы в UTF-8),
    // затем сравнение в нижнем регистре для ASCII
    if (hay.find(needle) != std::string::npos) {
        return true;
    }
    return toLowerAscii(hay).find(toLowerAscii(needle)) != std::string::npos;
}

// Сравнение двух дат: возвращает true, если a < b
bool isDateLess(const Date& a, const Date& b) {
    if (!a.isSet && !b.isSet) return false;
    if (!a.isSet) return false; // незаданную дату ставим в конец при возрастании
    if (!b.isSet) return true;

    if (a.year != b.year) return a.year < b.year;
    if (a.month != b.month) return a.month < b.month;
    return a.day < b.day;
}

} // namespace

PhoneBook::PhoneBook(FileStorage& storage)
    : storage_(storage) {
    load();
}

void PhoneBook::load() {
    contacts_ = storage_.loadAll();
}

bool PhoneBook::save() const {
    return storage_.saveAll(contacts_);
}

int PhoneBook::nextId() const {
    int maxId = 0;
    for (const auto& c : contacts_) {
        if (c.id > maxId) {
            maxId = c.id;
        }
    }
    return maxId + 1;
}

int PhoneBook::findIndexById(int id) const {
    for (size_t i = 0; i < contacts_.size(); ++i) {
        if (contacts_[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool PhoneBook::addContact(Contact contact, std::string& errorMessage, bool autoSave) {
    ValidationResult res = Validator::validateContact(contact, true);
    if (!res.ok) {
        errorMessage = res.error;
        return false;
    }

    contact.id = nextId();
    contacts_.push_back(contact);

    if (autoSave && !save()) {
        errorMessage = "Контакт добавлен в память, но не удалось сохранить файл.";
        return false;
    }

    errorMessage.clear();
    return true;
}

bool PhoneBook::updateContact(int id, Contact updated, std::string& errorMessage, bool autoSave) {
    int idx = findIndexById(id);
    if (idx < 0) {
        errorMessage = "Контакт с таким ID не найден.";
        return false;
    }

    ValidationResult res = Validator::validateContact(updated, true);
    if (!res.ok) {
        errorMessage = res.error;
        return false;
    }

    updated.id = id;
    contacts_[static_cast<size_t>(idx)] = updated;

    if (autoSave && !save()) {
        errorMessage = "Изменения применены в памяти, но не удалось сохранить файл.";
        return false;
    }

    errorMessage.clear();
    return true;
}

bool PhoneBook::removeContact(int id, bool autoSave) {
    int idx = findIndexById(id);
    if (idx < 0) {
        return false;
    }

    contacts_.erase(contacts_.begin() + idx);
    if (autoSave) {
        return save();
    }
    return true;
}

std::vector<Contact> PhoneBook::search(const std::string& query) const {
    std::string trimmed = Validator::trim(query);
    if (trimmed.empty()) {
        return contacts_;
    }

    std::vector<Contact> matches;
    for (const auto& c : contacts_) {
        bool hit = containsIgnoreCase(c.lastName, trimmed) ||
                   containsIgnoreCase(c.firstName, trimmed) ||
                   containsIgnoreCase(c.patronymic, trimmed) ||
                   containsIgnoreCase(c.address, trimmed) ||
                   containsIgnoreCase(c.email, trimmed);

        if (!hit) {
            for (const auto& p : c.phoneNumbers) {
                if (containsIgnoreCase(p.number, trimmed)) {
                    hit = true;
                    break;
                }
            }
        }

        if (hit) {
            matches.push_back(c);
        }
    }

    return matches;
}

void PhoneBook::sortBy(SortField field, bool ascending) {
    std::sort(contacts_.begin(), contacts_.end(), [field, ascending](const Contact& a, const Contact& b) {
        bool less = false;
        switch (field) {
            case SortField::Id:
                less = a.id < b.id;
                break;
            case SortField::LastName:
                less = a.lastName < b.lastName;
                break;
            case SortField::FirstName:
                less = a.firstName < b.firstName;
                break;
            case SortField::Email:
                less = a.email < b.email;
                break;
            case SortField::BirthDate:
                less = isDateLess(a.birthday, b.birthday);
                break;
        }
        return ascending ? less : !less;
    });
}
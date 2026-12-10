#pragma once

#include "Contact.hpp"
#include <string>

struct ValidationResult {
    bool ok = false;
    std::string error;
};

class Validator {
public:
    // Удаляет пробелы по краям строки
    static std::string trim(const std::string& str);

    // Удаляет вообще все пробелы (нужно для email)
    static std::string removeAllSpaces(const std::string& str);

    // Очищает строку по краям и проверяет:
    // только буквы/цифры/'-'/' ', старт только с буквы, не начинается и не оканчивается на '-'
    static ValidationResult validateNamePart(std::string& value, const std::string& fieldName);

    // Проверяет адрес (очищает пробелы по краям; если разрешён пустой при создании — allowEmpty = true)
    static ValidationResult validateAddress(std::string& value, bool allowEmpty = true);

    // Удаляет все пробелы и проверяет: <латиница+цифры>@<латиница+цифры>
    static ValidationResult validateEmail(std::string& email);

    // Проверяет один из 6 строгих шаблонов телефона
    static ValidationResult validatePhone(std::string& phone);

    // Проверяет календарную корректность даты, високосный год и то, что дата < текущей
    static ValidationResult validateBirthDate(const Date& date, bool allowUnset = true);

    // Комплексная проверка контакта:
    // requireMandatory = true -> проверяет обязательные при создании поля (имя, фамилия, email, >=1 телефон)
    static ValidationResult validateContact(Contact& contact, bool requireMandatory = true);
};
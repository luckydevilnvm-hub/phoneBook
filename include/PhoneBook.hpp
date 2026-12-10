#pragma once

#include "Contact.hpp"
#include "FileStorage.hpp"
#include <string>
#include <vector>

enum class SortField {
    Id,
    LastName,
    FirstName,
    Email,
    BirthDate
};

class PhoneBook {
public:
    explicit PhoneBook(FileStorage& storage);

    // Загружает контакты из хранилища
    void load();

    // Сохраняет текущий список контактов в хранилище
    bool save() const;

    // Возвращает текущий список (или отсортированную копию)
    const std::vector<Contact>& getAll() const { return contacts_; }

    // Добавление нового контакта (проверяет обязательные поля и валидацию)
    bool addContact(Contact contact, std::string& errorMessage, bool autoSave = true);

    // Редактирование контакта целиком (с валидацией)
    bool updateContact(int id, Contact updated, std::string& errorMessage, bool autoSave = true);

    // Удаление контакта по ID
    bool removeContact(int id, bool autoSave = true);

    // Поиск подстроки по нескольким полям (ФИО, адрес, email, телефоны)
    std::vector<Contact> search(const std::string& query) const;

    // Сортировка списка контактов по выбранному полю
    void sortBy(SortField field, bool ascending = true);

private:
    FileStorage& storage_;
    std::vector<Contact> contacts_;

    int nextId() const;
    int findIndexById(int id) const;
};
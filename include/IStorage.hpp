#pragma once

#include "Contact.hpp"
#include <vector>

class IStorage {
public:
    virtual ~IStorage() = default;

    // Загружает все контакты из хранилища
    virtual std::vector<Contact> loadAll() const = 0;

    // Сохраняет весь список контактов в хранилище
    virtual bool saveAll(const std::vector<Contact>& contacts) const = 0;
};
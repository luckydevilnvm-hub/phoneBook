#pragma once

#include "Contact.hpp"
#include <string>
#include <vector>

class FileStorage {
public:
    explicit FileStorage(const std::string& filePath);

    // Загружает контакты из файла. Если файла нет — возвращает пустой список.
    std::vector<Contact> loadAll() const;

    // Перезаписывает файл актуальным списком контактов.
    bool saveAll(const std::vector<Contact>& contacts) const;

    bool appendContact(const Contact& contact) const;  // добавляет в конец файла один контакт

    const std::string& getFilePath() const { return filePath_; }
    

private:
    std::string filePath_;
};
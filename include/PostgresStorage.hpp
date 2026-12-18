#pragma once

#include "Contact.hpp"
#include "IStorage.hpp"
#include <string>
#include <vector>

class PostgresStorage : public IStorage {
public:
    explicit PostgresStorage(std::string connInfo);
    ~PostgresStorage() override;

    PostgresStorage(const PostgresStorage&) = delete;
    PostgresStorage& operator=(const PostgresStorage&) = delete;

    // Проверяет подключение и создаёт таблицы при необходимости
    bool ensureSchema(std::string* errorOut = nullptr) const;

    std::vector<Contact> loadAll() const override;
    bool saveAll(const std::vector<Contact>& contacts) const override;

    const std::string& getConnInfo() const { return connInfo_; }

private:
    std::string connInfo_;
};
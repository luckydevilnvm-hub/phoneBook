#pragma once

#include "Contact.hpp"
#include "IStorage.hpp"
#include <string>
#include <vector>

class FileStorage : public IStorage {
public:
    explicit FileStorage(const std::string& filePath);

    std::vector<Contact> loadAll() const override;
    bool saveAll(const std::vector<Contact>& contacts) const override;
    bool appendContact(const Contact& contact) const;

    const std::string& getFilePath() const { return filePath_; }

private:
    std::string filePath_;
};
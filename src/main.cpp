#include "Contact.hpp"
#include "FileStorage.hpp"
#include "PhoneBook.hpp"
#include "PostgresStorage.hpp"
#include <cassert>
#include <iostream>

int main() {
    const std::string connStr =
        "host=localhost port=5432 dbname=phonebook_db user=postgres password=postgres";

    PostgresStorage pgStorage(connStr);
    std::string schemaErr;
    if (!pgStorage.ensureSchema(&schemaErr)) {
        std::cerr << "Ошибка схемы БД: " << schemaErr << "\n";
        return 1;
    }

    PhoneBook pgBook(pgStorage);

    Contact c;
    c.firstName = "Мария";
    c.lastName = "Смирнова";
    c.email = "maria.smirnova@example.com";
    c.phoneNumbers.push_back({"+79214093743", PhoneType::Work});

    std::string err;
    if (!pgBook.addContact(c, err, true)) {
        std::cerr << "Ошибка добавления: " << err << "\n";
        return 1;
    }

    PhoneBook reloaded(pgStorage);
    std::cout << "Контактов в PostgreSQL после перезагрузки: " << reloaded.getAll().size() << "\n";
    assert(!reloaded.getAll().empty());

    return 0;
}
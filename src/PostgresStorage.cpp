#include "PostgresStorage.hpp"
#include <libpq-fe.h>
#include <cstdlib>
#include <iostream>
#include <unordered_map>
#include <utility>

namespace {

std::string phoneTypeToDb(PhoneType type) {
    switch (type) {
        case PhoneType::Work:    return "Work";
        case PhoneType::Home:    return "Home";
        case PhoneType::Service: return "Service";
    }
    return "Work";
}

PhoneType dbToPhoneType(const std::string& value) {
    if (value == "Home") return PhoneType::Home;
    if (value == "Service") return PhoneType::Service;
    return PhoneType::Work;
}

class PgConnection {
public:
    explicit PgConnection(const std::string& connInfo)
        : conn_(PQconnectdb(connInfo.c_str())) {}

    ~PgConnection() {
        if (conn_ != nullptr) {
            PQfinish(conn_);
        }
    }

    PgConnection(const PgConnection&) = delete;
    PgConnection& operator=(const PgConnection&) = delete;

    bool isOk() const {
        return conn_ != nullptr && PQstatus(conn_) == CONNECTION_OK;
    }

    std::string lastError() const {
        if (conn_ == nullptr) return "Не удалось выделить память под соединение PostgreSQL.";
        return PQerrorMessage(conn_);
    }

    PGconn* get() const { return conn_; }

private:
    PGconn* conn_ = nullptr;
};

class PgResult {
public:
    explicit PgResult(PGresult* res) : res_(res) {}
    ~PgResult() {
        if (res_ != nullptr) {
            PQclear(res_);
        }
    }

    PgResult(const PgResult&) = delete;
    PgResult& operator=(const PgResult&) = delete;

    bool isOk(ExecStatusType expected = PGRES_COMMAND_OK) const {
        return res_ != nullptr && PQresultStatus(res_) == expected;
    }

    std::string error(PGconn* conn) const {
        if (res_ != nullptr) {
            std::string msg = PQresultErrorMessage(res_);
            if (!msg.empty()) return msg;
        }
        return conn ? PQerrorMessage(conn) : "Неизвестная ошибка PostgreSQL.";
    }

    PGresult* get() const { return res_; }

private:
    PGresult* res_ = nullptr;
};

bool execSimple(PGconn* conn, const char* sql, std::string* errorOut = nullptr) {
    PgResult res(PQexec(conn, sql));
    if (!res.isOk(PGRES_COMMAND_OK)) {
        if (errorOut) *errorOut = res.error(conn);
        return false;
    }
    return true;
}

bool createTablesIfNeeded(PGconn* conn, std::string* errorOut = nullptr) {
    static const char* kCreateSql = R"(
        CREATE TABLE IF NOT EXISTS contacts (
            id INTEGER PRIMARY KEY,
            first_name TEXT NOT NULL,
            last_name TEXT NOT NULL,
            patronymic TEXT NOT NULL DEFAULT '',
            address TEXT NOT NULL DEFAULT '',
            has_birthday BOOLEAN NOT NULL DEFAULT FALSE,
            birth_day INTEGER NOT NULL DEFAULT 0,
            birth_month INTEGER NOT NULL DEFAULT 0,
            birth_year INTEGER NOT NULL DEFAULT 0,
            email TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS contact_phones (
            id SERIAL PRIMARY KEY,
            contact_id INTEGER NOT NULL REFERENCES contacts(id) ON DELETE CASCADE,
            phone_type VARCHAR(16) NOT NULL,
            phone_number TEXT NOT NULL
        );
    )";

    return execSimple(conn, kCreateSql, errorOut);
}

} // namespace

PostgresStorage::PostgresStorage(std::string connInfo)
    : connInfo_(std::move(connInfo)) {}

PostgresStorage::~PostgresStorage() = default;

bool PostgresStorage::ensureSchema(std::string* errorOut) const {
    PgConnection pg(connInfo_);
    if (!pg.isOk()) {
        if (errorOut) *errorOut = pg.lastError();
        return false;
    }
    return createTablesIfNeeded(pg.get(), errorOut);
}

std::vector<Contact> PostgresStorage::loadAll() const {
    std::vector<Contact> contacts;

    PgConnection pg(connInfo_);
    if (!pg.isOk()) {
        std::cerr << "[PostgresStorage] Ошибка подключения: " << pg.lastError() << "\n";
        return contacts;
    }

    std::string err;
    if (!createTablesIfNeeded(pg.get(), &err)) {
        std::cerr << "[PostgresStorage] Ошибка создания таблиц: " << err << "\n";
        return contacts;
    }

    PgResult contactsRes(PQexec(
        pg.get(),
        "SELECT id, first_name, last_name, patronymic, address, "
        "has_birthday, birth_day, birth_month, birth_year, email "
        "FROM contacts ORDER BY id ASC"
    ));

    if (!contactsRes.isOk(PGRES_TUPLES_OK)) {
        std::cerr << "[PostgresStorage] Ошибка чтения contacts: " << contactsRes.error(pg.get()) << "\n";
        return contacts;
    }

    std::unordered_map<int, size_t> indexById;
    int rows = PQntuples(contactsRes.get());
    contacts.reserve(static_cast<size_t>(rows));

    for (int r = 0; r < rows; ++r) {
        Contact c;
        c.id = std::stoi(PQgetvalue(contactsRes.get(), r, 0));
        c.firstName = PQgetvalue(contactsRes.get(), r, 1);
        c.lastName = PQgetvalue(contactsRes.get(), r, 2);
        c.patronymic = PQgetvalue(contactsRes.get(), r, 3);
        c.address = PQgetvalue(contactsRes.get(), r, 4);

        std::string hasBday = PQgetvalue(contactsRes.get(), r, 5);
        c.birthday.isSet = (hasBday == "t" || hasBday == "true" || hasBday == "1");
        c.birthday.day = std::stoi(PQgetvalue(contactsRes.get(), r, 6));
        c.birthday.month = std::stoi(PQgetvalue(contactsRes.get(), r, 7));
        c.birthday.year = std::stoi(PQgetvalue(contactsRes.get(), r, 8));
        c.email = PQgetvalue(contactsRes.get(), r, 9);

        indexById[c.id] = contacts.size();
        contacts.push_back(std::move(c));
    }

    PgResult phonesRes(PQexec(
        pg.get(),
        "SELECT contact_id, phone_type, phone_number FROM contact_phones ORDER BY id ASC"
    ));

    if (!phonesRes.isOk(PGRES_TUPLES_OK)) {
        std::cerr << "[PostgresStorage] Ошибка чтения contact_phones: " << phonesRes.error(pg.get()) << "\n";
        return contacts;
    }

    int phoneRows = PQntuples(phonesRes.get());
    for (int r = 0; r < phoneRows; ++r) {
        int contactId = std::stoi(PQgetvalue(phonesRes.get(), r, 0));
        auto it = indexById.find(contactId);
        if (it != indexById.end()) {
            PhoneNumber p;
            p.type = dbToPhoneType(PQgetvalue(phonesRes.get(), r, 1));
            p.number = PQgetvalue(phonesRes.get(), r, 2);
            contacts[it->second].phoneNumbers.push_back(std::move(p));
        }
    }

    return contacts;
}

bool PostgresStorage::saveAll(const std::vector<Contact>& contacts) const {
    PgConnection pg(connInfo_);
    if (!pg.isOk()) {
        std::cerr << "[PostgresStorage] Ошибка подключения: " << pg.lastError() << "\n";
        return false;
    }

    std::string err;
    if (!createTablesIfNeeded(pg.get(), &err)) {
        std::cerr << "[PostgresStorage] Ошибка создания таблиц: " << err << "\n";
        return false;
    }

    if (!execSimple(pg.get(), "BEGIN", &err)) {
        std::cerr << "[PostgresStorage] Ошибка BEGIN: " << err << "\n";
        return false;
    }

    // Очищаем таблицы и записываем актуальное состояние целиком в одной транзакции
    if (!execSimple(pg.get(), "TRUNCATE TABLE contact_phones, contacts RESTART IDENTITY", &err)) {
        execSimple(pg.get(), "ROLLBACK");
        std::cerr << "[PostgresStorage] Ошибка TRUNCATE: " << err << "\n";
        return false;
    }

    const char* insertContactSql =
        "INSERT INTO contacts "
        "(id, first_name, last_name, patronymic, address, has_birthday, birth_day, birth_month, birth_year, email) "
        "VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10)";

    const char* insertPhoneSql =
        "INSERT INTO contact_phones (contact_id, phone_type, phone_number) VALUES ($1, $2, $3)";

    for (const auto& c : contacts) {
        std::string idStr = std::to_string(c.id);
        std::string hasBdayStr = c.birthday.isSet ? "t" : "f";
        std::string dayStr = std::to_string(c.birthday.day);
        std::string monthStr = std::to_string(c.birthday.month);
        std::string yearStr = std::to_string(c.birthday.year);

        const char* params[10] = {
            idStr.c_str(),
            c.firstName.c_str(),
            c.lastName.c_str(),
            c.patronymic.c_str(),
            c.address.c_str(),
            hasBdayStr.c_str(),
            dayStr.c_str(),
            monthStr.c_str(),
            yearStr.c_str(),
            c.email.c_str()
        };

        PgResult insRes(PQexecParams(
            pg.get(), insertContactSql, 10, nullptr, params, nullptr, nullptr, 0
        ));

        if (!insRes.isOk(PGRES_COMMAND_OK)) {
            std::cerr << "[PostgresStorage] Ошибка вставки контакта: " << insRes.error(pg.get()) << "\n";
            execSimple(pg.get(), "ROLLBACK");
            return false;
        }

        for (const auto& p : c.phoneNumbers) {
            std::string typeStr = phoneTypeToDb(p.type);
            const char* pParams[3] = {
                idStr.c_str(),
                typeStr.c_str(),
                p.number.c_str()
            };

            PgResult pRes(PQexecParams(
                pg.get(), insertPhoneSql, 3, nullptr, pParams, nullptr, nullptr, 0
            ));

            if (!pRes.isOk(PGRES_COMMAND_OK)) {
                std::cerr << "[PostgresStorage] Ошибка вставки телефона: " << pRes.error(pg.get()) << "\n";
                execSimple(pg.get(), "ROLLBACK");
                return false;
            }
        }
    }

    if (!execSimple(pg.get(), "COMMIT", &err)) {
        std::cerr << "[PostgresStorage] Ошибка COMMIT: " << err << "\n";
        execSimple(pg.get(), "ROLLBACK");
        return false;
    }

    return true;
}
#include "Contact.hpp"
#include "FileStorage.hpp"
#include "IStorage.hpp"
#include "PhoneBook.hpp"
#include "PostgresStorage.hpp"
#include "Validator.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <memory>
#include <string>

namespace {

QString phoneTypeToRu(PhoneType type) {
    switch (type) {
        case PhoneType::Work:    return "Рабочий";
        case PhoneType::Home:    return "Домашний";
        case PhoneType::Service: return "Служебный";
    }
    return "Рабочий";
}

QString formatDate(const Date& d) {
    if (!d.isSet) return "";
    return QString("%1.%2.%3")
        .arg(d.day, 2, 10, QChar('0'))
        .arg(d.month, 2, 10, QChar('0'))
        .arg(d.year, 4, 10, QChar('0'));
}

QString formatPhones(const std::vector<PhoneNumber>& phones) {
    QStringList parts;
    for (const auto& p : phones) {
        parts << QString("%1: %2").arg(phoneTypeToRu(p.type), QString::fromStdString(p.number));
    }
    return parts.join("; ");
}

} // namespace

class ContactDialog : public QDialog {
public:
    explicit ContactDialog(QWidget* parent = nullptr, const Contact* existing = nullptr)
        : QDialog(parent) {
        setWindowTitle(existing ? "Редактировать контакт" : "Добавить контакт");
        resize(480, 440);

        auto* mainLayout = new QVBoxLayout(this);
        auto* form = new QFormLayout();

        lastNameEdit_ = new QLineEdit(this);
        firstNameEdit_ = new QLineEdit(this);
        patronymicEdit_ = new QLineEdit(this);
        addressEdit_ = new QLineEdit(this);
        emailEdit_ = new QLineEdit(this);

        hasBirthdayCheck_ = new QCheckBox("Указать дату рождения", this);
        birthdayEdit_ = new QDateEdit(QDate(2000, 1, 1), this);
        birthdayEdit_->setCalendarPopup(true);
        birthdayEdit_->setDisplayFormat("dd.MM.yyyy");
        birthdayEdit_->setEnabled(false);
        connect(hasBirthdayCheck_, &QCheckBox::toggled, birthdayEdit_, &QDateEdit::setEnabled);

        auto* bdayLayout = new QHBoxLayout();
        bdayLayout->addWidget(hasBirthdayCheck_);
        bdayLayout->addWidget(birthdayEdit_);

        form->addRow("Фамилия *:", lastNameEdit_);
        form->addRow("Имя *:", firstNameEdit_);
        form->addRow("Отчество:", patronymicEdit_);
        form->addRow("Адрес:", addressEdit_);
        form->addRow("Дата рождения:", bdayLayout);
        form->addRow("Email *:", emailEdit_);
        mainLayout->addLayout(form);

        mainLayout->addWidget(new QLabel("Телефоны * (нужен минимум 1):", this));
        phonesTable_ = new QTableWidget(0, 2, this);
        phonesTable_->setHorizontalHeaderLabels({"Тип", "Номер"});
        phonesTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        phonesTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
        mainLayout->addWidget(phonesTable_);

        auto* phoneBtns = new QHBoxLayout();
        auto* addPhoneBtn = new QPushButton("Добавить телефон", this);
        auto* delPhoneBtn = new QPushButton("Удалить выбранный", this);
        phoneBtns->addWidget(addPhoneBtn);
        phoneBtns->addWidget(delPhoneBtn);
        phoneBtns->addStretch();
        mainLayout->addLayout(phoneBtns);

        connect(addPhoneBtn, &QPushButton::clicked, this, [this]() {
            addPhoneRow(PhoneType::Work, "");
        });
        connect(delPhoneBtn, &QPushButton::clicked, this, [this]() {
            int row = phonesTable_->currentRow();
            if (row >= 0) phonesTable_->removeRow(row);
        });

        if (existing) {
            lastNameEdit_->setText(QString::fromStdString(existing->lastName));
            firstNameEdit_->setText(QString::fromStdString(existing->firstName));
            patronymicEdit_->setText(QString::fromStdString(existing->patronymic));
            addressEdit_->setText(QString::fromStdString(existing->address));
            emailEdit_->setText(QString::fromStdString(existing->email));

            if (existing->birthday.isSet) {
                hasBirthdayCheck_->setChecked(true);
                birthdayEdit_->setDate(QDate(
                    existing->birthday.year,
                    existing->birthday.month,
                    existing->birthday.day
                ));
            }
            for (const auto& p : existing->phoneNumbers) {
                addPhoneRow(p.type, QString::fromStdString(p.number));
            }
        } else {
            addPhoneRow(PhoneType::Work, "");
        }

        auto* buttons = new QDialogButtonBox(
            QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this
        );
        connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
            Contact c = buildContact();
            ValidationResult res = Validator::validateContact(c, true);
            if (!res.ok) {
                QMessageBox::warning(this, "Ошибка валидации", QString::fromStdString(res.error));
                return;
            }
            resultContact_ = c;
            accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        mainLayout->addWidget(buttons);
    }

    Contact getContact() const { return resultContact_; }

private:
    void addPhoneRow(PhoneType type, const QString& number) {
        int row = phonesTable_->rowCount();
        phonesTable_->insertRow(row);

        auto* combo = new QComboBox(phonesTable_);
        combo->addItem("Рабочий", static_cast<int>(PhoneType::Work));
        combo->addItem("Домашний", static_cast<int>(PhoneType::Home));
        combo->addItem("Служебный", static_cast<int>(PhoneType::Service));
        combo->setCurrentIndex(static_cast<int>(type));

        auto* numEdit = new QLineEdit(number, phonesTable_);
        numEdit->setPlaceholderText("+7(812)123-45-67");

        phonesTable_->setCellWidget(row, 0, combo);
        phonesTable_->setCellWidget(row, 1, numEdit);
    }

    Contact buildContact() const {
        Contact c;
        c.lastName = lastNameEdit_->text().toStdString();
        c.firstName = firstNameEdit_->text().toStdString();
        c.patronymic = patronymicEdit_->text().toStdString();
        c.address = addressEdit_->text().toStdString();
        c.email = emailEdit_->text().toStdString();

        if (hasBirthdayCheck_->isChecked()) {
            QDate d = birthdayEdit_->date();
            c.birthday.isSet = true;
            c.birthday.day = d.day();
            c.birthday.month = d.month();
            c.birthday.year = d.year();
        }

        for (int r = 0; r < phonesTable_->rowCount(); ++r) {
            auto* combo = qobject_cast<QComboBox*>(phonesTable_->cellWidget(r, 0));
            auto* numEdit = qobject_cast<QLineEdit*>(phonesTable_->cellWidget(r, 1));
            if (!combo || !numEdit) continue;

            QString num = numEdit->text().trimmed();
            if (num.isEmpty()) continue;

            PhoneNumber p;
            p.type = static_cast<PhoneType>(combo->currentData().toInt());
            p.number = num.toStdString();
            c.phoneNumbers.push_back(p);
        }
        return c;
    }

    QLineEdit* lastNameEdit_;
    QLineEdit* firstNameEdit_;
    QLineEdit* patronymicEdit_;
    QLineEdit* addressEdit_;
    QLineEdit* emailEdit_;
    QCheckBox* hasBirthdayCheck_;
    QDateEdit* birthdayEdit_;
    QTableWidget* phonesTable_;
    Contact resultContact_;
};

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(PhoneBook& book, const QString& modeTitle, QWidget* parent = nullptr)
        : QMainWindow(parent), book_(book) {
        setWindowTitle("Телефонный справочник — " + modeTitle);
        resize(940, 540);

        auto* central = new QWidget(this);
        auto* root = new QVBoxLayout(central);

        auto* topBar = new QHBoxLayout();
        searchEdit_ = new QLineEdit(this);
        searchEdit_->setPlaceholderText("Поиск по ФИО, адресу, email или телефону...");
        auto* addBtn = new QPushButton("Добавить", this);
        auto* editBtn = new QPushButton("Редактировать", this);
        auto* deleteBtn = new QPushButton("Удалить", this);

        topBar->addWidget(searchEdit_, 1);
        topBar->addWidget(addBtn);
        topBar->addWidget(editBtn);
        topBar->addWidget(deleteBtn);
        root->addLayout(topBar);

        table_ = new QTableWidget(0, 7, this);
        table_->setHorizontalHeaderLabels({
            "ID", "Фамилия", "Имя", "Отчество", "Дата рождения", "Email", "Телефоны"
        });
        table_->setSelectionBehavior(QAbstractItemView::SelectRows);
        table_->setSelectionMode(QAbstractItemView::SingleSelection);
        table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
        table_->horizontalHeader()->setStretchLastSection(true);
        root->addWidget(table_);

        setCentralWidget(central);

        connect(searchEdit_, &QLineEdit::textChanged, this, [this]() { refreshTable(); });
        connect(addBtn, &QPushButton::clicked, this, [this]() { onAdd(); });
        connect(editBtn, &QPushButton::clicked, this, [this]() { onEdit(); });
        connect(deleteBtn, &QPushButton::clicked, this, [this]() { onDelete(); });
        connect(table_->horizontalHeader(), &QHeaderView::sectionClicked, this, [this](int col) {
            onSort(col);
        });

        refreshTable();
    }

private:
    void refreshTable() {
        auto list = book_.search(searchEdit_->text().toStdString());
        table_->setRowCount(static_cast<int>(list.size()));

        for (int r = 0; r < static_cast<int>(list.size()); ++r) {
            const Contact& c = list[static_cast<size_t>(r)];
            table_->setItem(r, 0, new QTableWidgetItem(QString::number(c.id)));
            table_->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(c.lastName)));
            table_->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(c.firstName)));
            table_->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(c.patronymic)));
            table_->setItem(r, 4, new QTableWidgetItem(formatDate(c.birthday)));
            table_->setItem(r, 5, new QTableWidgetItem(QString::fromStdString(c.email)));
            table_->setItem(r, 6, new QTableWidgetItem(formatPhones(c.phoneNumbers)));
        }
    }

    int selectedContactId() const {
        int row = table_->currentRow();
        if (row < 0) return -1;
        auto* item = table_->item(row, 0);
        return item ? item->text().toInt() : -1;
    }

    void onAdd() {
        ContactDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            std::string err;
            if (!book_.addContact(dlg.getContact(), err, true)) {
                QMessageBox::warning(this, "Ошибка", QString::fromStdString(err));
                return;
            }
            refreshTable();
        }
    }

    void onEdit() {
        int id = selectedContactId();
        if (id < 0) {
            QMessageBox::information(this, "Выбор", "Выберите контакт в таблице.");
            return;
        }

        const Contact* target = nullptr;
        for (const auto& c : book_.getAll()) {
            if (c.id == id) {
                target = &c;
                break;
            }
        }
        if (!target) return;

        ContactDialog dlg(this, target);
        if (dlg.exec() == QDialog::Accepted) {
            std::string err;
            if (!book_.updateContact(id, dlg.getContact(), err, true)) {
                QMessageBox::warning(this, "Ошибка", QString::fromStdString(err));
                return;
            }
            refreshTable();
        }
    }

    void onDelete() {
        int id = selectedContactId();
        if (id < 0) {
            QMessageBox::information(this, "Выбор", "Выберите контакт в таблице.");
            return;
        }
        if (QMessageBox::question(this, "Удаление", "Удалить выбранный контакт?") == QMessageBox::Yes) {
            book_.removeContact(id, true);
            refreshTable();
        }
    }

    void onSort(int col) {
        SortField field = SortField::Id;
        if (col == 1) field = SortField::LastName;
        else if (col == 2) field = SortField::FirstName;
        else if (col == 4) field = SortField::BirthDate;
        else if (col == 5) field = SortField::Email;
        else if (col != 0) return;

        if (lastSortCol_ == col) {
            sortAsc_ = !sortAsc_;
        } else {
            lastSortCol_ = col;
            sortAsc_ = true;
        }

        book_.sortBy(field, sortAsc_);
        book_.save();
        refreshTable();
    }

    PhoneBook& book_;
    QLineEdit* searchEdit_;
    QTableWidget* table_;
    int lastSortCol_ = -1;
    bool sortAsc_ = true;
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    bool useFile = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--file") {
            useFile = true;
            break;
        }
    }

    std::unique_ptr<IStorage> storage;
    QString modeTitle;

    if (useFile) {
        storage = std::make_unique<FileStorage>("contacts.txt");
        modeTitle = "Файл (contacts.txt)";
    } else {
        const std::string connStr =
            "host=localhost port=5432 dbname=phonebook_db user=postgres password=postgres";
        auto pg = std::make_unique<PostgresStorage>(connStr);
        std::string err;
        if (!pg->ensureSchema(&err)) {
            QMessageBox::critical(
                nullptr, "Ошибка PostgreSQL",
                "Не удалось подключиться к базе данных:\n" + QString::fromStdString(err)
            );
            return 1;
        }
        storage = std::move(pg);
        modeTitle = "PostgreSQL";
    }

    PhoneBook book(*storage);
    MainWindow window(book, modeTitle);
    window.show();
    return app.exec();
}
#pragma once

#include <iostream>
#include <string>
#include <vector>


enum class PhoneType{
    Work,
    Home,
    Service
};


struct PhoneNumber {
    std::string number;
    PhoneType type;
};


struct Date{
    bool isSet = false;
    int day = 0;
    int month = 0;
    int year = 0;
};

struct Contact{
    int id = 0;
    std::string firstName;
    std::string lastName;
    std::string patronymic;
    std::string address;
    Date birthday;
    std::string email;
    std::vector<PhoneNumber> phoneNumbers;
};
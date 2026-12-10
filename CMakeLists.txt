cmake_minimum_required(VERSION 3.16)
project(phonebook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CORE_SOURCES
    src/Validator.cpp
    src/FileStorage.cpp
    src/PhoneBook.cpp
)

# Основное консольное приложение
add_executable(phonebook
    src/main.cpp
    ${CORE_SOURCES}
)
target_include_directories(phonebook PRIVATE include)
target_compile_options(phonebook PRIVATE -Wall -Wextra)

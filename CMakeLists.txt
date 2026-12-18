cmake_minimum_required(VERSION 3.16)
project(phonebook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBPQ REQUIRED libpq)

find_package(Qt6 COMPONENTS Widgets REQUIRED)

set(CORE_SOURCES
    src/Validator.cpp
    src/FileStorage.cpp
    src/PostgresStorage.cpp
    src/PhoneBook.cpp
)

add_executable(phonebook_cli
    src/main.cpp
    ${CORE_SOURCES}
)
target_include_directories(phonebook_cli PRIVATE include ${LIBPQ_INCLUDE_DIRS})
target_link_libraries(phonebook_cli PRIVATE ${LIBPQ_LIBRARIES})
target_compile_options(phonebook_cli PRIVATE -Wall -Wextra)

add_executable(phonebook_gui
    src/gui_main.cpp
    ${CORE_SOURCES}
)
target_include_directories(phonebook_gui PRIVATE include ${LIBPQ_INCLUDE_DIRS})
target_link_libraries(phonebook_gui PRIVATE Qt6::Widgets ${LIBPQ_LIBRARIES})
target_compile_options(phonebook_gui PRIVATE -Wall -Wextra)
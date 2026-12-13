#include "Courier.h"
#include <utility>
#include <stdexcept>

Courier::Courier(int id, std::string name) : id_(id), name_(std::move(name)) {
    if (id <= 0 || name_.find_first_not_of(" \t\r\n") == std::string::npos ||
        name_.find_first_of("\r\n") != std::string::npos)
        throw std::invalid_argument("Проверьте ID и имя курьера.");
}

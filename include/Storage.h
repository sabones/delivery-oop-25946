#pragma once
#include "DeliveryService.h"
#include <filesystem>

class Storage {
public:
    static void save(const DeliveryService& service, const std::filesystem::path& file);
    static void load(DeliveryService& service, const std::filesystem::path& file);
};

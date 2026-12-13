#include "DeliveryService.h"
#include "BikeCourier.h"
#include "FootCourier.h"
#include <stdexcept>

int DeliveryService::addOrder(const std::string& recipient, const std::string& address, double km) {
    int id = static_cast<int>(orders_.size()) + 1;
    orders_.emplace_back(id, recipient, address, km);
    return id;
}

int DeliveryService::addCourier(const std::string& name, const std::string& type) {
    int id = static_cast<int>(couriers_.size()) + 1;
    if (type == "Пеший")
        couriers_.push_back(std::make_unique<FootCourier>(id, name));
    else if (type == "Велокурьер")
        couriers_.push_back(std::make_unique<BikeCourier>(id, name));
    else
        throw std::invalid_argument("Неизвестный тип курьера.");
    return id;
}

// Записи не удаляются и хранятся в порядке создания.
Order& DeliveryService::findOrder(int id) {
    if (id < 1 || static_cast<size_t>(id) > orders_.size())
        throw std::out_of_range("Заказ не найден.");
    return orders_[id - 1];
}

const Courier& DeliveryService::findCourier(int id) const {
    if (id < 1 || static_cast<size_t>(id) > couriers_.size())
        throw std::out_of_range("Курьер не найден.");
    return *couriers_[id - 1];
}

void DeliveryService::assignCourier(int orderId, int courierId) {
    findOrder(orderId).assignCourier(findCourier(courierId));
}

int DeliveryService::distributeOrders() {
    // Индекс совпадает с ID. Нулевой элемент не используется.
    std::vector<int> load(couriers_.size() + 1, 0);
    for (const auto& order : orders_) {
        if (order.active())
            ++load.at(order.courierId());
    }

    int count = 0;
    for (auto& order : orders_) {
        if (order.status() != OrderStatus::Created)
            continue;
        int best = 0;
        for (const auto& courier : couriers_) {
            if (!courier->canDeliver(order.distance()))
                continue;
            int id = courier->id();
            if (best == 0 || load[id] < load[best] ||
                (load[id] == load[best] && id < best))
                best = id;
        }
        if (best != 0) {
            order.assignCourier(findCourier(best));
            ++load[best];
            ++count;
        }
    }
    return count;
}

#include "Order.h"
#include <cmath>
#include <stdexcept>
#include <utility>

Order::Order(int id, std::string recipient, std::string address, double distance)
    : id_(id), recipient_(std::move(recipient)), address_(std::move(address)), distance_(distance) {
    for (const auto* field : {&recipient_, &address_}) {
        if (field->find_first_not_of(" \t\r\n") == std::string::npos ||
            field->find_first_of("\r\n") != std::string::npos)
            throw std::invalid_argument("Укажите получателя и адрес одной строкой каждый.");
    }
    if (id <= 0 || !std::isfinite(distance) || distance <= 0)
        throw std::invalid_argument("ID и расстояние должны быть положительными.");
}

bool Order::active() const {
    return status_ == OrderStatus::Assigned || status_ == OrderStatus::InTransit;
}

void Order::assignCourier(const Courier& courier) {
    if (status_ != OrderStatus::Created)
        throw std::logic_error("Назначать курьера можно только новому заказу.");
    if (!courier.canDeliver(distance_))
        throw std::logic_error("Слишком далеко для этого курьера.");
    courierId_ = courier.id();
    status_ = OrderStatus::Assigned;
}

void Order::changeStatus(OrderStatus next) {
    bool start = status_ == OrderStatus::Assigned && next == OrderStatus::InTransit;
    bool finish = status_ == OrderStatus::InTransit && next == OrderStatus::Delivered;
    bool cancel = (status_ == OrderStatus::Created || status_ == OrderStatus::Assigned)
                  && next == OrderStatus::Cancelled;
    if (!start && !finish && !cancel)
        throw std::logic_error("Такой переход между статусами запрещён.");
    status_ = next;
}

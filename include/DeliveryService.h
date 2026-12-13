#pragma once
#include "Order.h"
#include <memory>
#include <vector>

class DeliveryService {
    std::vector<Order> orders_;
    std::vector<std::unique_ptr<Courier>> couriers_;

public:
    const auto& orders() const { return orders_; }
    const auto& couriers() const { return couriers_; }
    int addOrder(const std::string& recipient, const std::string& address, double km);
    int addCourier(const std::string& name, const std::string& type);
    Order& findOrder(int id);
    const Courier& findCourier(int id) const;
    void assignCourier(int orderId, int courierId);
    int distributeOrders();
};

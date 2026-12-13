#pragma once
#include "Courier.h"

enum class OrderStatus { Created, Assigned, InTransit, Delivered, Cancelled };

class Order {
    int id_;
    std::string recipient_;
    std::string address_;
    double distance_;
    int courierId_ = 0;
    OrderStatus status_ = OrderStatus::Created;

public:
    Order(int id, std::string recipient, std::string address, double distance);
    int id() const { return id_; }
    const std::string& recipient() const { return recipient_; }
    const std::string& address() const { return address_; }
    double distance() const { return distance_; }
    int courierId() const { return courierId_; }
    OrderStatus status() const { return status_; }
    bool active() const;
    void assignCourier(const Courier& courier);
    void changeStatus(OrderStatus next);
};

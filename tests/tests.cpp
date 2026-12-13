#include "Storage.h"
#include <fstream>
#include <iostream>
#include <stdexcept>

using S = OrderStatus;

void check(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}

template<class Action>
bool rejected(Action action) {
    try {
        action();
    } catch (const std::logic_error&) {
        return true;
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

void transitions() {
    DeliveryService service;
    service.addCourier("Иван", "Пеший");
    const bool allowed[5][5] = {
        {false, true,  false, false, true},
        {false, false, true,  false, true},
        {false, false, false, true,  false},
        {false, false, false, false, false},
        {false, false, false, false, false}
    };
    for (int from = 0; from < 5; ++from) {
        for (int to = 0; to < 5; ++to) {
            Order order(1, "А", "Б", 3);
            if (from >= 1 && from <= 3)
                order.assignCourier(service.findCourier(1));
            if (from == 2 || from == 3)
                order.changeStatus(S::InTransit);
            if (from == 3 || from == 4)
                order.changeStatus(static_cast<S>(from));
            int previous = order.courierId();
            bool failed = rejected([&] {
                if (to == 1)
                    order.assignCourier(service.findCourier(1));
                else
                    order.changeStatus(static_cast<S>(to));
            });
            check(failed != allowed[from][to], "transition");
            check(order.status() == static_cast<S>(failed ? from : to), "status");
            check(order.courierId() == (!failed && to == 1 ? 1 : previous), "courier");
        }
    }
}

void distribution() {
    DeliveryService service;
    check(service.distributeOrders() == 0, "empty");
    check(rejected([&] { service.addOrder(" ", "А", 1); }), "name");
    check(rejected([&] { service.addOrder("Б", "А", -1); }), "distance");
    check(rejected([&] { service.findOrder(0); }), "id");
    for (double km : {3.0, 3.0, 2.0, 3.01, 10.0, 10.1})
        service.addOrder("А", "Б", km);
    check(service.distributeOrders() == 0, "no couriers");
    service.addCourier("А", "Пеший");
    service.addCourier("Б", "Велокурьер");
    check(rejected([&] { service.assignCourier(4, 1); }), "too far");
    check(rejected([&] { service.assignCourier(1, 3); }), "missing courier");
    check(service.distributeOrders() == 5, "count");
    int expected[] = {1, 2, 1, 2, 2, 0};
    for (const auto& order : service.orders())
        check(order.courierId() == expected[order.id() - 1], "distribution");
    check(service.distributeOrders() == 0, "repeat");
    service.findOrder(2).changeStatus(S::Cancelled);
    service.findOrder(4).changeStatus(S::InTransit);
    service.findOrder(4).changeStatus(S::Delivered);
    service.findOrder(1).changeStatus(S::InTransit);
    service.addOrder("В", "Г", 2);
    service.distributeOrders();
    check(service.findOrder(7).courierId() == 2, "active load");
}

void storage() {
    const auto path = std::filesystem::path("delivery-test.txt");
    check(!std::filesystem::exists(path) && !std::filesystem::exists("delivery-test.txt.tmp"),
          "test path already in use");
    DeliveryService source, copy;
    Storage::save(source, path);
    Storage::load(copy, path);
    source.addCourier("Иван Иванов", "Пеший");
    source.addCourier("Пётр", "Велокурьер");
    for (int i = 1; i <= 6; ++i)
        source.addOrder("Имя \"А\"", "Дом 1\\2", 0.123456789012345);
    for (int id : {2, 3, 4, 5})
        source.assignCourier(id, 2);
    source.findOrder(3).changeStatus(S::InTransit);
    source.findOrder(4).changeStatus(S::InTransit);
    source.findOrder(4).changeStatus(S::Delivered);
    source.findOrder(5).changeStatus(S::Cancelled);
    source.findOrder(6).changeStatus(S::Cancelled);
    Storage::save(source, path);
    Storage::load(copy, path);
    check(copy.orders().size() == 6 && copy.couriers().size() == 2, "sizes");
    check(copy.findCourier(1).name() == "Иван Иванов" && copy.findCourier(2).canDeliver(10), "types");
    for (const auto& order : source.orders()) {
        const auto& loaded = copy.findOrder(order.id());
        check(loaded.status() == order.status() && loaded.address() == order.address()
              && loaded.recipient() == order.recipient() && loaded.distance() == order.distance()
              && loaded.courierId() == order.courierId(), "round trip");
    }
    for (auto bad : {"", "DELIVERY1 1 1\n", "DELIVERY1 0 0 END extra",
                     "DELIVERY1 0 1\n1 A B 1 0 2 END", "DELIVERY1 0 1\n1 A B 1 0 9 END",
                     "DELIVERY1 0 1\n1 A B 1 1 1 END", "DELIVERY1 1 1\n1 Пеший A\n1 A B 5 1 1 END",
                     "DELIVERY1 1 1\n1 Пеший A\n1 A B 2 1 0 END", "DELIVERY1 0 1\n2 A B 1 0 0 END",
                     "DELIVERY1 0 1\n1 A B 1 0 0", "DELIVERY1 0 1\n1 A B 1 0 1 END"}) {
        std::ofstream(path, std::ios::trunc) << bad;
        check(rejected([&] { Storage::load(copy, path); }), "bad input");
        check(copy.orders().size() == 6 && copy.findOrder(4).status() == S::Delivered, "rollback");
    }
    check(copy.addOrder("А", "Б", 2) == 7, "next id");
    std::filesystem::remove(path);
}

int main() {
    transitions();
    distribution();
    storage();
    std::cout << "All checks passed\n";
}

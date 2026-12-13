#include "Storage.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#endif

using Status = OrderStatus;
const char* statusNames[] = {"Создан", "Назначен курьер", "В доставке", "Доставлен", "Отменён"};

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line))
        throw std::ios_base::failure("Ввод завершён");
    return line;
}

template<class T>
T number(const std::string& prompt) {
    auto line = readLine(prompt);
    std::replace(line.begin(), line.end(), ',', '.');
    std::istringstream input(line);
    T value;
    char extra;
    if (!(input >> value) || (input >> extra))
        throw std::invalid_argument("Введите число без лишних символов.");
    return value;
}

void printOrder(const Order& order, const DeliveryService& service) {
    std::cout << "№" << order.id() << " | " << order.recipient() << " | " << order.address()
              << " | " << order.distance() << " км | " << statusNames[static_cast<int>(order.status())];
    if (order.courierId()) {
        const auto& courier = service.findCourier(order.courierId());
        std::cout << " | Курьер №" << courier.id() << " " << courier.name() << " (" << courier.getType() << ")";
    }
    std::cout << '\n';
}

void execute(int choice, DeliveryService& service) {
    switch (choice) {
    case 1: {
        auto name = readLine("Получатель: ");
        auto address = readLine("Адрес: ");
        double km = number<double>("Расстояние в км: ");
        int id = service.addOrder(name, address, km);
        std::cout << "Создан заказ №" << id << '\n';
        if (km > 10)
            std::cout << "За пределами дальности всех курьеров. Заказ останется без назначения.\n";
        break;
    }
    case 2: {
        auto name = readLine("Имя курьера: ");
        int type = number<int>("1 — пеший (до 3 км), 2 — велокурьер (до 10 км): ");
        if (type != 1 && type != 2)
            throw std::invalid_argument("Выберите 1 или 2.");
        int id = service.addCourier(name, type == 1 ? "Пеший" : "Велокурьер");
        std::cout << "Добавлен курьер №" << id << '\n';
        break;
    }
    case 3: {
        int id = number<int>("Номер заказа: ");
        service.assignCourier(id, number<int>("Номер курьера: "));
        printOrder(service.findOrder(id), service);
        break;
    }
    case 4:
        std::cout << "Назначено заказов: " << service.distributeOrders() << '\n';
        break;
    case 5: {
        auto& order = service.findOrder(number<int>("Номер заказа: "));
        printOrder(order, service);
        int action = number<int>("1 — начать доставку, 2 — завершить, 3 — отменить: ");
        if (action < 1 || action > 3)
            throw std::invalid_argument("Выберите действие от 1 до 3.");
        const Status actions[] = {Status::InTransit, Status::Delivered, Status::Cancelled};
        order.changeStatus(actions[action - 1]);
        printOrder(order, service);
        break;
    }
    case 6:
        if (service.orders().empty())
            std::cout << "Заказов нет.\n";
        for (const auto& order : service.orders())
            printOrder(order, service);
        break;
    case 7:
        if (service.couriers().empty())
            std::cout << "Курьеров нет.\n";
        for (const auto& courier : service.couriers())
            std::cout << "№" << courier->id() << " | " << courier->name() << " | " << courier->getType() << '\n';
        break;
    case 8:
        printOrder(service.findOrder(number<int>("Номер заказа: ")), service);
        break;
    default:
        throw std::invalid_argument("Выберите пункт от 0 до 9.");
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    DeliveryService service;
    const auto file = std::filesystem::path("delivery.txt");
    try {
        if (std::filesystem::exists(file))
            Storage::load(service, file);
    } catch (const std::exception& error) {
        std::cerr << "Загрузка прервана. Проверьте delivery.txt. " << error.what() << '\n';
        return 1;
    }

    while (true) {
        std::cout << "\nУправление доставкой\n"
                     "1. Создать заказ          2. Добавить курьера\n"
                     "3. Назначить курьера      4. Автораспределение\n"
                     "5. Изменить статус        6. Все заказы\n"
                     "7. Все курьеры            8. Найти заказ\n"
                     "9. Сохранить              0. Сохранить и выйти\n";
        try {
            int choice = number<int>("Выбор: ");
            if (choice == 0 || choice == 9) {
                Storage::save(service, file);
                std::cout << "Данные сохранены.\n";
                if (choice == 0)
                    return 0;
            } else {
                execute(choice, service);
            }
        } catch (const std::ios_base::failure&) {
            std::cerr << "Ввод завершён. Изменения после последнего сохранения потеряны.\n";
            return 1;
        } catch (const std::exception& error) {
            std::cerr << "Ошибка: " << error.what() << '\n';
        }
    }
}

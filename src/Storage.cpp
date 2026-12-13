#include "Storage.h"
#include <fstream>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include <utility>

namespace fs = std::filesystem;

void Storage::save(const DeliveryService& service, const fs::path& file) {
    auto temp = file;
    temp += ".tmp";
    std::ofstream out(temp);
    out << "DELIVERY1 " << service.couriers().size() << ' ' << service.orders().size() << '\n';
    for (const auto& courier : service.couriers())
        out << courier->id() << ' ' << courier->getType() << ' ' << std::quoted(courier->name()) << '\n';

    out << std::setprecision(std::numeric_limits<double>::max_digits10);
    for (const auto& order : service.orders()) {
        out << order.id() << ' ' << std::quoted(order.recipient()) << ' '
            << std::quoted(order.address()) << ' ' << order.distance() << ' '
            << order.courierId() << ' ' << static_cast<int>(order.status()) << '\n';
    }
    out << "END\n";
    out.close();
    if (!out)
        throw std::runtime_error("Не удалось записать временный файл.");
    fs::rename(temp, file);
}

void Storage::load(DeliveryService& service, const fs::path& file) {
    std::ifstream in(file);
    std::string version;
    int courierCount, orderCount;
    if (!(in >> version >> courierCount >> orderCount) || version != "DELIVERY1" ||
        courierCount < 0 || orderCount < 0)
        throw std::runtime_error("Ошибка чтения заголовка файла.");

    DeliveryService restored;
    for (int i = 0; i < courierCount; ++i) {
        int id;
        std::string type, name;
        if (!(in >> id >> type >> std::quoted(name)) || id != i + 1)
            throw std::runtime_error("Повреждена запись курьера.");
        restored.addCourier(name, type);
    }
    for (int i = 0; i < orderCount; ++i) {
        int id, courierId, code;
        std::string recipient, address;
        double km;
        if (!(in >> id >> std::quoted(recipient) >> std::quoted(address) >> km >> courierId >> code)
            || id != i + 1 || code < 0 || code > static_cast<int>(OrderStatus::Cancelled))
            throw std::runtime_error("Повреждена запись заказа.");

        // Повторяем допустимый путь к сохранённому статусу.
        restored.addOrder(recipient, address, km);
        auto& order = restored.findOrder(id);
        auto status = static_cast<OrderStatus>(code);
        if (courierId != 0)
            restored.assignCourier(id, courierId);
        if (status == OrderStatus::InTransit || status == OrderStatus::Delivered)
            order.changeStatus(OrderStatus::InTransit);
        if (status == OrderStatus::Delivered || status == OrderStatus::Cancelled)
            order.changeStatus(status);
        if (order.status() != status)
            throw std::runtime_error("Статус не согласуется с назначением курьера.");
    }
    std::string end;
    if (!(in >> end) || end != "END")
        throw std::runtime_error("Нет конца файла или число записей неверно.");
    in >> std::ws;
    if (!in.eof() || in.bad())
        throw std::runtime_error("Ошибка чтения или лишние записи в файле.");
    service = std::move(restored);
}

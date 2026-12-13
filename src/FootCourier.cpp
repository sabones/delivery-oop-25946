#include "FootCourier.h"

bool FootCourier::canDeliver(double km) const {
    return km > 0 && km <= 3;
}

std::string FootCourier::getType() const {
    return "Пеший";
}

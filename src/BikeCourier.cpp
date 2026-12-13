#include "BikeCourier.h"

bool BikeCourier::canDeliver(double km) const {
    return km > 0 && km <= 10;
}

std::string BikeCourier::getType() const {
    return "Велокурьер";
}

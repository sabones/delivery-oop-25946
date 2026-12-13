#pragma once
#include "Courier.h"

class FootCourier final : public Courier {
public:
    using Courier::Courier;
    bool canDeliver(double km) const override;
    std::string getType() const override;
};

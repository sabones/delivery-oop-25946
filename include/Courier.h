#pragma once
#include <string>

class Courier {
    int id_;
    std::string name_;

public:
    Courier(int id, std::string name);
    virtual ~Courier() = default;
    int id() const { return id_; }
    const std::string& name() const { return name_; }
    virtual bool canDeliver(double km) const = 0;
    virtual std::string getType() const = 0;
};

#ifndef TRITON_DRIVERS_DRIVER_H
#define TRITON_DRIVERS_DRIVER_H

#include <triton/common/types.h>

namespace triton {
namespace drivers {

class Driver {
public:
    Driver();
    virtual ~Driver();

    virtual void Activate();
    virtual int Reset();
    virtual void Deactivate();
};

class DriverManager {
public:
    static constexpr size_t MAX_DRIVERS = 256;

    DriverManager();
    void AddDriver(Driver* driver);
    void ActivateAll();
    size_t Count() const { return num_drivers_; }

private:
    Driver* drivers_[MAX_DRIVERS];
    size_t num_drivers_;
};

} // namespace drivers
} // namespace triton

#endif // TRITON_DRIVERS_DRIVER_H

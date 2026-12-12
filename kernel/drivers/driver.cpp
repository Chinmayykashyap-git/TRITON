#include <triton/drivers/driver.h>

namespace triton {
namespace drivers {

Driver::Driver() {}
Driver::~Driver() {}
void Driver::Activate() {}
int Driver::Reset() { return 0; }
void Driver::Deactivate() {}

DriverManager::DriverManager() : num_drivers_(0) {
    for (size_t i = 0; i < MAX_DRIVERS; ++i) {
        drivers_[i] = nullptr;
    }
}

void DriverManager::AddDriver(Driver* driver) {
    if (!driver || num_drivers_ >= MAX_DRIVERS) return;
    drivers_[num_drivers_++] = driver;
}

void DriverManager::ActivateAll() {
    for (size_t i = 0; i < num_drivers_; ++i) {
        if (drivers_[i]) {
            drivers_[i]->Activate();
        }
    }
}

} // namespace drivers
} // namespace triton

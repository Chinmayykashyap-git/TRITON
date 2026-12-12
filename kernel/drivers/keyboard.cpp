#include <triton/drivers/keyboard.h>

namespace triton {
namespace drivers {

KeyboardEventHandler::KeyboardEventHandler() {}
KeyboardEventHandler::~KeyboardEventHandler() {}
void KeyboardEventHandler::OnKeyDown(char) {}
void KeyboardEventHandler::OnKeyUp(char) {}

KeyboardDriver::KeyboardDriver(interrupts::InterruptManager* manager,
                               KeyboardEventHandler* handler)
    : interrupts::InterruptHandler(manager, static_cast<uint8_t>(manager->HardwareInterruptOffset() + 1)),
      data_port_(0x60),
      command_port_(0x64),
      handler_(handler),
      shift_pressed_(false),
      head_(0),
      tail_(0)
{}

KeyboardDriver::~KeyboardDriver() {}

void KeyboardDriver::Activate() {
    while (command_port_.Read() & 0x1) {
        data_port_.Read();
    }
    command_port_.Write(0xAE); // Enable PS/2 keyboard port
    command_port_.Write(0x20); // Read controller command byte
    uint8_t status = static_cast<uint8_t>((data_port_.Read() | 1) & ~0x10);
    command_port_.Write(0x60); // Write controller command byte
    data_port_.Write(status);
    data_port_.Write(0xF4);    // Enable scanning
}

void KeyboardDriver::PushChar(char c) {
    size_t next = (head_ + 1) % BUFFER_SIZE;
    if (next != tail_) {
        buffer_[head_] = c;
        head_ = next;
    }
}

bool KeyboardDriver::HasBufferedChar() const {
    return head_ != tail_;
}

char KeyboardDriver::PopChar() {
    if (head_ == tail_) return 0;
    char c = buffer_[tail_];
    tail_ = (tail_ + 1) % BUFFER_SIZE;
    return c;
}

char KeyboardDriver::TranslateScancode(uint8_t scancode, bool shift) const {
    static const char normal_map[128] = {
        0,  27, '1','2','3','4','5','6','7','8','9','0','-','=', '\b',
        '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n', 0,
        'a','s','d','f','g','h','j','k','l',';','\'','`', 0, '\\',
        'z','x','c','v','b','n','m',',','.','/', 0, '*', 0, ' ', 0
    };
    static const char shift_map[128] = {
        0,  27, '!','@','#','$','%','^','&','*','(',')','_','+', '\b',
        '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n', 0,
        'A','S','D','F','G','H','J','K','L',':','"','~', 0, '|',
        'Z','X','C','V','B','N','M','<','>','?', 0, '*', 0, ' ', 0
    };
    if (scancode >= 128) return 0;
    return shift ? shift_map[scancode] : normal_map[scancode];
}

uint32_t KeyboardDriver::HandleInterrupt(uint32_t esp) {
    uint8_t key = data_port_.Read();

    // Ignore extended/ack prefixes
    if (key == 0xFA || key == 0x45 || key == 0xC5 || key == 0xE0) {
        return esp;
    }

    // Track Left/Right Shift press and release
    if (key == 0x2A || key == 0x36) {
        shift_pressed_ = true;
        return esp;
    }
    if (key == 0xAA || key == 0xB6) {
        shift_pressed_ = false;
        return esp;
    }

    const bool released = (key & 0x80) != 0;
    const uint8_t scancode = static_cast<uint8_t>(key & 0x7F);
    const char ch = TranslateScancode(scancode, shift_pressed_);

    if (ch != 0) {
        if (released) {
            if (handler_) handler_->OnKeyUp(ch);
        } else {
            PushChar(ch);
            if (handler_) handler_->OnKeyDown(ch);
        }
    }

    return esp;
}

} // namespace drivers
} // namespace triton

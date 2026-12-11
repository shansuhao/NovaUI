#pragma once

#include <cstdint>
#include "NovaUI3IO/IOEngine.h"

namespace novaui3::win32 {

// Standard XInput button & axis codes for InputActionMap binding
namespace XInputCodes {
constexpr std::uint32_t kDpadUp    = 0x0001;
constexpr std::uint32_t kDpadDown  = 0x0002;
constexpr std::uint32_t kDpadLeft  = 0x0004;
constexpr std::uint32_t kDpadRight = 0x0008;
constexpr std::uint32_t kBtnA      = 0x1000;
constexpr std::uint32_t kBtnB      = 0x2000;
constexpr std::uint32_t kBtnX      = 0x4000;
constexpr std::uint32_t kBtnY      = 0x8000;
constexpr std::uint32_t kAxisLX    = 0x10001;
constexpr std::uint32_t kAxisLY    = 0x10002;
} // namespace XInputCodes

// Dynamically loads xinput1_4.dll / xinput9_1_0.dll — zero extra static link dependency!
// Acts as BOTH IInputDevice (controller polling) AND IOutputDevice (dual-motor haptic rumble).
class Win32XInputDevice final : public io::IInputDevice, public io::IOutputDevice {
public:
    explicit Win32XInputDevice(std::uint32_t controllerIndex = 0, std::uint32_t deviceId = 100);
    ~Win32XInputDevice() override;

    [[nodiscard]] io::DeviceDescriptor Descriptor() const override;
    void Poll(std::vector<io::RawInputPacket>& outPackets) override;
    bool SendOutput(const io::OutputCommand& cmd) override;

private:
    std::uint32_t m_controllerIndex{0};
    std::uint32_t m_deviceId{100};
    void* m_module{nullptr};
    void* m_getStateFn{nullptr};
    void* m_setStateFn{nullptr};
    std::uint16_t m_prevButtons{0};
    bool m_connected{false};
};

} // namespace novaui3::win32

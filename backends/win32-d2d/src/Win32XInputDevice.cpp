#include "NovaUI3BackendWin32/Win32XInputDevice.h"
#include <Windows.h>
#include <algorithm>
#include <cmath>

namespace novaui3::win32 {

namespace {
struct XInputGamepadRaw {
    WORD wButtons;
    BYTE bLeftTrigger;
    BYTE bRightTrigger;
    SHORT sThumbLX;
    SHORT sThumbLY;
    SHORT sThumbRX;
    SHORT sThumbRY;
};
struct XInputStateRaw {
    DWORD dwPacketNumber;
    XInputGamepadRaw Gamepad;
};
struct XInputVibrationRaw {
    WORD wLeftMotorSpeed;
    WORD wRightMotorSpeed;
};
using XInputGetStateFn = DWORD(WINAPI*)(DWORD, XInputStateRaw*);
using XInputSetStateFn = DWORD(WINAPI*)(DWORD, XInputVibrationRaw*);
} // namespace

Win32XInputDevice::Win32XInputDevice(std::uint32_t controllerIndex, std::uint32_t deviceId)
    : m_controllerIndex(controllerIndex), m_deviceId(deviceId) {
    HMODULE mod = ::LoadLibraryW(L"xinput1_4.dll");
    if (!mod) mod = ::LoadLibraryW(L"xinput9_1_0.dll");
    if (mod) {
        m_module     = mod;
        m_getStateFn = reinterpret_cast<void*>(::GetProcAddress(mod, "XInputGetState"));
        m_setStateFn = reinterpret_cast<void*>(::GetProcAddress(mod, "XInputSetState"));
    }
}

Win32XInputDevice::~Win32XInputDevice() {
    if (m_module) {
        ::FreeLibrary(static_cast<HMODULE>(m_module));
        m_module = nullptr;
    }
}

io::DeviceDescriptor Win32XInputDevice::Descriptor() const {
    return io::DeviceDescriptor{
        m_deviceId,
        io::DeviceKind::Gamepad,
        "XInput Gamepad #" + std::to_string(m_controllerIndex),
        m_connected
    };
}

void Win32XInputDevice::Poll(std::vector<io::RawInputPacket>& outPackets) {
    if (!m_getStateFn) return;
    auto fn = reinterpret_cast<XInputGetStateFn>(m_getStateFn);
    XInputStateRaw st{};
    const DWORD res = fn(m_controllerIndex, &st);
    m_connected = (res == ERROR_SUCCESS);
    if (!m_connected) return;

    const std::uint16_t cur = st.Gamepad.wButtons;
    const std::uint16_t changed = static_cast<std::uint16_t>(cur ^ m_prevButtons);
    m_prevButtons = cur;

    static constexpr std::uint32_t kTracked[] = {
        XInputCodes::kDpadUp, XInputCodes::kDpadDown, XInputCodes::kDpadLeft, XInputCodes::kDpadRight,
        XInputCodes::kBtnA, XInputCodes::kBtnB, XInputCodes::kBtnX, XInputCodes::kBtnY
    };
    for (std::uint32_t bit : kTracked) {
        if ((changed & bit) != 0) {
            io::RawInputPacket pkt{};
            pkt.deviceId = m_deviceId;
            pkt.kind     = io::DeviceKind::Gamepad;
            pkt.code     = bit;
            pkt.pressed  = ((cur & bit) != 0);
            pkt.analogValue = pkt.pressed ? 1.0f : 0.0f;
            outPackets.push_back(pkt);
        }
    }

    const float lx = std::clamp(static_cast<float>(st.Gamepad.sThumbLX) / 32767.0f, -1.0f, 1.0f);
    const float ly = std::clamp(static_cast<float>(st.Gamepad.sThumbLY) / 32767.0f, -1.0f, 1.0f);
    if (std::fabs(lx) > 0.05f) {
        outPackets.push_back(io::RawInputPacket{m_deviceId, io::DeviceKind::Gamepad, XInputCodes::kAxisLX, lx, true, 0, {}});
    }
    if (std::fabs(ly) > 0.05f) {
        outPackets.push_back(io::RawInputPacket{m_deviceId, io::DeviceKind::Gamepad, XInputCodes::kAxisLY, ly, true, 0, {}});
    }
}

bool Win32XInputDevice::SendOutput(const io::OutputCommand& cmd) {
    if (!m_setStateFn) return false;
    auto fn = reinterpret_cast<XInputSetStateFn>(m_setStateFn);
    XInputVibrationRaw vib{};
    vib.wLeftMotorSpeed  = static_cast<WORD>(std::clamp(cmd.intensityLeft, 0.0f, 1.0f) * 65535.0f);
    vib.wRightMotorSpeed = static_cast<WORD>(std::clamp(cmd.intensityRight, 0.0f, 1.0f) * 65535.0f);
    return fn(m_controllerIndex, &vib) == ERROR_SUCCESS;
}

} // namespace novaui3::win32

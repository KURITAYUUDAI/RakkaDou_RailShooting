#pragma once
#include <cstdint>

namespace Dict
{

enum class UILayer 
{
    World,   // 3D空間上のUI
    Screen,  // 画面固定UI
    Overlay  // 最前面UI
};

struct UIID 
{
    uint32_t value = 0;

    bool operator==(const UIID& other) const
    {
        return value == other.value;
    }

    bool operator!=(const UIID& other) const
    {
        return value != other.value;
    }
};

constexpr UIID kInvalidUIID{ 0 };

} // namespace Dict

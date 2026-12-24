#pragma once

// Workaround for Qt 5.15.x compatibility with modern MSVC (Visual Studio 2022 17.10+ / Toolset 14.40+).
//
// Microsoft completely removed the non-standard `stdext::checked_array_iterator` helper from the STL.
// However, Qt 5.15's <QtCore/qvector.h> still unconditionally calls `stdext::make_checked_array_iterator`
// when compiled with MSVC, causing `error C2653: 'stdext': is not a class or namespace name`.
//
// This header provides a minimal drop-in replacement (identical to how MSVC implemented it in Release builds)
// and is force-included via `/FI` in CMakeLists.txt.
//
// No longer needed once the project migrates to Qt 6 (harmless to keep, safe to remove)

#if defined(_MSC_VER)
#include <cstddef>

namespace stdext
{
    template <typename T>
    constexpr T* make_checked_array_iterator(T* ptr, std::size_t) noexcept
    {
        return ptr;
    }
}
#endif
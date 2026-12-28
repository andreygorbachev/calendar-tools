// The MIT License (MIT)
//
// Copyright (c) 2026 Andrey Gorbachev
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#pragma once

#include <chrono>
#include <stdexcept>
#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
#include <sstream>
#else
#include <charconv>
#include <string_view>
#include <cstddef>
#endif



// a date in the ISO 8601 format yyyy-mm-dd (e.g. 2023-05-01), as the Excel add-in passes it
inline auto ToYearMonthDay(const char* const date) -> std::chrono::year_month_day
{
    if (!date)
        throw std::invalid_argument{ "invalid date format" };

    // std::chrono::from_stream is in MSVC STL and libstdc++ (GCC 14), but not yet in libc++ (Apple clang on macOS),
    // so we test the feature itself (as calendar's ICS example does: libc++ does not define __cpp_lib_chrono as 201907L
    // while its parsing is not implemented); the workaround below can go when libc++ has it
#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
    auto iss = std::istringstream{ date };
    auto ymd = std::chrono::year_month_day{};
    std::chrono::from_stream(iss, "%F", ymd); // into year_month_day, not sys_days, so that an invalid date (e.g. 2023-02-30) is not moved to another day
    if (iss.fail())
        throw std::invalid_argument{ "invalid date format" };
    if (iss.peek() != std::istringstream::traits_type::eof()) // nothing after the date (not iss.eof(): libstdc++ does not set eofbit after the last field)
        throw std::invalid_argument{ "invalid date format" };
#else
    // the workaround: yyyy-mm-dd exactly, read by hand (stricter than %F, which also takes e.g. 2023-5-1)
    const auto s = std::string_view{ date };
    if (s.size() != 10uz || s[4] != '-' || s[7] != '-')
        throw std::invalid_argument{ "invalid date format" };

    const auto number = [&s](const std::size_t pos, const std::size_t len) {
        for (auto i = pos; i < pos + len; ++i)
            if (s[i] < '0' || s[i] > '9') // digits only (std::from_chars would also take a sign)
                throw std::invalid_argument{ "invalid date format" };

        auto n = 0;
        std::from_chars(s.data() + pos, s.data() + pos + len, n); // cannot fail for 2 or 4 digits
        return n;
    };

    const auto ymd = std::chrono::year_month_day{
        std::chrono::year{ number(0uz, 4uz) },
        std::chrono::month{ static_cast<unsigned>(number(5uz, 2uz)) },
        std::chrono::day{ static_cast<unsigned>(number(8uz, 2uz)) }
    };
#endif
    if (!ymd.ok()) // e.g. 2023-02-30
        throw std::invalid_argument{ "invalid date format" };

    return ymd;
}

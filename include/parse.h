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
#include <sstream>
#include <stdexcept>



inline auto ToYearMonthDay(const char* const date) -> std::chrono::year_month_day
{
    auto iss = std::istringstream{ date };
    auto ymd = std::chrono::year_month_day{};
    std::chrono::from_stream(iss, "%F", ymd); // into year_month_day, not sys_days, so that an invalid date (e.g. 2023-02-30) is not moved to another day
    if (iss.fail())
        throw std::invalid_argument{ "invalid date format" };
    if (iss.peek() != std::istringstream::traits_type::eof()) // nothing after the date (not iss.eof(): libstdc++ does not set eofbit after the last field)
        throw std::invalid_argument{ "invalid date format" };
    if (!ymd.ok())
        throw std::invalid_argument{ "invalid date format" };

    return ymd;
}

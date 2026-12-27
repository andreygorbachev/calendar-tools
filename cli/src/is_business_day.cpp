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

// is-business-day: is today a business day in London?
// prints true or false, and the exit code says the same, so that it can be used in scripts (e.g. is-business-day && run-report):
// 0 - a business day, 1 - not a business day, 2 - an error (e.g. today is outside the calendar)

#include <calendar.h>

#include <static_data.h>

#include <chrono>
#include <iostream>
#include <exception>

using namespace std;
using namespace std::chrono;



static auto _today(const char* const time_zone) -> year_month_day
{
	const auto now = system_clock::now();

	// today in the time zone of the calendar (its name is a time zone name);
	// the time zone database is in MSVC STL and libstdc++, but not yet complete in libc++ (Apple clang on macOS),
	// which does not define __cpp_lib_chrono as 201907L until it is (as in calendar's ICS example), so there today is the day in UTC
#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
	const auto local = zoned_time{ time_zone, now }.get_local_time();
	return year_month_day{ floor<days>(local) };
#else
	static_cast<void>(time_zone);
	return year_month_day{ floor<days>(now) };
#endif
}


int main()
{
	try
	{
		constexpr auto calendar_name = "Europe/London";

		const auto today = _today(calendar_name);
		const auto& cal = gregorian::static_data::locate_calendar(calendar_name, today);

		const auto result = cal.is_business_day(today);

		cout << boolalpha << result << endl;

		return result ? 0 : 1;
	}
	catch (const exception& e)
	{
		cerr << e.what() << endl;
		return 2;
	}
	catch (...)
	{
		return 2;
	}
}

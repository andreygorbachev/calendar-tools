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

// is-business-day [-q | --quiet] [yyyy-mm-dd]: is the day (today, if no day is given) a business day in London? (is-business-day --help says more)
// it prints true or false (nothing with --quiet), and the exit code says the same, so that it can be used in scripts (e.g. is-business-day -q && run-report):
// 0 - a business day, 1 - not a business day, 2 - an error (e.g. a wrong date, or a day outside the calendar)
// (as grep -q, test, diff and cmp do); errors go to err, after the name of the program (as grep: ...)
// (the logic is here, rather than in main, so that it can be tested with given arguments and a given today)

#include <parse.h>

#include <calendar.h>

#include <static_data.h>

#include <chrono>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>
#include <algorithm>
#include <exception>
#include <stdexcept>



inline constexpr auto default_calendar_name = "Europe/London";


inline constexpr auto is_business_day_name = std::string_view{ "is-business-day" };

inline constexpr auto is_business_day_usage = std::string_view{ "usage: is-business-day [-h | --help] [-q | --quiet] [yyyy-mm-dd]\n" };

inline constexpr auto is_business_day_help = std::string_view{
	"\n"
	"Says whether a day (today, if none is given) is a business day in London\n"
	"(Europe/London: the bank holidays in England and Wales).\n"
	"Today is the date in London, and the calendar is the one known today,\n"
	"so for a past day it includes the bank holidays announced since.\n"
	"\n"
	"It prints true or false, and the exit code says the same:\n"
	"  0  a business day\n"
	"  1  not a business day\n"
	"  2  an error (e.g. not a date)\n"
	"\n"
	"options:\n"
	"  -h, --help   print this help\n"
	"  -q, --quiet  print nothing (only the exit code says it; errors are still printed)\n"
	"\n"
	"e.g. in a crontab, to run a report at 7am on business days only:\n"
	"  0 7 * * *  is-business-day -q && /path/to/run-report\n"
};


// today in the given time zone (the name of a calendar is a time zone name);
// the time zone database is in MSVC STL and libstdc++, but not yet complete in libc++ (Apple clang on macOS),
// which does not define __cpp_lib_chrono as 201907L until it is (as in calendar's ICS example), so there today is the day in UTC
inline auto today(const char* const time_zone) -> std::chrono::year_month_day
{
	const auto now = std::chrono::system_clock::now();

#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
	const auto local = std::chrono::zoned_time{ time_zone, now }.get_local_time();
	return std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(local) };
#else
	static_cast<void>(time_zone);
	return std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(now) };
#endif
}


// prints the answer for the given day to out (unless quiet) or an error to err, and returns the exit code;
// the calendar is the one known on as_of_date (e.g. a bank holiday announced after it is not there)
inline auto is_business_day(
	const std::chrono::year_month_day& day,
	const std::chrono::year_month_day& as_of_date,
	std::ostream& out,
	std::ostream& err,
	const bool quiet = false
) -> int
{
	try
	{
		const auto& cal = gregorian::static_data::locate_calendar(default_calendar_name, as_of_date);

		const auto result = cal.is_business_day(day);

		if (!quiet)
			out << std::boolalpha << result << '\n';

		return result ? 0 : 1;
	}
	catch (const std::out_of_range&)
	{
		err << is_business_day_name << ": outside the calendar: " << day << '\n'; // rather than the calendar's own message
		return 2;
	}
	catch (const std::exception& e)
	{
		err << is_business_day_name << ": " << e.what() << '\n';
		return 2;
	}
	catch (...)
	{
		err << is_business_day_name << ": unknown error" << '\n';
		return 2;
	}
}


// the command: args are its arguments (without the name of the program), today is the day it is run on
// (the calendar is the one known today, so for a past day it includes the bank holidays announced since)
inline auto is_business_day_command(
	const std::vector<std::string>& args,
	const std::chrono::year_month_day& today,
	std::ostream& out,
	std::ostream& err
) -> int
{
	const auto is_help = [](const std::string& arg) { return arg == "-h" || arg == "--help"; };
	if (std::ranges::any_of(args, is_help))
	{
		out << is_business_day_usage << is_business_day_help;
		return 0;
	}

	auto quiet = false;
	auto date = static_cast<const std::string*>(nullptr);
	for (const auto& arg : args)
	{
		if (arg == "-q" || arg == "--quiet")
			quiet = true;
		else if (arg.starts_with('-'))
		{
			err << is_business_day_name << ": unknown option: " << arg << '\n' << is_business_day_usage;
			return 2;
		}
		else if (date)
		{
			err << is_business_day_name << ": too many arguments" << '\n' << is_business_day_usage;
			return 2;
		}
		else
			date = &arg;
	}

	auto day = today;
	if (date)
	{
		try
		{
			day = ToYearMonthDay(date->c_str());
		}
		catch (const std::exception&)
		{
			err << is_business_day_name << ": not a date (yyyy-mm-dd): " << *date << '\n';
			return 2;
		}
	}

	return is_business_day(day, today, out, err, quiet);
}

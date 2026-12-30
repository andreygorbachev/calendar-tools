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

// is-business-day [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]: is the day (today, if no day is given)
// a business day in any (or all) of the calendars (the one named as the time zone of this machine, if no calendar is given),
// as they were known on the as-of date (today, if not given)? (is-business-day --help says more)
// is-business-day [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]: the same for a calendar of the holidays in an ICS file
// (e.g. from https://www.gov.uk/bank-holidays) and the weekend days (Saturday and Sunday, if none is given);
// not together with --calendar (one ICS file can already have the holidays of several calendars), nor with --as-of (an ICS file has no versions)
// (a --list of the calendars was considered and left out for now: the documentation says which calendars there are; maybe much later)
// it prints true or false (nothing with --quiet), and the exit code says the same, so that it can be used in scripts (e.g. is-business-day -q && run-report):
// 0 - a business day, 1 - not a business day, 2 - an error (e.g. a wrong date, an unknown calendar, or a day outside the calendar)
// (as grep -q, test, diff and cmp do); errors go to err, after the name of the program (as grep: ...)
// (the logic is here, rather than in main, so that it can be tested with given arguments and a given time)

#include <parse.h>
#include <ics.h>

#include <calendar.h>
#include <weekend.h>
#include <schedule.h>

#include <static_data.h>

#include <chrono>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <algorithm>
#include <array>
#include <filesystem>
#include <exception>
#include <stdexcept>



inline constexpr auto is_business_day_name = std::string_view{ "is-business-day" };

inline constexpr auto is_business_day_usage = std::string_view{ "usage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n"
	"       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n" };

inline constexpr auto is_business_day_help = std::string_view{
	"\n"
	"Says whether a day (today, if none is given) is a business day in a calendar, or in any (or all) of several\n"
	"(if none is given, the one named as the time zone of this machine, e.g. Europe/London,\n"
	"the bank holidays in England and Wales).\n"
	"The calendar is the one known today (or on the --as-of date), so for a past day it includes\n"
	"the holidays announced since (unless --as-of is that day, which gives the answer as it was then).\n"
	"Today is the date in the calendar's time zone, as its name is a time zone name\n"
	"(for a calendar whose name is not one, e.g. Europe/Edinburgh, give a date).\n"
	"\n"
	"It prints true or false, and the exit code says the same:\n"
	"  0  a business day\n"
	"  1  not a business day\n"
	"  2  an error (e.g. not a date, or an unknown calendar)\n"
	"\n"
	"options:\n"
	"  -h, --help               print this help\n"
	"  -q, --quiet              print nothing (only the exit code says it; errors are still printed)\n"
	"  --calendar NAME          a calendar (e.g. Europe/Edinburgh), can be given more than once; also --calendar=NAME\n"
	"  --combine any | all      with several calendars: a business day in any of them (the default) or in all of them\n"
	"  --as-of yyyy-mm-dd       the calendar as it was known on that day (today if not given); also --as-of=yyyy-mm-dd\n"
	"  --ics FILE               a calendar of the holidays (all-day events) in an ICS file, e.g. from https://www.gov.uk/bank-holidays,\n"
	"                           for the whole years from the first holiday to the last; today is the date in the time zone of this machine;\n"
	"                           not with --calendar, --combine or --as-of; also --ics=FILE\n"
	"  --weekend DAY            with --ics: a weekend day (e.g. Friday), can be given more than once (Saturday and Sunday if not given);\n"
	"                           also --weekend=DAY\n"
	"\n"
	"e.g. in a crontab, to run a report at 7am on business days only:\n"
	"  0 7 * * *  is-business-day -q --calendar Europe/London && /path/to/run-report\n"
	"or with the bank holidays as published:\n"
	"  0 7 * * *  is-business-day -q --ics /path/to/england-and-wales.ics && /path/to/run-report\n"
};


// today at the given time, in the time zone of the given name (the name of a calendar is a time zone name);
// throws std::runtime_error if there is no time zone of that name;
// the time zone database is in MSVC STL and libstdc++, but not yet complete in libc++ (Apple clang on macOS),
// which does not define __cpp_lib_chrono as 201907L until it is (as in calendar's ICS example), so there today is the day in UTC
inline auto today(const std::string_view time_zone, const std::chrono::system_clock::time_point now) -> std::chrono::year_month_day
{
#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
	const auto local = std::chrono::zoned_time{ time_zone, now }.get_local_time();
	return std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(local) };
#else
	static_cast<void>(time_zone);
	return std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(now) };
#endif
}


// whether there is a calendar of that name (in any of its versions)
inline auto _is_known_calendar(const std::string_view calendar_name) -> bool
{
	try
	{
		// the latest version
		static_cast<void>(gregorian::static_data::locate_calendar(calendar_name, std::chrono::year::max() / std::chrono::December / std::chrono::last));
		return true;
	}
	catch (const std::exception&)
	{
		return false;
	}
}


// whether the given day is a business day in the given calendar, as known on as_of_date (e.g. a bank holiday announced after it is not there);
// on an error, prints it to err and returns std::nullopt
inline auto _is_business_day(
	const std::chrono::year_month_day& day,
	const std::chrono::year_month_day& as_of_date,
	const std::string_view calendar_name,
	std::ostream& err
) -> std::optional<bool>
{
	const gregorian::calendar* cal = nullptr;
	try
	{
		cal = &gregorian::static_data::locate_calendar(calendar_name, as_of_date);
	}
	catch (const std::exception&)
	{
		// rather than the registry's own message
		if (_is_known_calendar(calendar_name))
			err << is_business_day_name << ": no version of the calendar " << calendar_name << " as of " << as_of_date << '\n';
		else
			err << is_business_day_name << ": unknown calendar: " << calendar_name << '\n';
		return std::nullopt;
	}

	try
	{
		return cal->is_business_day(day);
	}
	catch (const std::out_of_range&)
	{
		err << is_business_day_name << ": outside the calendar " << calendar_name << ": " << day << '\n'; // rather than the calendar's own message
		return std::nullopt;
	}
	catch (const std::exception& e)
	{
		err << is_business_day_name << ": " << e.what() << '\n';
		return std::nullopt;
	}
	catch (...)
	{
		err << is_business_day_name << ": unknown error" << '\n';
		return std::nullopt;
	}
}


// prints the answer for the given day in the given calendar to out (unless quiet) or an error to err, and returns the exit code;
// the calendar is the one known on as_of_date (e.g. a bank holiday announced after it is not there)
inline auto is_business_day(
	const std::chrono::year_month_day& day,
	const std::chrono::year_month_day& as_of_date,
	const std::string_view calendar_name,
	std::ostream& out,
	std::ostream& err,
	const bool quiet = false
) -> int
{
	const auto result = _is_business_day(day, as_of_date, calendar_name, err);
	if (!result)
		return 2;

	if (!quiet)
		out << std::boolalpha << *result << '\n';

	return *result ? 0 : 1;
}


// the day of the week of that name (e.g. Saturday), or std::nullopt
inline auto _to_weekday(const std::string_view name) -> std::optional<std::chrono::weekday>
{
	constexpr auto names = std::array{ "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" }; // as weekday's c_encoding()
	for (auto i = 0u; i < names.size(); ++i)
		if (name == names[i])
			return std::chrono::weekday{ i };

	return std::nullopt;
}


// the command with --ics: whether the day (today in the time zone of this machine, or in UTC if it is not known, if no day is given)
// is a business day in the calendar of the holidays in the ICS file and the weekend days
inline auto _is_business_day_ics(
	const std::string& file_name,
	const std::vector<std::string>& weekend_days,
	const std::optional<std::string>& date,
	const std::chrono::system_clock::time_point now,
	const std::string_view local_time_zone,
	std::ostream& out,
	std::ostream& err,
	const bool quiet
) -> int
{
	auto we = gregorian::weekend::storage{};
	if (weekend_days.empty())
		we = gregorian::SaturdaySundayWeekend.get_we();
	for (const auto& name : weekend_days)
	{
		const auto wd = _to_weekday(name);
		if (!wd)
		{
			err << is_business_day_name << ": --weekend is a day of the week (e.g. Saturday), not " << name << '\n' << is_business_day_usage;
			return 2;
		}
		we.set(wd->c_encoding());
	}

	auto day = std::chrono::year_month_day{};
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
	else
	{
		try
		{
			day = local_time_zone.empty() ? std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(now) } : today(local_time_zone, now);
		}
		catch (const std::exception&)
		{
			day = std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(now) };
		}
	}

	auto hols = std::optional<gregorian::schedule>{};
	try
	{
		hols = parse_ics(std::filesystem::path{ file_name });
	}
	catch (const std::exception& e)
	{
		err << is_business_day_name << ": " << file_name << ": " << e.what() << '\n';
		return 2;
	}

	const auto cal = gregorian::calendar{ gregorian::weekend{ we }, std::move(*hols) };

	auto result = false;
	try
	{
		result = cal.is_business_day(day);
	}
	catch (const std::out_of_range&)
	{
		err << is_business_day_name << ": outside the calendar " << file_name << ": " << day << '\n';
		return 2;
	}

	if (!quiet)
		out << std::boolalpha << result << '\n';

	return result ? 0 : 1;
}


// the command: args are its arguments (without the name of the program), now is the time it is run at,
// and local_time_zone is the name of the time zone of the machine (empty if not known), the calendar if none is given
// (each calendar is the one known today, or on the --as-of date, so for a past day it includes the holidays announced since)
inline auto is_business_day_command(
	const std::vector<std::string>& args,
	const std::chrono::system_clock::time_point now,
	const std::string_view local_time_zone,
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
	auto calendar_names = std::vector<std::string>{};
	auto combine = std::optional<std::string>{};
	auto as_of = std::optional<std::string>{};
	auto date = std::optional<std::string>{};
	auto ics = std::optional<std::string>{};
	auto weekend_days = std::vector<std::string>{};

	for (auto arg = args.cbegin(); arg != args.cend(); ++arg)
	{
		// an option with a value: --option VALUE or --option=VALUE;
		// returns false if arg is not this option, and sets error if an error was printed
		auto error = false;
		const auto option_with_value = [&](const std::string_view option, const std::string_view what, auto&& set) -> bool
		{
			const auto with_equals = std::string{ option } + "=";
			if (*arg != option && !arg->starts_with(with_equals))
				return false;

			auto value = std::string{};
			if (*arg == option)
			{
				if (std::next(arg) != args.cend())
					value = *++arg;
			}
			else
				value = arg->substr(with_equals.size());

			if (value.empty())
			{
				err << is_business_day_name << ": " << option << " needs " << what << '\n' << is_business_day_usage;
				error = true;
			}
			else if (!set(value))
			{
				err << is_business_day_name << ": " << option << " given more than once" << '\n' << is_business_day_usage;
				error = true;
			}
			return true;
		};
		const auto once = [](std::optional<std::string>& o) { return [&o](const std::string& v) { if (o) return false; o = v; return true; }; };

		if (*arg == "-q" || *arg == "--quiet")
			quiet = true;
		else if (
			option_with_value("--calendar", "a calendar name", [&calendar_names](const std::string& v) { calendar_names.push_back(v); return true; }) ||
			option_with_value("--combine", "any or all", once(combine)) ||
			option_with_value("--as-of", "a date (yyyy-mm-dd)", once(as_of)) ||
			option_with_value("--ics", "a file", once(ics)) ||
			option_with_value("--weekend", "a day of the week", [&weekend_days](const std::string& v) { weekend_days.push_back(v); return true; })
		)
		{
			if (error)
				return 2;
		}
		else if (arg->starts_with('-'))
		{
			err << is_business_day_name << ": unknown option: " << *arg << '\n' << is_business_day_usage;
			return 2;
		}
		else if (date)
		{
			err << is_business_day_name << ": too many arguments" << '\n' << is_business_day_usage;
			return 2;
		}
		else
			date = *arg;
	}

	if (ics)
	{
		// not mixed: one ICS file can already have the holidays of several calendars, and it has no versions
		const auto not_with = [&](const bool given, const std::string_view option) {
			if (given)
				err << is_business_day_name << ": --ics is not given together with " << option << '\n' << is_business_day_usage;
			return given;
		};
		if (not_with(!calendar_names.empty(), "--calendar") || not_with(combine.has_value(), "--combine") || not_with(as_of.has_value(), "--as-of"))
			return 2;

		return _is_business_day_ics(*ics, weekend_days, date, now, local_time_zone, out, err, quiet);
	}

	if (!weekend_days.empty())
	{
		err << is_business_day_name << ": --weekend is only given together with --ics (a calendar has its own weekend)" << '\n' << is_business_day_usage;
		return 2;
	}

	// any (a business day in at least one of the calendars, e.g. AONIA, published when banks are open in Sydney or Melbourne) by default
	if (combine && *combine != "any" && *combine != "all")
	{
		err << is_business_day_name << ": --combine is any or all, not " << *combine << '\n' << is_business_day_usage;
		return 2;
	}
	const auto all = combine && *combine == "all";

	if (calendar_names.empty())
	{
		if (local_time_zone.empty())
		{
			err << is_business_day_name << ": the time zone of this machine is not known, so give a calendar (--calendar NAME)" << '\n';
			return 2;
		}

		if (!_is_known_calendar(local_time_zone))
		{
			err << is_business_day_name << ": the time zone of this machine, " << local_time_zone << ", is not the name of a calendar, so give one (--calendar NAME)" << '\n';
			return 2;
		}

		calendar_names.emplace_back(local_time_zone);
	}

	// unknown calendars first, so that they are not reported as missing time zones
	for (const auto& name : calendar_names)
		if (!_is_known_calendar(name))
		{
			err << is_business_day_name << ": unknown calendar: " << name << '\n'; // rather than the registry's own message
			return 2;
		}

	// the dates given
	const auto parse = [&err](const std::string& text, const std::string_view what) -> std::optional<std::chrono::year_month_day>
	{
		try
		{
			return ToYearMonthDay(text.c_str());
		}
		catch (const std::exception&)
		{
			err << is_business_day_name << ": " << what << "not a date (yyyy-mm-dd): " << text << '\n';
			return std::nullopt;
		}
	};

	auto as_of_date = std::optional<std::chrono::year_month_day>{};
	if (as_of && !(as_of_date = parse(*as_of, "--as-of: ")))
		return 2;

	auto day = std::optional<std::chrono::year_month_day>{};
	if (date && !(day = parse(*date, "")))
		return 2;

	// today in the time zone of each calendar (std::nullopt if its name is not a time zone name)
	auto todays = std::vector<std::optional<std::chrono::year_month_day>>{};
	for (const auto& name : calendar_names)
	{
		try
		{
			todays.emplace_back(today(name, now));
		}
		catch (const std::exception&)
		{
			todays.emplace_back(std::nullopt);
		}
	}

	// the day, if none is given: today, which must be the same day for all the calendars
	if (!day)
	{
		for (auto i = 0uz; i < calendar_names.size(); ++i)
		{
			if (!todays[i])
			{
				err << is_business_day_name << ": no time zone called " << calendar_names[i] << ", so today is not known: give a date (yyyy-mm-dd)" << '\n';
				return 2;
			}

			if (*todays[i] != *todays.front())
			{
				err << is_business_day_name << ": today is " << *todays.front() << " in " << calendar_names.front() << ", but " << *todays[i] << " in " << calendar_names[i] << ": give a date (yyyy-mm-dd)" << '\n';
				return 2;
			}
		}

		day = todays.front();
	}

	// each calendar as known on the as-of date, or today in its time zone (or in UTC, if its name is not a time zone name:
	// then a holiday announced in the last hours would rarely matter)
	const auto utc_today = std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(now) };

	// whether the day is a business day in each calendar, combined (all calendars are looked at, so that every error is found)
	auto result = all;
	for (auto i = 0uz; i < calendar_names.size(); ++i)
	{
		const auto b = _is_business_day(*day, as_of_date ? *as_of_date : todays[i].value_or(utc_today), calendar_names[i], err);
		if (!b)
			return 2;

		result = all ? (result && *b) : (result || *b);
	}

	if (!quiet)
		out << std::boolalpha << result << '\n';

	return result ? 0 : 1;
}

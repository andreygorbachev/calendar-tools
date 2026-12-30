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

#include <is_business_day.h>

#include <gtest/gtest.h>

#include <chrono>
#include <sstream>
#include <string>
#include <vector>
#include <utility>

using namespace std;
using namespace std::chrono;



// noon (UTC) on the given day, as the time the command is run at
static auto _noon(const year_month_day& ymd) -> system_clock::time_point
{
	return sys_days{ ymd } + 12h;
}


TEST(is_business_day, business_day)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day(2026y / December / 29d, 2026y / December / 28d, "Europe/London", out, err));
	EXPECT_EQ("true\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day, bank_holiday)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day(2026y / December / 28d, 2026y / December / 28d, "Europe/London", out, err)); // Boxing Day (substitute day, as December 26 is a Saturday)
	EXPECT_EQ("false\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day, weekend)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day(2026y / December / 27d, 2026y / December / 28d, "Europe/London", out, err)); // Sunday
	EXPECT_EQ("false\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day, as_of_date)
{
	// the bank holiday for the State Funeral of Queen Elizabeth II (September 19, 2022) was announced on September 10, 2022
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day(2022y / September / 19d, 2022y / September / 9d, "Europe/London", out, err));
	EXPECT_EQ(1, is_business_day(2022y / September / 19d, 2022y / September / 10d, "Europe/London", out, err));
	EXPECT_EQ("true\nfalse\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day, error)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day(1900y / January / 2d, 2026y / December / 28d, "Europe/London", out, err)); // before the calendar
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: outside the calendar Europe/London: 1900-01-02\n", err.str());
}

TEST(is_business_day, unknown_calendar)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day(2026y / December / 29d, 2026y / December / 28d, "Europe/Lodnon", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: unknown calendar: Europe/Lodnon\n", err.str());
}


TEST(is_business_day_command, today)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day_command({}, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_EQ("true\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
TEST(is_business_day_command, today_in_the_time_zone)
{
	// 11:30pm UTC on Friday July 31, 2026 is already Saturday August 1 in London (British Summer Time)
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day_command({}, sys_days{ 2026y / July / 31d } + 23h + 30min, "Europe/London", out, err));
	EXPECT_EQ("false\n", out.str());
}
#endif

TEST(is_business_day_command, date)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day_command({ "2026-12-28" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_EQ("false\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day_command, past_date)
{
	// the calendar is the one known today, so the State Funeral is there
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day_command({ "2022-09-19" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_EQ("false\n", out.str());
}

TEST(is_business_day_command, wrong_date)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "2026-02-30" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: not a date (yyyy-mm-dd): 2026-02-30\n", err.str());
}

TEST(is_business_day_command, too_many_arguments)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "2026-12-28", "2026-12-29" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: too many arguments\nusage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n" "       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n", err.str());
}

TEST(is_business_day_command, quiet)
{
	for (const auto& arg : { "-q", "--quiet" })
	{
		auto out = ostringstream{};
		auto err = ostringstream{};

		EXPECT_EQ(0, is_business_day_command({ arg }, _noon(2026y / December / 29d), "Europe/London", out, err));
		EXPECT_EQ(1, is_business_day_command({ arg, "2026-12-28" }, _noon(2026y / December / 29d), "Europe/London", out, err));
		EXPECT_EQ(1, is_business_day_command({ "2026-12-28", arg }, _noon(2026y / December / 29d), "Europe/London", out, err)); // in any order
		EXPECT_TRUE(out.str().empty());
		EXPECT_TRUE(err.str().empty());
	}
}

TEST(is_business_day_command, quiet_error)
{
	// errors are still printed
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "-q", "2026-02-30" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: not a date (yyyy-mm-dd): 2026-02-30\n", err.str());
}

TEST(is_business_day_command, calendar)
{
	// January 2 is a bank holiday in Scotland, but not in England and Wales
	for (const auto& args : { vector<string>{ "--calendar", "Europe/Edinburgh", "2026-01-02" }, vector<string>{ "--calendar=Europe/Edinburgh", "2026-01-02" }, vector<string>{ "2026-01-02", "--calendar", "Europe/Edinburgh" } })
	{
		auto out = ostringstream{};
		auto err = ostringstream{};

		EXPECT_EQ(1, is_business_day_command(args, _noon(2026y / December / 29d), "Europe/London", out, err));
		EXPECT_EQ("false\n", out.str());
		EXPECT_TRUE(err.str().empty());
	}

	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day_command({ "2026-01-02" }, _noon(2026y / December / 29d), "Europe/London", out, err)); // Europe/London, as the time zone of the machine
	EXPECT_EQ("true\n", out.str());
}

TEST(is_business_day_command, local_time_zone)
{
	// without --calendar, the calendar named as the time zone of the machine
	auto out = ostringstream{};
	auto err = ostringstream{};

	// Epiphany (January 6) is a public holiday in Sweden, but not in England and Wales
	EXPECT_EQ(1, is_business_day_command({ "2026-01-06" }, _noon(2026y / December / 29d), "Europe/Stockholm", out, err));
	EXPECT_EQ("false\n", out.str());
	out.str({});
	EXPECT_EQ(0, is_business_day_command({ "2026-01-06" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_EQ("true\n", out.str());
	out.str({});
	EXPECT_EQ(0, is_business_day_command({ "--calendar", "Europe/London", "2026-01-02" }, _noon(2026y / December / 29d), "Asia/Tokyo", out, err)); // --calendar wins
	EXPECT_EQ("true\n", out.str());
}

TEST(is_business_day_command, local_time_zone_not_a_calendar)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({}, _noon(2026y / December / 29d), "Etc/UTC", out, err)); // e.g. a server
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: the time zone of this machine, Etc/UTC, is not the name of a calendar, so give one (--calendar NAME)\n", err.str());
}

TEST(is_business_day_command, local_time_zone_not_known)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({}, _noon(2026y / December / 29d), "", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: the time zone of this machine is not known, so give a calendar (--calendar NAME)\n", err.str());

	err.str({});
	EXPECT_EQ(0, is_business_day_command({ "--calendar", "Europe/London" }, _noon(2026y / December / 29d), "", out, err)); // fine with --calendar
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day_command, calendar_today)
{
	// a calendar whose name is a time zone name (and as there is no daylight saving time in Tokyo, this is the same in UTC)
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day_command({ "--calendar", "Asia/Tokyo" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_EQ("true\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
TEST(is_business_day_command, calendar_without_a_time_zone)
{
	// Europe/Edinburgh is not a time zone name, so today is not known (with a date it is fine, see calendar above)
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--calendar", "Europe/Edinburgh" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: no time zone called Europe/Edinburgh, so today is not known: give a date (yyyy-mm-dd)\n", err.str());
}
#endif

TEST(is_business_day_command, unknown_calendar)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--calendar", "Europe/Lodnon", "2026-12-29" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: unknown calendar: Europe/Lodnon\n", err.str());
}

TEST(is_business_day_command, unknown_calendar_today)
{
	// an unknown calendar, rather than no time zone
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--calendar", "Europe/Lodnon" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_EQ("is-business-day: unknown calendar: Europe/Lodnon\n", err.str());
}

TEST(is_business_day_command, calendar_without_a_name)
{
	for (const auto& args : { vector<string>{ "--calendar" }, vector<string>{ "--calendar=" } })
	{
		auto out = ostringstream{};
		auto err = ostringstream{};

		EXPECT_EQ(2, is_business_day_command(args, _noon(2026y / December / 29d), "Europe/London", out, err));
		EXPECT_TRUE(out.str().empty());
		EXPECT_EQ("is-business-day: --calendar needs a calendar name\nusage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n" "       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n", err.str());
	}
}

TEST(is_business_day_command, calendars)
{
	// AONIA is published when banks are open in Sydney or Melbourne: by default a business day in any of the calendars
	const auto check = [](const vector<string>& args, const int expected)
	{
		auto out = ostringstream{};
		auto err = ostringstream{};

		EXPECT_EQ(expected, is_business_day_command(args, _noon(2026y / December / 29d), "Europe/London", out, err));
		EXPECT_EQ(expected == 0 ? "true\n" : "false\n", out.str());
		EXPECT_TRUE(err.str().empty());
	};

	const auto both = vector<string>{ "--calendar", "Australia/Sydney", "--calendar", "Australia/Melbourne" };
	const auto with = [](vector<string> args, const vector<string>& more) { args.insert(args.end(), more.cbegin(), more.cend()); return args; };

	check(with(both, { "2026-03-09" }), 0); // Labour Day in Victoria, but not in New South Wales
	check(with(both, { "2026-10-05" }), 0); // Labour Day in New South Wales, but not in Victoria
	check(with(both, { "2026-11-03" }), 0); // Melbourne Cup
	check(with(both, { "2026-12-25" }), 1); // Christmas in both
	check(with(both, { "2026-12-29" }), 0);

	check(with(both, { "--combine", "any", "2026-03-09" }), 0);

	check(with(both, { "--combine", "all", "2026-03-09" }), 1); // a business day in all of them
	check(with(both, { "--combine=all", "2026-10-05" }), 1);
	check(with(both, { "--combine", "all", "2026-12-29" }), 0);
}

TEST(is_business_day_command, calendars_today)
{
	// the same day in both time zones (in Sydney and Melbourne at noon in UTC: 11pm)
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day_command({ "--calendar", "Australia/Sydney", "--calendar", "Australia/Melbourne" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_EQ("true\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
TEST(is_business_day_command, calendars_today_differs)
{
	// at 11pm in London it is already the next day in Tokyo, so which day today is has to be given
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--calendar", "Europe/London", "--calendar", "Asia/Tokyo" }, sys_days{ 2026y / December / 29d } + 23h, "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: today is 2026-12-29 in Europe/London, but 2026-12-30 in Asia/Tokyo: give a date (yyyy-mm-dd)\n", err.str());
}
#endif

TEST(is_business_day_command, calendars_unknown)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--calendar", "Australia/Sydney", "--calendar", "Australia/Melborne", "2026-12-29" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: unknown calendar: Australia/Melborne\n", err.str());
}

TEST(is_business_day_command, combine_wrong)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--calendar", "Australia/Sydney", "--calendar", "Australia/Melbourne", "--combine", "|", "2026-12-29" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: --combine is any or all, not |\nusage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n" "       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n", err.str());
}

TEST(is_business_day_command, combine_twice)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--combine", "any", "--combine", "all", "2026-12-29" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: --combine given more than once\nusage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n" "       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n", err.str());
}

TEST(is_business_day_command, combine_with_one_calendar)
{
	// allowed, and makes no difference
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day_command({ "--combine", "all", "2026-12-28" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_EQ("false\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day_command, as_of)
{
	// the bank holiday for the State Funeral of Queen Elizabeth II (September 19, 2022) was announced on September 10, 2022
	for (const auto& [as_of, expected] : { pair{ "2022-09-09", 0 }, pair{ "2022-09-10", 1 } })
	{
		for (const auto& args : { vector<string>{ "--as-of", as_of, "2022-09-19" }, vector<string>{ string{ "--as-of=" } + as_of, "2022-09-19" }, vector<string>{ "2022-09-19", "--as-of", as_of } })
		{
			auto out = ostringstream{};
			auto err = ostringstream{};

			EXPECT_EQ(expected, is_business_day_command(args, _noon(2026y / December / 29d), "Europe/London", out, err));
			EXPECT_EQ(expected == 0 ? "true\n" : "false\n", out.str());
			EXPECT_TRUE(err.str().empty());
		}
	}
}

TEST(is_business_day_command, as_of_today)
{
	// without --as-of the calendar is the one known today, so the State Funeral is there (see past_date above)
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day_command({ "--as-of", "2022-09-09" }, _noon(2022y / September / 19d), "Europe/London", out, err)); // today, as it was known on September 9
	EXPECT_EQ(1, is_business_day_command({}, _noon(2022y / September / 19d), "Europe/London", out, err)); // today, as it is known today
	EXPECT_EQ("true\nfalse\n", out.str());
}

TEST(is_business_day_command, as_of_without_a_time_zone)
{
	// with a date and --as-of nothing needs today, so a calendar whose name is not a time zone name is fine
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day_command({ "--calendar", "Europe/Edinburgh", "--as-of", "2026-12-29", "2026-01-02" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_EQ("false\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day_command, as_of_before_the_calendar)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--as-of", "1900-01-01", "2026-12-29" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: no version of the calendar Europe/London as of 1900-01-01\n", err.str());
}

TEST(is_business_day_command, as_of_wrong_date)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--as-of", "2026-02-30", "2026-12-29" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: --as-of: not a date (yyyy-mm-dd): 2026-02-30\n", err.str());
}

TEST(is_business_day_command, as_of_without_a_date)
{
	for (const auto& args : { vector<string>{ "--as-of" }, vector<string>{ "--as-of=" } })
	{
		auto out = ostringstream{};
		auto err = ostringstream{};

		EXPECT_EQ(2, is_business_day_command(args, _noon(2026y / December / 29d), "Europe/London", out, err));
		EXPECT_TRUE(out.str().empty());
		EXPECT_EQ("is-business-day: --as-of needs a date (yyyy-mm-dd)\nusage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n" "       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n", err.str());
	}
}

TEST(is_business_day_command, as_of_twice)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--as-of", "2022-09-09", "--as-of", "2022-09-10", "2022-09-19" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: --as-of given more than once\nusage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n" "       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n", err.str());
}

TEST(is_business_day_command, help)
{
	for (const auto& arg : { "-h", "--help" })
	{
		auto out = ostringstream{};
		auto err = ostringstream{};

		EXPECT_EQ(0, is_business_day_command({ arg }, _noon(2026y / December / 29d), "Europe/London", out, err));
		EXPECT_TRUE(out.str().starts_with("usage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n" "       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n"));
		EXPECT_NE(string::npos, out.str().find("Europe/London"));
		EXPECT_TRUE(err.str().empty());
	}
}

TEST(is_business_day_command, help_with_a_date)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day_command({ "2026-12-28", "--help" }, _noon(2026y / December / 29d), "Europe/London", out, err)); // help, not an answer
	EXPECT_TRUE(out.str().starts_with("usage:"));
}

TEST(is_business_day_command, unknown_option)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--holidays" }, _noon(2026y / December / 29d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: unknown option: --holidays\nusage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n" "       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n", err.str());
}


// the bank holidays in England and Wales as published on https://www.gov.uk/bank-holidays (2018 to 2025), the same file as in the parser's tests

TEST(is_business_day_command, ics)
{
	const auto check = [](const vector<string>& args, const int expected, const string& printed) {
		auto out = ostringstream{};
		auto err = ostringstream{};

		EXPECT_EQ(expected, is_business_day_command(args, _noon(2026y / December / 30d), "Europe/London", out, err));
		EXPECT_EQ(printed, out.str());
		EXPECT_TRUE(err.str().empty());
	};

	check({ "--ics", "england-and-wales.ics", "2025-12-24" }, 0, "true\n");
	check({ "--ics", "england-and-wales.ics", "2025-12-25" }, 1, "false\n"); // Christmas Day
	check({ "--ics", "england-and-wales.ics", "2025-12-27" }, 1, "false\n"); // Saturday
	check({ "--ics=england-and-wales.ics", "2022-09-19" }, 1, "false\n"); // the State Funeral of Queen Elizabeth II
	check({ "-q", "--ics", "england-and-wales.ics", "2025-12-25" }, 1, "");

	check({ "--ics", "england-and-wales.ics", "2025-01-02" }, 0, "true\n");
	check({ "--ics", "scotland.ics", "2025-01-02" }, 1, "false\n"); // 2nd January
}

TEST(is_business_day_command, ics_today)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day_command({ "--ics", "england-and-wales.ics" }, _noon(2025y / August / 25d), "Europe/London", out, err)); // Summer bank holiday
	EXPECT_EQ("false\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
TEST(is_business_day_command, ics_today_in_the_time_zone)
{
	// 23:30 in UTC on the Summer bank holiday is already the next day in London (BST)
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day_command({ "--ics", "england-and-wales.ics" }, sys_days{ 2025y / August / 25d } + 23h + 30min, "Europe/London", out, err));
	EXPECT_EQ("true\n", out.str());
}
#endif

TEST(is_business_day_command, ics_today_in_utc)
{
	// the time zone of this machine is not known, so today is the day in UTC: 23:30 in UTC on the Summer bank holiday is still that day
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day_command({ "--ics", "england-and-wales.ics" }, sys_days{ 2025y / August / 25d } + 23h + 30min, "", out, err));
	EXPECT_EQ("false\n", out.str());
}

TEST(is_business_day_command, ics_weekend)
{
	const auto check = [](const vector<string>& args, const int expected) {
		auto out = ostringstream{};
		auto err = ostringstream{};

		EXPECT_EQ(expected, is_business_day_command(args, _noon(2026y / December / 30d), "Europe/London", out, err));
		EXPECT_TRUE(err.str().empty());
	};

	const auto friday_saturday = vector<string>{ "--ics", "england-and-wales.ics", "--weekend", "Friday", "--weekend=Saturday" };
	const auto with = [](vector<string> args, const string& day) { args.push_back(day); return args; };

	check(with(friday_saturday, "2025-12-19"), 1); // Friday
	check(with(friday_saturday, "2025-12-27"), 1); // Saturday
	check(with(friday_saturday, "2025-12-28"), 0); // Sunday
	check(with(friday_saturday, "2025-12-25"), 1); // Christmas Day, Thursday

	check({ "--ics", "england-and-wales.ics", "--weekend", "Sunday", "2025-12-27" }, 0); // Saturday
	check({ "--ics", "england-and-wales.ics", "--weekend", "fri", "--weekend", "SAT", "2025-12-28" }, 0); // Sunday
	check({ "--ics", "england-and-wales.ics", "--weekend", "fri", "--weekend", "SAT", "2025-12-19" }, 1); // Friday
}

TEST(is_business_day_command, ics_weekend_wrong)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--ics", "england-and-wales.ics", "--weekend", "Sa", "2025-12-27" }, _noon(2026y / December / 30d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: --weekend is a day of the week (e.g. Saturday or Sat), not Sa\n" "usage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n" "       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n", err.str());
}

TEST(is_business_day_command, weekend_without_ics)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--calendar", "Europe/London", "--weekend", "Friday", "2025-12-27" }, _noon(2026y / December / 30d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: --weekend is only given together with --ics (a calendar has its own weekend)\n" "usage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n" "       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n", err.str());
}

TEST(is_business_day_command, ics_not_with)
{
	const auto check = [](const vector<string>& args, const string& option) {
		auto out = ostringstream{};
		auto err = ostringstream{};

		EXPECT_EQ(2, is_business_day_command(args, _noon(2026y / December / 30d), "Europe/London", out, err));
		EXPECT_TRUE(out.str().empty());
		EXPECT_EQ("is-business-day: --ics is not given together with " + option + "\n" "usage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n" "       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n", err.str());
	};

	check({ "--ics", "england-and-wales.ics", "--calendar", "Europe/London", "2025-12-24" }, "--calendar");
	check({ "--calendar", "Europe/London", "--ics", "england-and-wales.ics", "2025-12-24" }, "--calendar");
	check({ "--ics", "england-and-wales.ics", "--combine", "all", "2025-12-24" }, "--combine");
	check({ "--ics", "england-and-wales.ics", "--as-of", "2025-12-24", "2025-12-24" }, "--as-of");
}

TEST(is_business_day_command, ics_twice)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--ics", "england-and-wales.ics", "--ics", "scotland.ics", "2025-12-24" }, _noon(2026y / December / 30d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: --ics given more than once\n" "usage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n" "       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n", err.str());
}

TEST(is_business_day_command, ics_outside)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--ics", "england-and-wales.ics", "2026-01-02" }, _noon(2026y / December / 30d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: outside the calendar england-and-wales.ics: 2026-01-02\n", err.str());
}

TEST(is_business_day_command, ics_wrong_date)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--ics", "england-and-wales.ics", "2025-02-30" }, _noon(2026y / December / 30d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: not a date (yyyy-mm-dd): 2025-02-30\n", err.str());
}

TEST(is_business_day_command, ics_no_file)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--ics", "no-such-file.ics", "2025-12-24" }, _noon(2026y / December / 30d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: no-such-file.ics: can not open no-such-file.ics\n", err.str());
}

TEST(is_business_day_command, ics_without_a_file)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--ics" }, _noon(2026y / December / 30d), "Europe/London", out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: --ics needs a file\n" "usage: is-business-day [-h | --help] [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]\n" "       is-business-day [-h | --help] [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]\n", err.str());
}


TEST(today, ok)
{
	EXPECT_TRUE(today("Europe/London", system_clock::now()).ok());
}

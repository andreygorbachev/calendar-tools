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

#include <ics.h>

#include <calendar.h>
#include <weekend.h>
#include <period.h>

#include <static_data.h>

#include <gtest/gtest.h>

#include <chrono>
#include <sstream>
#include <string>
#include <stdexcept>

using namespace std;
using namespace std::chrono;

using namespace gregorian;



// the files in data are the bank holidays published by the UK government on https://www.gov.uk/bank-holidays
// (england-and-wales.ics, scotland.ics and northern-ireland.ics, 2018 to 2025, downloaded on March 22, 2023 by their DTSTAMP),
// moved here from calendar's ICS example

TEST(ics, england_and_wales)
{
	const auto s = parse_ics("england-and-wales.ics");

	EXPECT_EQ(67uz, s.get_dates().size());
	EXPECT_EQ(2018y / January / 1d, *s.get_dates().cbegin());
	EXPECT_EQ(2025y / December / 26d, *s.get_dates().crbegin());

	// whole years
	EXPECT_EQ(2018y / January / 1d, s.get_period().get_from());
	EXPECT_EQ(2025y / December / 31d, s.get_period().get_until());

	EXPECT_TRUE(s.contains(2022y / September / 19d)); // the State Funeral of Queen Elizabeth II
}

TEST(ics, scotland_and_northern_ireland)
{
	EXPECT_EQ(75uz, parse_ics("scotland.ics").get_dates().size());
	EXPECT_EQ(83uz, parse_ics("northern-ireland.ics").get_dates().size());
}

// the published bank holidays against the calendars in static data, on every day of 2018 to 2025
static void _compare(const string& file_name, const string& calendar_name)
{
	const auto from_ics = calendar{ SaturdaySundayWeekend, parse_ics(file_name) };
	const auto& from_static_data = static_data::locate_calendar(calendar_name, 2026y / December / 30d);

	for (auto d = sys_days{ 2018y / January / 1d }; d <= sys_days{ 2025y / December / 31d }; d += days{ 1 })
		EXPECT_EQ(from_static_data.is_business_day(d), from_ics.is_business_day(d)) << calendar_name << " " << year_month_day{ d };
}

TEST(ics, compare_with_static_data)
{
	_compare("england-and-wales.ics", "Europe/London");
	_compare("scotland.ics", "Europe/Edinburgh");
	_compare("northern-ireland.ics", "Europe/Belfast");
}


TEST(ics, crlf_and_folded_lines)
{
	// as RFC 5545 says: lines end in CRLF, and a long line can be folded (the next line starts with a space)
	auto is = istringstream{
		"BEGIN:VCALENDAR\r\n"
		"VERSION:2.0\r\n"
		"BEGIN:VEVENT\r\n"
		"DTSTART;VALUE=DATE:2026\r\n"
		" 1225\r\n"
		"SUMMARY:Christmas Day\r\n"
		"END:VEVENT\r\n"
		"END:VCALENDAR\r\n"
	};

	EXPECT_EQ(schedule::dates{ 2026y / December / 25d }, parse_ics_dates(is));
}

TEST(ics, several_days)
{
	// DTEND is not included
	auto is = istringstream{
		"BEGIN:VCALENDAR\n"
		"BEGIN:VEVENT\n"
		"DTSTART;VALUE=DATE:20261224\n"
		"DTEND;VALUE=DATE:20261227\n"
		"END:VEVENT\n"
		"END:VCALENDAR\n"
	};

	EXPECT_EQ((schedule::dates{ 2026y / December / 24d, 2026y / December / 25d, 2026y / December / 26d }), parse_ics_dates(is));
}

TEST(ics, other_components)
{
	// skipped, with what is in them (here a DTSTART which is not of an event)
	auto is = istringstream{
		"BEGIN:VCALENDAR\n"
		"BEGIN:VTIMEZONE\n"
		"TZID:Europe/London\n"
		"BEGIN:STANDARD\n"
		"DTSTART:19701025T020000\n"
		"END:STANDARD\n"
		"END:VTIMEZONE\n"
		"BEGIN:VEVENT\n"
		"DTSTART;VALUE=DATE:20260101\n"
		"BEGIN:VALARM\n"
		"TRIGGER:-PT15M\n"
		"END:VALARM\n"
		"END:VEVENT\n"
		"END:VCALENDAR\n"
	};

	EXPECT_EQ(schedule::dates{ 2026y / January / 1d }, parse_ics_dates(is));
}

TEST(ics, not_handled)
{
	const auto parse = [](const string& event) {
		auto is = istringstream{ "BEGIN:VCALENDAR\nBEGIN:VEVENT\n" + event + "END:VEVENT\nEND:VCALENDAR\n" };
		return parse_ics_dates(is);
	};

	EXPECT_THROW(parse("DTSTART:20260101T090000Z\n"), domain_error); // an event with a time
	EXPECT_THROW(parse("DTSTART;VALUE=DATE:20260101\nRRULE:FREQ=YEARLY\n"), domain_error); // a recurring event
	EXPECT_THROW(parse("DTSTART;VALUE=DATE:20260230\n"), domain_error); // not a date
	EXPECT_THROW(parse("SUMMARY:No date\n"), domain_error); // no DTSTART
	EXPECT_THROW(parse("DTSTART;VALUE=DATE:20260102\nDTEND;VALUE=DATE:20260101\n"), domain_error); // ends before it starts
}

TEST(ics, badly_formed)
{
	auto is1 = istringstream{ "BEGIN:VEVENT\nEND:VEVENT\n" };
	EXPECT_THROW(parse_ics_dates(is1), domain_error); // no BEGIN:VCALENDAR

	auto is2 = istringstream{ "BEGIN:VCALENDAR\nBEGIN:VEVENT\nDTSTART;VALUE=DATE:20260101\nEND:VEVENT\n" };
	EXPECT_THROW(parse_ics_dates(is2), domain_error); // no END:VCALENDAR

	auto is3 = istringstream{ "BEGIN:VCALENDAR\nEND:VCALENDAR\n" };
	EXPECT_THROW(parse_ics(is3), domain_error); // no holidays, so no period

	EXPECT_THROW(parse_ics("no-such-file.ics"), runtime_error);
}

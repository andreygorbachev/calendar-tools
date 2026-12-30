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

// the holidays of a calendar from an ICS (iCalendar, RFC 5545) file, e.g. the bank holidays from https://www.gov.uk/bank-holidays
// (moved here from calendar's ICS example, and made to read what RFC 5545 allows in such files):
// - all-day events (DTSTART;VALUE=DATE:yyyymmdd), each a holiday from DTSTART to DTEND (not included, as in RFC 5545), or one day without DTEND
// - lines ending in CRLF (as RFC 5545 says) or in LF, and long lines folded (a line starting with a space or a tab continues the one before)
// - other components (e.g. VTIMEZONE) are skipped
// not handled, so an error (std::domain_error): events with a time, and recurring events (RRULE)
// the period of the schedule is the whole years from the first holiday to the last one (an ICS file has no period of its own)

#include <schedule.h>

#include <chrono>
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <istream>
#include <fstream>
#include <filesystem>
#include <format>
#include <charconv>
#include <cstddef>
#include <stdexcept>



// the lines of an ICS file, without their CR and with folded lines joined
inline auto _read_ics_lines(std::istream& is) -> std::vector<std::string>
{
	auto lines = std::vector<std::string>{};

	auto line = std::string{};
	while (std::getline(is, line))
	{
		if (!line.empty() && line.back() == '\r')
			line.pop_back();

		if (!line.empty() && (line.front() == ' ' || line.front() == '\t') && !lines.empty())
			lines.back() += line.substr(1); // a folded line
		else
			lines.push_back(std::move(line));
	}

	return lines;
}


// a date in the ICS format yyyymmdd (e.g. 20260101), read by hand, as std::chrono::from_stream is not yet in libc++ (see parse.h)
inline auto _parse_ics_date(const std::string_view s, const std::size_t line) -> std::chrono::year_month_day
{
	if (s.find('T') != std::string_view::npos)
		throw std::domain_error{ std::format("ICS line {}: events with a time are not handled, only all-day events: {}", line, s) };

	if (s.size() != 8uz)
		throw std::domain_error{ std::format("ICS line {}: not a date (yyyymmdd): {}", line, s) };

	const auto number = [&](const std::size_t pos, const std::size_t len) {
		for (auto i = pos; i < pos + len; ++i)
			if (s[i] < '0' || s[i] > '9')
				throw std::domain_error{ std::format("ICS line {}: not a date (yyyymmdd): {}", line, s) };

		auto n = 0;
		std::from_chars(s.data() + pos, s.data() + pos + len, n); // can not fail for 2 or 4 digits
		return n;
	};

	const auto ymd = std::chrono::year_month_day{
		std::chrono::year{ number(0uz, 4uz) },
		std::chrono::month{ static_cast<unsigned>(number(4uz, 2uz)) },
		std::chrono::day{ static_cast<unsigned>(number(6uz, 2uz)) }
	};
	if (!ymd.ok())
		throw std::domain_error{ std::format("ICS line {}: not a date (yyyymmdd): {}", line, s) };

	return ymd;
}


// the holidays in an ICS file
inline auto parse_ics_dates(std::istream& is) -> gregorian::schedule::dates
{
	const auto lines = _read_ics_lines(is);

	if (lines.empty() || lines.front() != "BEGIN:VCALENDAR")
		throw std::domain_error{ "ICS: does not start with BEGIN:VCALENDAR" };

	auto result = gregorian::schedule::dates{};

	auto in_event = false;
	auto event_start = std::optional<std::chrono::year_month_day>{};
	auto event_end = std::optional<std::chrono::year_month_day>{};
	auto other = 0; // the depth of other components, which are skipped

	for (auto i = 1uz; i < lines.size(); ++i)
	{
		const auto line_number = i + 1uz;
		const auto line = std::string_view{ lines[i] };

		const auto colon = line.find(':');
		if (colon == std::string_view::npos)
			continue; // e.g. an empty line at the end

		const auto name_and_parameters = line.substr(0uz, colon);
		const auto name = name_and_parameters.substr(0uz, name_and_parameters.find(';'));
		const auto value = line.substr(colon + 1uz);

		if (other > 0)
		{
			if (name == "BEGIN")
				++other;
			else if (name == "END")
				--other;
		}
		else if (name == "BEGIN" && value == "VEVENT")
		{
			if (in_event)
				throw std::domain_error{ std::format("ICS line {}: an event inside an event", line_number) };

			in_event = true;
			event_start.reset();
			event_end.reset();
		}
		else if (name == "END" && value == "VEVENT")
		{
			if (!in_event)
				throw std::domain_error{ std::format("ICS line {}: END:VEVENT without BEGIN:VEVENT", line_number) };
			if (!event_start)
				throw std::domain_error{ std::format("ICS line {}: an event without DTSTART", line_number) };

			const auto start = std::chrono::sys_days{ *event_start };
			const auto end = event_end ? std::chrono::sys_days{ *event_end } : start + std::chrono::days{ 1 };
			if (end <= start)
				throw std::domain_error{ std::format("ICS line {}: an event which ends before it starts", line_number) };

			for (auto d = start; d < end; d += std::chrono::days{ 1 })
				result.insert(std::chrono::year_month_day{ d });

			in_event = false;
		}
		else if (name == "END" && value == "VCALENDAR")
		{
			if (in_event)
				throw std::domain_error{ std::format("ICS line {}: END:VCALENDAR inside an event", line_number) };

			return result;
		}
		else if (name == "BEGIN")
			++other; // e.g. VTIMEZONE, or VALARM inside an event
		else if (in_event && name == "DTSTART")
		{
			if (event_start)
				throw std::domain_error{ std::format("ICS line {}: more than one DTSTART", line_number) };
			event_start = _parse_ics_date(value, line_number);
		}
		else if (in_event && name == "DTEND")
		{
			if (event_end)
				throw std::domain_error{ std::format("ICS line {}: more than one DTEND", line_number) };
			event_end = _parse_ics_date(value, line_number);
		}
		else if (in_event && (name == "RRULE" || name == "RDATE"))
			throw std::domain_error{ std::format("ICS line {}: recurring events are not handled", line_number) };
		// anything else (e.g. SUMMARY, UID, VERSION) is not needed
	}

	throw std::domain_error{ "ICS: does not end with END:VCALENDAR" };
}


// a schedule of the holidays in an ICS file, for the whole years from the first holiday to the last one
// (throws std::domain_error if there are no holidays, as there is then no period)
inline auto parse_ics(std::istream& is) -> gregorian::schedule
{
	return gregorian::schedule{ parse_ics_dates(is) };
}

inline auto parse_ics(const std::filesystem::path& file_name) -> gregorian::schedule
{
	auto is = std::ifstream{ file_name };
	if (!is)
		throw std::runtime_error{ std::format("can not open {}", file_name.string()) };

	return parse_ics(is);
}

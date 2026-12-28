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

using namespace std;
using namespace std::chrono;



TEST(is_business_day, business_day)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day(2026y / December / 29d, 2026y / December / 28d, out, err));
	EXPECT_EQ("true\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day, bank_holiday)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day(2026y / December / 28d, 2026y / December / 28d, out, err)); // Boxing Day (substitute day, as December 26 is a Saturday)
	EXPECT_EQ("false\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day, weekend)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day(2026y / December / 27d, 2026y / December / 28d, out, err)); // Sunday
	EXPECT_EQ("false\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day, as_of_date)
{
	// the bank holiday for the State Funeral of Queen Elizabeth II (September 19, 2022) was announced on September 10, 2022
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day(2022y / September / 19d, 2022y / September / 9d, out, err));
	EXPECT_EQ(1, is_business_day(2022y / September / 19d, 2022y / September / 10d, out, err));
	EXPECT_EQ("true\nfalse\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day, error)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day(1900y / January / 2d, 2026y / December / 28d, out, err)); // before the calendar
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: outside the calendar: 1900-01-02\n", err.str());
}


TEST(is_business_day_command, today)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day_command({}, 2026y / December / 29d, out, err));
	EXPECT_EQ("true\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day_command, date)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day_command({ "2026-12-28" }, 2026y / December / 29d, out, err));
	EXPECT_EQ("false\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day_command, past_date)
{
	// the calendar is the one known today, so the State Funeral is there
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day_command({ "2022-09-19" }, 2026y / December / 29d, out, err));
	EXPECT_EQ("false\n", out.str());
}

TEST(is_business_day_command, wrong_date)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "2026-02-30" }, 2026y / December / 29d, out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: not a date (yyyy-mm-dd): 2026-02-30\n", err.str());
}

TEST(is_business_day_command, too_many_arguments)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "2026-12-28", "2026-12-29" }, 2026y / December / 29d, out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: too many arguments\nusage: is-business-day [-h | --help] [-q | --quiet] [yyyy-mm-dd]\n", err.str());
}

TEST(is_business_day_command, quiet)
{
	for (const auto& arg : { "-q", "--quiet" })
	{
		auto out = ostringstream{};
		auto err = ostringstream{};

		EXPECT_EQ(0, is_business_day_command({ arg }, 2026y / December / 29d, out, err));
		EXPECT_EQ(1, is_business_day_command({ arg, "2026-12-28" }, 2026y / December / 29d, out, err));
		EXPECT_EQ(1, is_business_day_command({ "2026-12-28", arg }, 2026y / December / 29d, out, err)); // in any order
		EXPECT_TRUE(out.str().empty());
		EXPECT_TRUE(err.str().empty());
	}
}

TEST(is_business_day_command, quiet_error)
{
	// errors are still printed
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "-q", "2026-02-30" }, 2026y / December / 29d, out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: not a date (yyyy-mm-dd): 2026-02-30\n", err.str());
}

TEST(is_business_day_command, help)
{
	for (const auto& arg : { "-h", "--help" })
	{
		auto out = ostringstream{};
		auto err = ostringstream{};

		EXPECT_EQ(0, is_business_day_command({ arg }, 2026y / December / 29d, out, err));
		EXPECT_TRUE(out.str().starts_with("usage: is-business-day [-h | --help] [-q | --quiet] [yyyy-mm-dd]\n"));
		EXPECT_NE(string::npos, out.str().find("Europe/London"));
		EXPECT_TRUE(err.str().empty());
	}
}

TEST(is_business_day_command, help_with_a_date)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day_command({ "2026-12-28", "--help" }, 2026y / December / 29d, out, err)); // help, not an answer
	EXPECT_TRUE(out.str().starts_with("usage:"));
}

TEST(is_business_day_command, unknown_option)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day_command({ "--calendar" }, 2026y / December / 29d, out, err));
	EXPECT_TRUE(out.str().empty());
	EXPECT_EQ("is-business-day: unknown option: --calendar\nusage: is-business-day [-h | --help] [-q | --quiet] [yyyy-mm-dd]\n", err.str());
}


TEST(today, ok)
{
	EXPECT_TRUE(today(default_calendar_name).ok());
}

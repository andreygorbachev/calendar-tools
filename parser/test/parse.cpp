// The MIT License (MIT)
//
// Copyright (c) 2023 Andrey Gorbachev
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

#include <parse.h>

#include <gtest/gtest.h>

#include <chrono>
#include <stdexcept>

using namespace std;
using namespace std::chrono;



TEST(parse, ToYearMonthDay)
{
	EXPECT_EQ(2023y / May / 1d, ToYearMonthDay("2023-05-01"));

	EXPECT_THROW(ToYearMonthDay("2023-05-"), invalid_argument);
	EXPECT_THROW(ToYearMonthDay("2023-05-01-01"), invalid_argument);
	EXPECT_THROW(ToYearMonthDay("2023-02-30"), invalid_argument); // not .ok()
	EXPECT_THROW(ToYearMonthDay(""), invalid_argument);
	EXPECT_THROW(ToYearMonthDay(nullptr), invalid_argument);

#if !(defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L)
	// only the workaround for libc++ (see parse.h) is this strict: std::chrono::from_stream with %F takes these
	EXPECT_THROW(ToYearMonthDay("2023-5-1"), invalid_argument); // not yyyy-mm-dd
	EXPECT_THROW(ToYearMonthDay("+023-05-01"), invalid_argument);
#endif
}

TEST(parse, ToISO_1)
{
	char date[11];

	ToISO(2023y / May / 1d, date);
	EXPECT_STREQ("2023-05-01", date); // with the leading zeros
	ToISO(2023y / December / 31d, date);
	EXPECT_STREQ("2023-12-31", date);
	ToISO(2024y / February / 29d, date);
	EXPECT_STREQ("2024-02-29", date);
	ToISO(1y / May / 1d, date);
	EXPECT_STREQ("0001-05-01", date);
	ToISO(9999y / December / 31d, date);
	EXPECT_STREQ("9999-12-31", date);

	EXPECT_THROW(ToISO(2023y / February / 30d, date), invalid_argument); // not .ok()
	EXPECT_THROW(ToISO(year{ 10000 } / January / 1d, date), invalid_argument); // not 4 digits
	EXPECT_THROW(ToISO(year{ -1 } / January / 1d, date), invalid_argument);
	EXPECT_STREQ("9999-12-31", date); // not changed by a failure
}

TEST(parse, ToISO_2) // an element of an array of dates
{
	char dates[3][11] = { "first", "second", "third" };

	ToISO(2023y / May / 1d, dates[1]);
	EXPECT_STREQ("first", dates[0]);
	EXPECT_STREQ("2023-05-01", dates[1]);
	EXPECT_STREQ("third", dates[2]);
}

TEST(parse, ToISO_ToYearMonthDay) // each is the inverse of the other
{
	char date[11];

	for (auto d = sys_days{ 2023y / January / 1d }; d <= sys_days{ 2024y / December / 31d }; d += days{ 1 }) // with a leap year
	{
		ToISO(d, date);
		EXPECT_EQ(year_month_day{ d }, ToYearMonthDay(date));
	}

	ToISO(ToYearMonthDay("2023-05-01"), date);
	EXPECT_STREQ("2023-05-01", date);
}

TEST(parse, ToWeekday)
{
	EXPECT_EQ(Saturday, ToWeekday("Saturday"));
	EXPECT_EQ(Saturday, ToWeekday("saturday"));
	EXPECT_EQ(Saturday, ToWeekday("SATURDAY"));
	EXPECT_EQ(Saturday, ToWeekday("Sat"));
	EXPECT_EQ(Saturday, ToWeekday("sat"));
	EXPECT_EQ(Saturday, ToWeekday("SAT"));

	EXPECT_EQ(Sunday, ToWeekday("Sunday"));
	EXPECT_EQ(Monday, ToWeekday("Mon"));
	EXPECT_EQ(Tuesday, ToWeekday("Tuesday"));
	EXPECT_EQ(Wednesday, ToWeekday("wed"));
	EXPECT_EQ(Thursday, ToWeekday("Thursday"));
	EXPECT_EQ(Friday, ToWeekday("Fri"));

	EXPECT_THROW(ToWeekday("Sa"), invalid_argument); // neither the full name nor the first three letters
	EXPECT_THROW(ToWeekday("Thurs"), invalid_argument);
	EXPECT_THROW(ToWeekday("Saturdays"), invalid_argument); // something after the name
	EXPECT_THROW(ToWeekday("Sat "), invalid_argument);
	EXPECT_THROW(ToWeekday(" Sat"), invalid_argument);
	EXPECT_THROW(ToWeekday("6"), invalid_argument); // not a number
	EXPECT_THROW(ToWeekday("Samstag"), invalid_argument); // English only
	EXPECT_THROW(ToWeekday(""), invalid_argument);
	EXPECT_THROW(ToWeekday(nullptr), invalid_argument);
}

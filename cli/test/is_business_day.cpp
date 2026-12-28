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

using namespace std;
using namespace std::chrono;



TEST(is_business_day, business_day)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(0, is_business_day(2026y / December / 29d, out, err));
	EXPECT_EQ("true\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day, bank_holiday)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day(2026y / December / 28d, out, err)); // Boxing Day (substitute day, as December 26 is a Saturday)
	EXPECT_EQ("false\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day, weekend)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(1, is_business_day(2026y / December / 27d, out, err)); // Sunday
	EXPECT_EQ("false\n", out.str());
	EXPECT_TRUE(err.str().empty());
}

TEST(is_business_day, error)
{
	auto out = ostringstream{};
	auto err = ostringstream{};

	EXPECT_EQ(2, is_business_day(1900y / January / 2d, out, err)); // before the calendar
	EXPECT_TRUE(out.str().empty());
	EXPECT_FALSE(err.str().empty());
}

TEST(today, ok)
{
	EXPECT_TRUE(today(default_calendar_name).ok());
}

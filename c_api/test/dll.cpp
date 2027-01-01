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

#include <dll.h>
#include <error_codes.h>

#include <gtest/gtest.h>

#include <string>
#include <thread>



// not sure how to test SetAsOfDate

TEST(dll, IsBusinessDay)
{
	auto result = int{};

	EXPECT_EQ(Success, IsBusinessDay("2023-05-01", "Europe/London",	&result));
	EXPECT_FALSE(static_cast<bool>(result));

	EXPECT_EQ(Success, IsBusinessDay("2023-05-02", "Europe/London", &result));
	EXPECT_TRUE(static_cast<bool>(result));

	EXPECT_EQ(Failure, IsBusinessDay("0001-05-01", "Europe/London", &result));

	EXPECT_EQ(Failure, IsBusinessDay("9999-05-01", "Europe/London", &result));

	EXPECT_EQ(Failure, IsBusinessDay("2023-02-30", "Europe/London", &result)); // not .ok()
}


TEST(dll, CountBusinessDays)
{
	auto result = int{};

	EXPECT_EQ(Success, CountBusinessDays("2023-05-01", "2023-05-01", "Europe/London", &result));
	EXPECT_EQ(0, result);

	EXPECT_EQ(Success, CountBusinessDays("2023-05-31", "2023-05-31", "Europe/London", &result));
	EXPECT_EQ(1, result);

	EXPECT_EQ(Success, CountBusinessDays("2023-04-28", "2023-05-31", "Europe/London", &result));
	EXPECT_EQ(21, result);

	EXPECT_EQ(Failure, CountBusinessDays("2023-05-31", "2023-04-28", "Europe/London", &result));
}


TEST(dll, ListBusinessDays_1)
{
	char buffer[1024];

	// 1 May 2023 is a bank holiday
	EXPECT_EQ(Success, ListBusinessDays("2023-04-28", "2023-05-03", "Europe/London", buffer, sizeof(buffer)));
	EXPECT_STREQ("2023-04-28,2023-05-02,2023-05-03", buffer); // both ends are included

	EXPECT_EQ(Success, ListBusinessDays("2023-04-29", "2023-05-06", "Europe/London", buffer, sizeof(buffer)));
	EXPECT_STREQ("2023-05-02,2023-05-03,2023-05-04,2023-05-05", buffer); // the ends are Saturdays, so they are not in the list

	EXPECT_EQ(Success, ListBusinessDays("2023-05-02", "2023-05-02", "Europe/London", buffer, sizeof(buffer)));
	EXPECT_STREQ("2023-05-02", buffer);

	EXPECT_EQ(Success, ListBusinessDays("2023-04-29", "2023-05-01", "Europe/London", buffer, sizeof(buffer)));
	EXPECT_STREQ("", buffer); // no business days

	EXPECT_EQ(Failure, ListBusinessDays("2023-05-31", "2023-04-28", "Europe/London", buffer, sizeof(buffer)));
	EXPECT_EQ(Failure, ListBusinessDays("2023-04-28", "9999-05-01", "Europe/London", buffer, sizeof(buffer)));
	EXPECT_EQ(Failure, ListBusinessDays("2023-04-28", "2023-05-03", "Europe/Nowhere", buffer, sizeof(buffer)));
}

TEST(dll, ListBusinessDays_2) // the buffer
{
	auto count = int{};
	EXPECT_EQ(Success, CountBusinessDays("2023-04-28", "2023-05-03", "Europe/London", &count));
	EXPECT_EQ(3, count);

	char buffer[3 * 11]; // 11 characters for each business day are exactly enough
	EXPECT_EQ(Success, ListBusinessDays("2023-04-28", "2023-05-03", "Europe/London", buffer, sizeof(buffer)));
	EXPECT_STREQ("2023-04-28,2023-05-02,2023-05-03", buffer);

	EXPECT_EQ(Failure, ListBusinessDays("2023-04-28", "2023-05-03", "Europe/London", buffer, sizeof(buffer) - 1));
	EXPECT_STREQ("2023-04-28,2023-05-02,2023-05-03", buffer); // not changed by a failure

	EXPECT_EQ(Failure, ListBusinessDays("2023-04-28", "2023-05-03", "Europe/London", nullptr, sizeof(buffer)));
	EXPECT_EQ(Failure, ListBusinessDays("2023-04-28", "2023-05-03", "Europe/London", buffer, 0));
	EXPECT_EQ(Failure, ListBusinessDays("2023-04-28", "2023-05-03", "Europe/London", buffer, -1));

	EXPECT_EQ(Success, ListBusinessDays("2023-04-29", "2023-05-01", "Europe/London", buffer, 1)); // no business days
	EXPECT_STREQ("", buffer);
}


static auto _last_error_message() -> std::string
{
	char buffer[1024];
	EXPECT_EQ(Success, GetLastErrorMessage(buffer, sizeof(buffer)));
	return buffer;
}

TEST(dll, GetLastErrorMessage_1)
{
	auto result = int{};

	EXPECT_EQ(Failure, IsBusinessDay("2023-05-02", "Europe/Nowhere", &result));
	EXPECT_EQ("unknown calendar: Europe/Nowhere", _last_error_message());

	EXPECT_EQ(Failure, IsBusinessDay("9999-05-01", "Europe/London", &result));
	EXPECT_NE(std::string::npos, _last_error_message().find("9999-05-01")); // outside the calendar, which says which day

	EXPECT_EQ(Failure, CountBusinessDays("2023-05-31", "2023-04-28", "Europe/London", &result));
	EXPECT_FALSE(_last_error_message().empty());

	char buffer[8];
	EXPECT_EQ(Failure, ListBusinessDays("2023-05-02", "2023-05-02", "Europe/London", buffer, sizeof(buffer)));
	EXPECT_EQ("the buffer is too small for the business days: 11 characters are needed", _last_error_message());

	EXPECT_EQ(Failure, SetAsOfDate("2023-02-30"));
	EXPECT_FALSE(_last_error_message().empty());

	// a call which succeeds leaves the message as it was (as errno)
	EXPECT_EQ(Failure, IsBusinessDay("2023-05-02", "Europe/Nowhere", &result));
	EXPECT_EQ(Success, IsBusinessDay("2023-05-02", "Europe/London", &result));
	EXPECT_EQ("unknown calendar: Europe/Nowhere", _last_error_message());
}

TEST(dll, GetLastErrorMessage_2) // the buffer
{
	auto result = int{};
	EXPECT_EQ(Failure, IsBusinessDay("2023-05-02", "Europe/Nowhere", &result));

	char buffer[8];
	EXPECT_EQ(Success, GetLastErrorMessage(buffer, sizeof(buffer)));
	EXPECT_STREQ("unknown", buffer); // cut short, with the terminating '\0'

	EXPECT_EQ(Success, GetLastErrorMessage(buffer, 1));
	EXPECT_STREQ("", buffer);

	EXPECT_EQ(Failure, GetLastErrorMessage(buffer, 0));
	EXPECT_EQ(Failure, GetLastErrorMessage(nullptr, sizeof(buffer)));
}

TEST(dll, GetLastErrorMessage_3) // each thread has its own
{
	auto result = int{};
	EXPECT_EQ(Failure, IsBusinessDay("2023-05-02", "Europe/Nowhere", &result));

	auto other = std::string{};
	std::thread{ [&other]() {
		auto r = int{};
		EXPECT_EQ(Failure, IsBusinessDay("2023-05-02", "Europe/Elsewhere", &r));
		other = _last_error_message();
	} }.join();

	EXPECT_EQ("unknown calendar: Europe/Elsewhere", other);
	EXPECT_EQ("unknown calendar: Europe/Nowhere", _last_error_message());
}

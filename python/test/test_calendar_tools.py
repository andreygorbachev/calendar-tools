# The MIT License (MIT)
#
# Copyright (c) 2026 Andrey Gorbachev
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

import datetime
import unittest

import calendar_tools
import example


class calendar_tools_test(unittest.TestCase):

    def tearDown(self):
        # the as-of date is one setting for all the calls, so back to its default after each test
        calendar_tools.set_as_of_date(datetime.datetime.now(datetime.timezone.utc).date())

    def test_is_business_day(self):
        self.assertFalse(calendar_tools.is_business_day(datetime.date(2023, 5, 1), "Europe/London")) # Early May bank holiday
        self.assertTrue(calendar_tools.is_business_day(datetime.date(2023, 5, 2), "Europe/London"))
        self.assertFalse(calendar_tools.is_business_day(datetime.date(2023, 5, 6), "Europe/London")) # Saturday

        self.assertTrue(calendar_tools.is_business_day(datetime.date(2026, 1, 2), "Europe/London"))
        self.assertFalse(calendar_tools.is_business_day(datetime.date(2026, 1, 2), "Europe/Edinburgh")) # 2nd January

    def test_is_business_day_errors(self):
        with self.assertRaises(calendar_tools.CalendarError):
            calendar_tools.is_business_day(datetime.date(1, 5, 1), "Europe/London") # outside the calendar
        with self.assertRaises(calendar_tools.CalendarError):
            calendar_tools.is_business_day(datetime.date(9999, 5, 1), "Europe/London")
        with self.assertRaises(calendar_tools.CalendarError):
            calendar_tools.is_business_day(datetime.date(2023, 5, 2), "Europe/Nowhere") # unknown calendar

    def test_count_business_days(self):
        self.assertEqual(0, calendar_tools.count_business_days(datetime.date(2023, 5, 1), datetime.date(2023, 5, 1), "Europe/London"))
        self.assertEqual(1, calendar_tools.count_business_days(datetime.date(2023, 5, 31), datetime.date(2023, 5, 31), "Europe/London"))
        self.assertEqual(21, calendar_tools.count_business_days(datetime.date(2023, 4, 28), datetime.date(2023, 5, 31), "Europe/London"))

        with self.assertRaises(calendar_tools.CalendarError):
            calendar_tools.count_business_days(datetime.date(2023, 5, 31), datetime.date(2023, 4, 28), "Europe/London") # until before from_

    def test_set_as_of_date(self):
        # the bank holiday for the State Funeral of Queen Elizabeth II (19 September 2022) was announced on 10 September 2022
        calendar_tools.set_as_of_date(datetime.date(2022, 9, 9))
        self.assertTrue(calendar_tools.is_business_day(datetime.date(2022, 9, 19), "Europe/London"))

        calendar_tools.set_as_of_date(datetime.date(2022, 9, 10))
        self.assertFalse(calendar_tools.is_business_day(datetime.date(2022, 9, 19), "Europe/London"))

    def test_set_as_of_date_before_the_calendar(self):
        calendar_tools.set_as_of_date(datetime.date(1900, 1, 1))
        with self.assertRaises(calendar_tools.CalendarError):
            calendar_tools.is_business_day(datetime.date(2023, 5, 2), "Europe/London") # no version of the calendar as of then

    def test_not_a_date(self):
        with self.assertRaises(TypeError):
            calendar_tools.is_business_day("2023-05-02", "Europe/London")
        with self.assertRaises(TypeError):
            calendar_tools.is_business_day(datetime.datetime(2023, 5, 2, 12), "Europe/London") # which day depends on the time zone
        with self.assertRaises(TypeError):
            calendar_tools.set_as_of_date(None)

    def test_example(self):
        # the example itself: today in London, and whether it is a business day (which of the two depends on the day, but it must not fail)
        today = example.today_in("Europe/London")
        self.assertIsInstance(calendar_tools.is_business_day(today, "Europe/London"), bool)


if __name__ == "__main__":
    unittest.main()

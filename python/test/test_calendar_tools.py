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
        with self.assertRaisesRegex(calendar_tools.CalendarError, "^0001-05-01 is not between "):
            calendar_tools.is_business_day(datetime.date(1, 5, 1), "Europe/London") # outside the calendar
        with self.assertRaisesRegex(calendar_tools.CalendarError, "^9999-05-01 is not between "):
            calendar_tools.is_business_day(datetime.date(9999, 5, 1), "Europe/London")
        with self.assertRaisesRegex(calendar_tools.CalendarError, "^unknown calendar: Europe/Nowhere$"):
            calendar_tools.is_business_day(datetime.date(2023, 5, 2), "Europe/Nowhere")

    def test_calendar_error(self):
        # a ValueError, as every failure is from a wrong argument
        with self.assertRaises(ValueError):
            calendar_tools.is_business_day(datetime.date(2023, 5, 2), "Europe/Nowhere")

    def test_calendar_error_threads(self):
        # each thread gets the message of its own call
        import threading
        messages = {}
        def fail(name):
            for _ in range(100):
                try:
                    calendar_tools.is_business_day(datetime.date(2023, 5, 2), name)
                except calendar_tools.CalendarError as e:
                    if str(e) != f"unknown calendar: {name}":
                        messages[name] = str(e)
        threads = [threading.Thread(target=fail, args=(f"Europe/Nowhere{i}",)) for i in range(8)]
        for t in threads:
            t.start()
        for t in threads:
            t.join()
        self.assertEqual({}, messages)

    def test_count_business_days(self):
        self.assertEqual(0, calendar_tools.count_business_days(datetime.date(2023, 5, 1), datetime.date(2023, 5, 1), "Europe/London"))
        self.assertEqual(1, calendar_tools.count_business_days(datetime.date(2023, 5, 31), datetime.date(2023, 5, 31), "Europe/London"))
        self.assertEqual(21, calendar_tools.count_business_days(datetime.date(2023, 4, 28), datetime.date(2023, 5, 31), "Europe/London"))

        with self.assertRaises(calendar_tools.CalendarError):
            calendar_tools.count_business_days(datetime.date(2023, 5, 31), datetime.date(2023, 4, 28), "Europe/London") # until before from_

    def test_list_business_days(self):
        # 1 May 2023 is a bank holiday
        self.assertEqual(
            [datetime.date(2023, 4, 28), datetime.date(2023, 5, 2), datetime.date(2023, 5, 3)],
            calendar_tools.list_business_days(datetime.date(2023, 4, 28), datetime.date(2023, 5, 3), "Europe/London"))
        self.assertEqual(
            [datetime.date(2023, 5, 2)],
            calendar_tools.list_business_days(datetime.date(2023, 5, 2), datetime.date(2023, 5, 2), "Europe/London"))
        self.assertEqual([], calendar_tools.list_business_days(datetime.date(2023, 4, 29), datetime.date(2023, 5, 1), "Europe/London"))

        # the same days as the other two functions
        from_, until = datetime.date(2012, 1, 1), datetime.date(2030, 12, 31)
        days = calendar_tools.list_business_days(from_, until, "Europe/London")
        self.assertEqual(calendar_tools.count_business_days(from_, until, "Europe/London"), len(days))
        every_day = (from_ + datetime.timedelta(days=i) for i in range((until - from_).days + 1))
        self.assertEqual([day for day in every_day if calendar_tools.is_business_day(day, "Europe/London")], days)

    def test_list_business_days_errors(self):
        with self.assertRaises(calendar_tools.CalendarError):
            calendar_tools.list_business_days(datetime.date(2023, 5, 31), datetime.date(2023, 4, 28), "Europe/London") # until before from_
        with self.assertRaisesRegex(calendar_tools.CalendarError, "^unknown calendar: Europe/Nowhere$"):
            calendar_tools.list_business_days(datetime.date(2023, 4, 28), datetime.date(2023, 5, 3), "Europe/Nowhere")
        with self.assertRaises(TypeError):
            calendar_tools.list_business_days("2023-04-28", datetime.date(2023, 5, 3), "Europe/London")

    def test_set_as_of_date(self):
        # the bank holiday for the State Funeral of Queen Elizabeth II (19 September 2022) was announced on 10 September 2022
        calendar_tools.set_as_of_date(datetime.date(2022, 9, 9))
        self.assertTrue(calendar_tools.is_business_day(datetime.date(2022, 9, 19), "Europe/London"))

        calendar_tools.set_as_of_date(datetime.date(2022, 9, 10))
        self.assertFalse(calendar_tools.is_business_day(datetime.date(2022, 9, 19), "Europe/London"))

    def test_set_as_of_date_before_the_calendar(self):
        calendar_tools.set_as_of_date(datetime.date(1900, 1, 1))
        with self.assertRaisesRegex(calendar_tools.CalendarError, "^no version of the calendar Europe/London as of 1900-01-01$"):
            calendar_tools.is_business_day(datetime.date(2023, 5, 2), "Europe/London")

    def test_not_a_date(self):
        with self.assertRaises(TypeError):
            calendar_tools.is_business_day("2023-05-02", "Europe/London")
        with self.assertRaises(TypeError):
            calendar_tools.is_business_day(datetime.datetime(2023, 5, 2, 12), "Europe/London") # which day depends on the time zone
        with self.assertRaises(TypeError):
            calendar_tools.set_as_of_date(None)


if __name__ == "__main__":
    unittest.main()

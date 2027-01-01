# calendar-tools

Tools for using the calendars of calendar's static data (https://github.com/andreygorbachev/calendar/tree/main/static_data) outside C++: an Excel add-in, a command line tool, Python bindings and an HTTP server.

The tools look calendars up by name (e.g. Europe/London, the bank holidays in England and Wales) and use them as they are known on a given date (static data keeps every version of a calendar).
The calendar library itself (https://github.com/andreygorbachev/calendar), which static data is built on, is underneath: the tools do not make calendars of their own (apart from one read from an ICS file by the command line tool).

## Excel

The add-in (excel/calendar.xlam) calls the C API (calendar-tools_c-api.dll), which Excel has to find on its PATH.
To try it with its example (example/excel/example.xlsx, is today a business day in London), run `run-example-Debug.cmd` (or `-Release.cmd`) from the `example\excel` folder of the build: it puts the DLL from the build on the PATH of a new Excel only, and opens calendar.xlam and example.xlsx in it.
So the add-in does not need to be installed in Excel's Add-ins (File > Options > Add-ins), where it would fail in any Excel without the DLL on its PATH.

The following functions are currently implemented:
1) CalendarSetAsOfDate
2) CalendarIsBusinessDay
3) CalendarCountBusinessDays
4) CalendarListBusinessDays (a column of dates, which spills into the cells below)

(which are hopefully self explanatory)

## Python

`python/calendar_tools.py` calls the same C API as the Excel add-in, through ctypes, so it needs nothing but Python itself and the library, which it looks for in its own folder: the build puts both in the `python` folder of the build (and the tests, in python/test, in its `test` folder). For example, is today a business day in London:

```python
import datetime, zoneinfo
import calendar_tools

today = datetime.datetime.now(zoneinfo.ZoneInfo("Europe/London")).date()
print(calendar_tools.is_business_day(today, "Europe/London"))
```

(example/python/example.py does the same: run `python example.py` in the `example/python` folder of the build, where the build copies it with the module and the library. On Windows, `zoneinfo` needs the tzdata package: `pip install tzdata`.)

The functions are `is_business_day(day, calendar)`, `count_business_days(from_, until, calendar)` and `list_business_days(from_, until, calendar)` (both days included, if they are business days) and `set_as_of_date(day)`, which sets the date the calendars are known on for all the calls that follow (today in UTC until it is set), e.g. for the bank holiday for the State Funeral of Queen Elizabeth II, announced on 10 September 2022:

```python
calendar_tools.set_as_of_date(datetime.date(2022, 9, 9))
calendar_tools.is_business_day(datetime.date(2022, 9, 19), "Europe/London")   # True
calendar_tools.set_as_of_date(datetime.date(2022, 9, 10))
calendar_tools.is_business_day(datetime.date(2022, 9, 19), "Europe/London")   # False
```

The days are `datetime.date`s; an error (e.g. an unknown calendar, or a day outside the calendar) raises `calendar_tools.CalendarError` (a `ValueError`) with the reason, e.g. `unknown calendar: Europe/Nowhere`.

## Command line

`is-business-day [-q | --quiet] [--calendar NAME]... [--combine any | all] [--as-of yyyy-mm-dd] [yyyy-mm-dd]` (`is-business-day --help` for more) says whether a day is a business day in a calendar: the one named as the time zone of the machine (e.g. Europe/London: the bank holidays in England and Wales), unless `--calendar` gives another.
Without a date it is today, the date in the calendar's time zone, e.g.

```
is-business-day
is-business-day 2026-12-28
is-business-day --calendar Europe/Edinburgh 2026-01-02
```

If the time zone of the machine is not the name of a calendar (e.g. UTC, as on many servers), or is not known (on macOS, whose C++ library does not give it yet), `--calendar` is needed. The name of a calendar is a time zone name where there is one; for the calendars whose names are not (e.g. Europe/Edinburgh), today is not known, so a date has to be given.
The calendar is the one known today, so for a past day it includes the holidays announced since; `--as-of` gives the calendar as it was known on another day, e.g. to get again exactly the answer a job got then.
The bank holiday for the State Funeral of Queen Elizabeth II (19 September 2022) was announced on 10 September 2022:

```
is-business-day --calendar Europe/London --as-of 2022-09-09 2022-09-19   # true
is-business-day --calendar Europe/London --as-of 2022-09-10 2022-09-19   # false
```

`--calendar` can be given more than once. By default the day is then a business day if it is one in any of the calendars (as for AONIA, which is published when banks are open in Sydney or Melbourne); `--combine all` asks for a business day in all of them:

```
is-business-day --calendar Australia/Sydney --calendar Australia/Melbourne 2026-03-09                # true: Labour Day in Victoria only
is-business-day --calendar Australia/Sydney --calendar Australia/Melbourne --combine all 2026-03-09  # false
```

Without a date, today has to be the same day in the time zones of all the calendars.

For interactive use the defaults (the calendar of the machine's time zone, today, the calendar known today) are convenient; a script can give everything explicitly.
It prints `true` or `false` (nothing with `-q`), and its exit code says the same, as `grep -q`, `test` and `diff` do:

| Exit code | Meaning |
| --- | --- |
| 0 | a business day |
| 1 | not a business day |
| 2 | an error (e.g. not a date, or an unknown calendar), with a message on stderr, e.g. `is-business-day: not a date (yyyy-mm-dd): 2026-02-30` |

So a scheduled job can skip what is only needed on business days. For example, in a crontab, to run a report at 7am on business days only:

```
0 7 * * *  is-business-day -q --calendar Europe/London && /path/to/run-report
```

Here cron runs every day (`* * *`) and is only there for the time of day: `is-business-day` decides both the weekends and the bank holidays.
Cron can also skip the weekends itself, leaving only the bank holidays to `is-business-day`:

```
0 7 * * 1-5  is-business-day -q --calendar Europe/London && /path/to/run-report
```

This gives the same days for London, but the first version is simpler, and it stays right for a calendar whose weekend is not Saturday and Sunday.

As `&&` runs the report only for exit code 0, an error (2) skips it too. The calendar is given, as the machines which run cron are often on UTC, which is not a calendar. If cron does not run in London time, the time of day (7am) is in the time zone of the machine, but the business day is still the one in London.

The same in PowerShell (e.g. for the Windows Task Scheduler):

```
is-business-day -q --calendar Europe/London
if ($LASTEXITCODE -eq 0) { & C:\path\to\run-report.exe }
```

### A calendar from an ICS file

`is-business-day [-q | --quiet] --ics FILE [--weekend DAY]... [yyyy-mm-dd]` uses the holidays in an ICS (iCalendar) file instead of a calendar of static data, e.g. the bank holidays as published on https://www.gov.uk/bank-holidays:

```
is-business-day --ics england-and-wales.ics 2025-12-25   # false
```

The weekend is Saturday and Sunday, unless `--weekend` gives the weekend days (more than once for several), by their English names, in full or the first three letters, in any case (e.g. `Friday`, `fri` or `FRI`, as cron and GNU `date` take them):

```
is-business-day --ics holidays.ics --weekend Friday --weekend Saturday 2025-12-28   # true: a Sunday
```

The holidays are the all-day events in the file (an event over several days gives a holiday on each of them). The calendar is for the whole years from the first holiday to the last, so a day outside them is an error (gov.uk publishes a few years only). Without a date, today is the date in the time zone of the machine (UTC, if it is not known).
`--ics` is not given together with `--calendar` (the one file can already have the holidays of several calendars), nor with `--as-of` (a file has no versions: the file is the calendar as it was known when it was downloaded).

## HTTP server

`calendar-server` answers the same questions over HTTP, with each calendar as it is known today (the days are always given; there is no default):

```
calendar-server --port 8080
curl "http://127.0.0.1:8080/is-business-day?calendar=Europe/London&date=2026-12-31"
{"calendar":"Europe/London","date":"2026-12-31","is_business_day":true}
curl "http://127.0.0.1:8080/count-business-days?calendar=Europe/London&from=2026-12-01&until=2026-12-31"
{"calendar":"Europe/London","from":"2026-12-01","until":"2026-12-31","count":21}
curl "http://127.0.0.1:8080/list-business-days?calendar=Europe/London&from=2026-12-24&until=2026-12-31"
{"calendar":"Europe/London","from":"2026-12-24","until":"2026-12-31","business_days":["2026-12-24","2026-12-29","2026-12-30","2026-12-31"]}
```

An error (e.g. a missing parameter, a date which is not yyyy-mm-dd, an unknown calendar, or a day outside the calendar) is `400` with the reason, e.g. `{"error":"unknown calendar: Europe/Nowhere"}`. The server listens on `127.0.0.1` unless `--host` says otherwise (e.g. `--host 0.0.0.0` for every address of the machine), and on port 8080 unless `--port` does. It is built on [cpp-httplib](https://github.com/yhirose/cpp-httplib) (HTTP only, no HTTPS).

The example (example/server) is a client in C++: it works out today in London itself (the server always needs the day) and asks a running calendar-server whether it is a business day, e.g. `calendar-tools_example_server 127.0.0.1 8080`.

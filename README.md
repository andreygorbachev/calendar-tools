# calendar-tools

Tools for using the calendar library (https://github.com/andreygorbachev/calendar) outside C++: an Excel add-in and a command line tool, with Python bindings to come.

## Excel

For things to work the calendar-tools_c-api.dll should be somewhere in PATH and calendar.xlam should be included in Excel's Add-ins.

The following functions are currently implemented:
1) CalendarSetAsOfDate
2) CalendarIsBusinessDay
3) CalendarCountBusinessDays

(which are hopefully self explanatory)

## Command line

`is-business-day [yyyy-mm-dd]` (`is-business-day --help` for more) says whether a day is a business day in London (Europe/London: the bank holidays in England and Wales).
Without a date it is today (the date in London), e.g.

```
is-business-day
is-business-day 2026-12-28
```

The calendar is the one known today, so for a past day it includes the bank holidays announced since.
It prints `true` or `false`, and its exit code says the same:

| Exit code | Meaning |
| --- | --- |
| 0 | a business day |
| 1 | not a business day |
| 2 | an error (e.g. not a date) |

So a scheduled job can skip what is only needed on business days. For example, in a crontab, to run a report at 7am on business days only:

```
0 7 * * *  is-business-day > /dev/null && /path/to/run-report
```

As `&&` runs the report only for exit code 0, an error (2) skips it too. If cron does not run in London time, the time of day (7am) is in the time zone of the machine, but the business day is still the one in London.

The same in PowerShell (e.g. for the Windows Task Scheduler):

```
is-business-day | Out-Null
if ($LASTEXITCODE -eq 0) { & C:\path\to\run-report.exe }
```

To come: another calendar (instead of London), an as-of date (to use the calendar as it was known on that date), and a calendar from an ICS file.

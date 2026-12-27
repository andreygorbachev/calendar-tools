# calendar-tools

Tools for using the calendar library (https://github.com/andreygorbachev/calendar) outside C++: an Excel add-in now, with a command line tool and Python bindings to come.

## Excel

For things to work the calendar-tools_c-api.dll should be somewhere in PATH and calendar.xlam should be included in Excel's Add-ins.

The following functions are currently implemented:
1) CalendarSetAsOfDate
2) CalendarIsBusinessDay
3) CalendarCountBusinessDays

(which are hopefully self explanatory)

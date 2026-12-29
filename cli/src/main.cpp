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

#include "is_business_day.h"

#include <iostream>
#include <string>
#include <vector>
#include <chrono>



// the name of the time zone of this machine (e.g. Europe/London), empty if it is not known;
// libc++ (Apple clang on macOS) does not have std::chrono::current_zone yet (see today in is_business_day.h)
static auto _local_time_zone() -> std::string
{
#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
	try
	{
		return std::string{ std::chrono::current_zone()->name() };
	}
	catch (...)
	{
		return {};
	}
#else
	return {};
#endif
}


int main(int argc, char* argv[])
{
	const auto args = std::vector<std::string>(argv + 1, argv + argc);

	return is_business_day_command(args, std::chrono::system_clock::now(), _local_time_zone(), std::cout, std::cerr);
}

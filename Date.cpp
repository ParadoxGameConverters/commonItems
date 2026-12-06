#include "Date.h"
#include "OSCompatibilityLayer.h"
#include "StringUtils.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <string_view>



namespace
{

const std::array days_by_month{
	 0,	// January
	 31,	// February
	 59,	// March
	 90,	// April
	 120, // May
	 151, // June
	 181, // July
	 212, // August
	 243, // September
	 273, // October
	 304, // November
	 334, // December
	 365, // End of year
};

constexpr std::size_t maxDateElements = 3;


// Number of dot separated elements, matching std::getline(stream, token, '.').
[[nodiscard]] std::size_t countDateElements(const std::string& init)
{
	if (init.empty())
	{
		return 0;
	}

	auto count = static_cast<std::size_t>(1) + static_cast<std::size_t>(std::ranges::count(init, '.'));
	if (init.back() == '.')
	{
		--count;
	}
	return count;
}


// Writes the leading elements into the provided array, ignoring anything past it.
void splitDateElements(const std::string& init, std::array<std::string_view, maxDateElements>& elements)
{
	std::size_t start = 0;
	for (std::size_t index = 0; index < elements.size(); ++index)
	{
		const auto dot = init.find('.', start);
		const auto end = dot == std::string::npos ? init.size() : dot;
		elements[index] = std::string_view(init).substr(start, end - start);
		if (dot == std::string::npos || dot + 1 >= init.size())
		{
			return;
		}
		start = dot + 1;
	}
}


// Equivalent to std::stoi for a whole element, but without allocating a std::string.
// Returns false where std::stoi would throw, so the caller can fall back and keep the exact message.
[[nodiscard]] bool tryParseDateElement(const std::string_view element, int& value)
{
	if (element.empty())
	{
		return false;
	}

	const auto* const end = element.data() + element.size();
	const auto [pointer, error] = std::from_chars(element.data(), end, value);
	return error == std::errc() && pointer == end;
}

} // namespace



int CommonItems::DaysInMonth(int month)
{
	return days_by_month[month] - days_by_month[month - 1];
}


date::date(std::string init, const bool AUC)
{
	init = commonItems::remQuotes(init);

	try
	{
		const auto elementCount = countDateElements(init);
		if (elementCount == 0)
		{
			Log(LogLevel::Warning) << "Problem constructing date: at least a year should be provided!";
		}
		else
		{
			const auto elementsToRead = std::min(elementCount, maxDateElements);
			std::array<std::string_view, maxDateElements> elements;
			splitDateElements(init, elements);

			// Parse into locals first, so the fast path matches the partial assignment of the original.
			std::array elementsToAssign{year, month, day};
			auto fastPathSucceeded = true;
			for (std::size_t i = 0; i < elementsToRead; ++i)
			{
				if (!tryParseDateElement(elements[i], elementsToAssign[i]))
				{
					fastPathSucceeded = false;
					break;
				}
			}

			if (fastPathSucceeded)
			{
				// elementCount is at least one here, so a year is always present.
				year = elementsToAssign[0];
				if (elementsToRead > 1)
				{
					month = elementsToAssign[1];
				}
				if (elementsToRead > 2)
				{
					day = elementsToAssign[2];
				}
			}
			else if (elementCount >= 3)
			{
				year = std::stoi(std::string(elements[0]));
				month = std::stoi(std::string(elements[1]));
				day = std::stoi(std::string(elements[2]));
			}
			else if (elementCount == 2)
			{
				year = std::stoi(std::string(elements[0]));
				month = std::stoi(std::string(elements[1]));
			}
			else
			{
				year = std::stoi(std::string(elements[0]));
			}
		}
	}
	catch (std::exception& e)
	{
		Log(LogLevel::Warning) << "Problem constructing date from string \"" + init + "\": " + e.what() + "!";
	}
	if (AUC)
	{
		year = convertAUCtoAD(year);
	}
}


void date::ChangeByDays(int days)
{
	auto current_day_in_year = calculateDayInYear() + days;
	while (current_day_in_year < 0)
	{
		--year;
		current_day_in_year += 365;
	}

	year += current_day_in_year / 365;
	current_day_in_year = current_day_in_year % 365;
	for (month = 0; current_day_in_year > days_by_month[month]; ++month)
	{
	}
	if (month > 0)
	{
		day = current_day_in_year - days_by_month[month - 1];
	}
	else
	{
		day = current_day_in_year;
	}
}


void date::ChangeByMonths(int months)
{
	int new_year = year;
	int new_month = month;

	new_year += months / 12;
	new_month += months % 12;
	if (new_month > 12)
	{
		++new_year;
		new_month -= 12;
	}
	else if (new_month < 1)
	{
		--new_year;
		new_month += 12;
	}

	year = new_year;
	month = new_month;
}



void date::increaseByMonths(const int months)
{
	ChangeByMonths(months);
}


int date::convertAUCtoAD(const int yearAUC)
{
	auto yearAD = yearAUC - 753;
	if (yearAD <= 0)
	{
		--yearAD;
	}
	return yearAD;
}


float date::diffInYears(const date& rhs) const
{
	auto years = static_cast<float>(year - rhs.year);
	years += static_cast<float>(calculateDayInYear() - rhs.calculateDayInYear()) / 365;

	return years;
}


std::string date::toString() const
{
	std::stringstream buf;
	buf << year << '.' << month << '.' << day;
	return buf.str();
}


std::ostream& operator<<(std::ostream& out, const date& date)
{
	out << date.year << '.' << date.month << '.' << date.day;
	return out;
}


int date::calculateDayInYear() const
{
	if (month >= 1 && month <= 12)
		return day + days_by_month[static_cast<size_t>(month) - 1];

	return day;
}
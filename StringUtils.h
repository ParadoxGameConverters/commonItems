#ifndef STRING_UTILS_H
#define STRING_UTILS_H



// Utilities for modifying strings.



#include <string>



namespace commonItems
{

bool IsQuoted(const std::string& string);
std::string remQuotes(const std::string& in);
std::string addQuotes(const std::string& in);

// Converts characters outside ASCII to their closest ASCII equivalents (e.g. accented characters lose their diacritics), dropping characters
// that have no known equivalent. ASCII characters are left unchanged.
std::string foldToASCII(const std::string& input);

} // namespace commonItems



#endif // STRING_UTILS_H

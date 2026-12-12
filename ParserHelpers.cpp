#include "ParserHelpers.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "StringUtils.h"
#include <cctype>
#include <charconv>
#include <limits>
#include <sstream>



namespace commonItems
{

std::string getNextLexeme(std::istream& theStream);

namespace
{

// Takes the next character straight from the stream buffer. Formatted extraction (theStream >> inputChar) pays for a sentry on every
// character, which is most of the cost of skipping a block. At the end, the stream gets eofbit and failbit, as extraction would set them.
[[nodiscard]] bool readCharacter(std::istream& theStream, char& inputChar)
{
	const auto nextCharacter = theStream.rdbuf()->sbumpc();
	if (nextCharacter == std::char_traits<char>::eof())
	{
		theStream.setstate(std::ios::eofbit | std::ios::failbit);
		return false;
	}
	inputChar = static_cast<char>(nextCharacter);
	return true;
}


// Moves the stream to the character after the next newline.
void skipRestOfLine(std::istream& theStream)
{
	theStream.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}


// Consumes a quoted string, with the stream positioned just after its opening quote.
// Stops after the closing quote, which ends the token, as it does for the lexer.
void skipQuotedString(std::istream& theStream)
{
	char previousCharacter = '\0';

	char inputChar;
	while (readCharacter(theStream, inputChar))
	{
		if (inputChar == '"' && previousCharacter != '\\')
		{
			return;
		}
		previousCharacter = inputChar;
	}
}


// Consumes an R"(...)" raw string, with the stream positioned just after its opening quote.
// The literal ends on a quote preceded by a closing parenthesis. The optional delimiter sequence between the parentheses
// and quotes is not handled, raw strings that use a delimiter sequence will fail.
void skipLiteralQuote(std::istream& theStream)
{
	char previousCharacter = '\0';

	char inputChar;
	while (readCharacter(theStream, inputChar))
	{
		if (inputChar == '"' && previousCharacter == ')')
		{
			return;
		}
		previousCharacter = inputChar;
	}
}


// Skips the region opened by a quote when the token shape says it starts a quoted string or a
// literal quote: a quote at the start of a token opens a quoted string, a quote right after an 'R'
// opens an R"(...)" literal, and any other quote is just part of an ordinary token.
// Returns true when a region was skipped.
[[nodiscard]] bool skipQuoteOpenedHere(const char quote, const std::size_t charactersInToken, const char previousCharacter, std::istream& theStream)
{
	if (quote != '"')
	{
		return false;
	}
	if (charactersInToken == 0)
	{
		skipQuotedString(theStream);
		return true;
	}
	if (charactersInToken == 1 && previousCharacter == 'R')
	{
		skipLiteralQuote(theStream);
		return true;
	}
	return false;
}


// Characters that end the current token without opening or closing a brace.
[[nodiscard]] bool separatesTokens(const char character)
{
	return character == '=' || character == '?' || std::isspace(static_cast<unsigned char>(character)) != 0;
}


// Skips the characters of a braced item without materializing lexemes. braceDepth is the depth
// already open, so the caller passes 1 right after the opening brace.
void skipBracedItem(std::istream& theStream, int braceDepth)
{
	theStream >> std::noskipws;

	// Characters of the current token read so far. Only 0 and 1 matter, see skipQuoteOpenedHere.
	std::size_t charactersInToken = 0;
	char previousCharacter = '\0';

	char inputChar;
	while (readCharacter(theStream, inputChar))
	{
		if (skipQuoteOpenedHere(inputChar, charactersInToken, previousCharacter, theStream))
		{
			// The closing quote ends the token, so the next character starts a new one: "a""{" is two quoted strings.
			charactersInToken = 0;
			previousCharacter = '"';
			continue;
		}

		if (inputChar == '#')
		{
			skipRestOfLine(theStream);
			charactersInToken = 0;
			previousCharacter = '\n';
			continue;
		}

		if (inputChar == '{')
		{
			++braceDepth;
			charactersInToken = 0;
		}
		else if (inputChar == '}')
		{
			if (--braceDepth == 0)
			{
				return;
			}
			charactersInToken = 0;
		}
		else if (separatesTokens(inputChar))
		{
			charactersInToken = 0;
		}
		else
		{
			++charactersInToken;
		}

		previousCharacter = inputChar;
	}
}

} // namespace


void ignoreItem([[maybe_unused]] const std::string& unused, std::istream& theStream)
{
	auto next = getNextLexeme(theStream);
	if (next == "=" || next == "?=")
	{
		next = getNextLexeme(theStream);
	}
	if (next == "rgb" || next == "hsv" || next == "HSV" || next == "hsv360") // Needed for ignoring color. Example: "color2 = rgb { 2 4 8 }"
	{
		// Melted saves put the brace on a line of its own: "color2=rgb\n\t\t\t{ 2 4 8 }".
		while (std::isspace(theStream.peek()))
			theStream.get();
		if (theStream.peek() == '{')
		{
			next = getNextLexeme(theStream);
		}
		else // don't go further in cases like "type = rgb"
		{
			return;
		}
	}
	if (next == "{")
	{
		skipBracedItem(theStream, 1);
	}
}

void ignoreAndLogItem(const std::string& keyword, std::istream& theStream)
{
	Log(LogLevel::Debug) << "Ignoring keyword: " << keyword;
	ignoreItem(keyword, theStream);
}


void ignoreObject([[maybe_unused]] const std::string& unused, std::istream& theStream)
{
	skipBracedItem(theStream, 0);
}


void ignoreString([[maybe_unused]] const std::string& unused, std::istream& theStream)
{
	singleString ignore(theStream);
}



template <std::integral T> T stringToInteger(const std::string& str, bool skipPartialMatchWarning) // for integral types only
{
	T theInteger = 0;
	const auto last = str.data() + str.size();
	const auto [ptr, ec] = std::from_chars(str.data(), last, theInteger);
	if (ec != std::errc() || (!skipPartialMatchWarning && ptr != last)) // conversion either failed or was successful but not all characters matched
	{
		Log(LogLevel::Warning) << "string to integer - invalid argument: " << str;
	}
	return theInteger;
}
template signed char stringToInteger<signed char>(const std::string& str, bool skipPartialMatchWarning);
template unsigned char stringToInteger<unsigned char>(const std::string& str, bool skipPartialMatchWarning);
template short stringToInteger<short>(const std::string& str, bool skipPartialMatchWarning);
template unsigned short stringToInteger<unsigned short>(const std::string& str, bool skipPartialMatchWarning);
template int stringToInteger<int>(const std::string& str, bool skipPartialMatchWarning);
template unsigned int stringToInteger<unsigned int>(const std::string& str, bool skipPartialMatchWarning);
template long stringToInteger<long>(const std::string& str, bool skipPartialMatchWarning);
template unsigned long stringToInteger<unsigned long>(const std::string& str, bool skipPartialMatchWarning);
template long long stringToInteger<long long>(const std::string& str, bool skipPartialMatchWarning);
template unsigned long long stringToInteger<unsigned long long>(const std::string& str, bool skipPartialMatchWarning);

double stringToDouble(const std::string& str)
{
	double theDouble = 0.0;
	const auto last = str.data() + str.size();
	if (const auto [ptr, ec] = std::from_chars(str.data(), last, theDouble);
		 ec != std::errc() || ptr != last) // conversion either failed or was successful but not all characters matched
	{
		Log(LogLevel::Warning) << "string to double - invalid argument: " << str;
	}
	return theDouble;
}


[[nodiscard]] std::vector<int> getInts(std::istream& theStream)
{
	return intList{theStream}.getInts();
}


[[nodiscard]] std::vector<long long> getLlongs(std::istream& theStream)
{
	return llongList{theStream}.getLlongs();
}


[[nodiscard]] std::vector<unsigned long long> getULlongs(std::istream& theStream)
{
	return ullongList{theStream}.getULlongs();
}


[[nodiscard]] std::vector<double> getDoubles(std::istream& theStream)
{
	return doubleList{theStream}.getDoubles();
}


[[nodiscard]] std::vector<std::string> getStrings(std::istream& theStream)
{
	return stringList{theStream}.getStrings();
}


[[nodiscard]] int getInt(std::istream& theStream)
{
	return singleInt{theStream}.getInt();
}


[[nodiscard]] long long getLlong(std::istream& theStream)
{
	return singleLlong{theStream}.getLlong();
}


[[nodiscard]] unsigned long long getULlong(std::istream& theStream)
{
	return singleULlong{theStream}.getULlong();
}


[[nodiscard]] double getDouble(std::istream& theStream)
{
	return singleDouble{theStream}.getDouble();
}


[[nodiscard]] std::string getString(std::istream& theStream)
{
	return singleString{theStream}.getString();
}


intList::intList(std::istream& theStream)
{
	registerRegex(integerRegex, [this](const std::string& theInt, [[maybe_unused]] std::istream& unused) {
		integers.push_back(stringToInteger<int>(theInt));
	});
	registerRegex(quotedIntegerRegex, [this](const std::string& theInt, [[maybe_unused]] std::istream& unused) {
		const auto newInt = theInt.substr(1, theInt.size() - 2);
		integers.push_back(stringToInteger<int>(newInt));
	});

	parseStream(theStream);
}


llongList::llongList(std::istream& theStream)
{
	registerRegex(integerRegex, [this](const std::string& theLongLong, [[maybe_unused]] std::istream& unused) {
		llongs.push_back(stringToInteger<long long>(theLongLong));
	});
	registerRegex(quotedIntegerRegex, [this](const std::string& theLongLong, [[maybe_unused]] std::istream& unused) {
		const auto newLlong = theLongLong.substr(1, theLongLong.size() - 2);
		llongs.push_back(stringToInteger<long long>(newLlong));
	});

	parseStream(theStream);
}


ullongList::ullongList(std::istream& theStream)
{
	registerRegex(integerRegex, [this](const std::string& theUnsignedLongLong, [[maybe_unused]] std::istream& unused) {
		ullongs.push_back(stringToInteger<unsigned long long>(theUnsignedLongLong));
	});
	registerRegex(quotedIntegerRegex, [this](const std::string& theUnsignedLongLong, [[maybe_unused]] std::istream& unused) {
		const auto newULlong = theUnsignedLongLong.substr(1, theUnsignedLongLong.size() - 2);
		ullongs.push_back(stringToInteger<unsigned long long>(newULlong));
	});

	parseStream(theStream);
}

intRange::intRange(std::istream& theStream)
{
	registerRegex(integerRegex, [this](const std::string& theInt, [[maybe_unused]] std::istream& unused) {
		integers.push_back(stringToInteger<int>(theInt));
	});
	registerRegex(quotedIntegerRegex, [this](const std::string& theInt, [[maybe_unused]] std::istream& unused) {
		const auto newInt = theInt.substr(1, theInt.size() - 2);
		integers.push_back(stringToInteger<int>(newInt));
	});

	parseStream(theStream);
	if ((integers.size() % 2) != 0)
	{
		throw std::runtime_error("IntRange has an odd number of items. We cannot parse it.");
	}
	for (unsigned int i = 0; i < integers.size(); i += 2U)
	{
		const int startingInt = integers[i];
		const int additionalInts = integers[i + 1U];
		for (int j = 0; j <= additionalInts; j++)
		{
			rangedIntegers.emplace(startingInt + j);
		}
	}
}


singleInt::singleInt(std::istream& theStream)
{
	getNextTokenWithoutMatching(theStream); // remove equals
	const auto token = remQuotes(*getNextTokenWithoutMatching(theStream));

	theInt = stringToInteger<int>(token);
}


singleLlong::singleLlong(std::istream& theStream)
{
	getNextTokenWithoutMatching(theStream); // remove equals
	const auto token = remQuotes(*getNextTokenWithoutMatching(theStream));

	theLongLong = stringToInteger<long long>(token);
}


singleULlong::singleULlong(std::istream& theStream)
{
	getNextTokenWithoutMatching(theStream); // equals
	const auto token = remQuotes(*getNextTokenWithoutMatching(theStream));

	theUnsignedLongLong = stringToInteger<unsigned long long>(token);
}


simpleObject::simpleObject(std::istream& theStream)
{
	getNextTokenWithoutMatching(theStream); // remove equals

	auto braceDepth = 0;
	std::string key;
	while (true)
	{
		if (theStream.eof())
		{
			return;
		}

		char inputChar;
		theStream >> inputChar;

		if (inputChar == '{')
		{
			braceDepth++;
		}
		else if (inputChar == '}')
		{
			braceDepth--;
			if (braceDepth == 0)
			{
				return;
			}
		}
		else if (braceDepth > 1)
		{
			// Internal object; ignore.
		}
		else if (inputChar == '=')
		{
			auto value = getNextTokenWithoutMatching(theStream);
			values[key] = *value;
			key.clear();
		}
		else if (!std::isspace(inputChar))
		{
			key += inputChar;
		}
	}
}


std::string simpleObject::getValue(const std::string& key) const
{
	if (const auto valueItr = values.find(key); valueItr != values.end())
	{
		return valueItr->second;
	}
	return {};
}


int simpleObject::getValueAsInt(const std::string& key) const
{
	const auto value = getValue(key);
	if (value.empty())
	{
		return 0;
	}
	return stringToInteger<int>(value);
}


doubleList::doubleList(std::istream& theStream)
{
	registerRegex(floatRegex, [this](const std::string& theDouble, [[maybe_unused]] std::istream& unused) {
		doubles.push_back(stringToDouble(theDouble));
	});
	registerRegex(quotedFloatRegex, [this](const std::string& theDouble, [[maybe_unused]] std::istream& unused) {
		const auto newDouble = remQuotes(theDouble);
		doubles.push_back(stringToDouble(newDouble));
	});

	parseStream(theStream);
}


singleDouble::singleDouble(std::istream& theStream)
{
	getNextTokenWithoutMatching(theStream); // remove equals
	const auto token = remQuotes(*getNextTokenWithoutMatching(theStream));

	theDouble = stringToDouble(token);
}


blobList::blobList(std::istream& theStream)
{
	auto next = getNextLexeme(theStream);
	if (next == "=" || next == "?=")
	{
		next = getNextLexeme(theStream);
	}
	while (true)
	{
		if (next != "{")
		{
			break;
		}

		auto braceDepth = 0;
		std::string toReturn;
		while (true)
		{
			if (theStream.eof())
			{
				return;
			}
			char inputChar;
			theStream >> inputChar;
			if (inputChar == '{')
			{
				if (braceDepth > 0)
				{
					toReturn += inputChar;
				}
				braceDepth++;
			}
			else if (inputChar == '}')
			{
				braceDepth--;
				if (braceDepth > 0)
				{
					toReturn += inputChar;
				}
				else if (braceDepth == 0)
				{
					blobs.emplace_back(toReturn);
					toReturn.clear();
				}
				else if (braceDepth == -1)
				{
					return;
				}
			}
			else if (braceDepth == 0)
			{
				// Ignore this character. Only look for blobs.
			}
			else
			{
				toReturn += inputChar;
			}
		}
	}
}


stringList::stringList(std::istream& theStream)
{
	registerKeyword(R"("")", []([[maybe_unused]] std::istream& unused) {
	});
	registerRegex(stringRegex, [this](const std::string& theString, [[maybe_unused]] std::istream& unused) {
		strings.push_back(theString);
	});
	registerRegex(quotedStringRegex, [this](const std::string& theString, [[maybe_unused]] std::istream& unused) {
		strings.emplace_back(remQuotes(theString));
	});

	parseStream(theStream);
}


singleString::singleString(std::istream& theStream)
{
	getNextTokenWithoutMatching(theStream); // equals sign
	theString = remQuotes(*getNextTokenWithoutMatching(theStream));
}


stringOfItem::stringOfItem(std::istream& theStream)
{
	auto next = getNextLexeme(theStream);
	if (next == "=" || next == "?=")
	{
		theString += next + " ";
		next = getNextLexeme(theStream);
	}
	if (next == "rgb" || next == "hsv" || next == "HSV" || next == "hsv360") // A color: "color = hsv360 { 40 50 70 }" is one item, braces and all.
	{
		while (std::isspace(theStream.peek()))
			theStream.get();
		if (theStream.peek() == '{') // but not "type = rgb"
		{
			theString += next + " ";
			next = getNextLexeme(theStream);
		}
	}
	theString += next;

	if (next == "{")
	{
		bool inQuotes = false;
		auto braceDepth = 1;
		int backslashRun = 0; // consecutive backslashes immediately before the current character
		char inputChar;
		while (theStream >> inputChar)
		{
			theString += inputChar;

			if (inputChar == '\"')
			{
				if (backslashRun % 2 == 0) // an even number of backslashes means the quote is not escaped
				{
					inQuotes = !inQuotes;
				}
				backslashRun = 0;
			}
			else if (inputChar == '\\')
			{
				++backslashRun;
			}
			else
			{
				backslashRun = 0;
			}

			if (inputChar == '{' && !inQuotes)
			{
				braceDepth++;
			}
			else if (inputChar == '}' && !inQuotes)
			{
				braceDepth--;
				if (braceDepth == 0)
				{
					return;
				}
			}
		}
	}
	else
	{
		theScalar = remQuotes(next); // A lone value: "= none".
	}
}


stringsOfItems::stringsOfItems(std::istream& theStream)
{
	registerRegex(catchallRegex, [this](const std::string& itemName, std::istream& lambda_stream) {
		const stringOfItem theItem(lambda_stream);
		theStrings.push_back(itemName + " " + theItem.getString() + "\n");
	});

	parseStream(theStream);
}


stringsOfItemNames::stringsOfItemNames(std::istream& theStream)
{
	registerRegex(catchallRegex, [this](const std::string& itemName, std::istream& lambda_stream) {
		ignoreItem(itemName, lambda_stream);
		theStrings.push_back(itemName);
	});

	parseStream(theStream);
}


assignments::assignments(std::istream& theStream)
{
	registerRegex(catchallRegex, [this](const std::string& assignmentName, std::istream& lambda_stream) {
		getNextTokenWithoutMatching(lambda_stream); // remove equals
		auto assignmentValue = getNextTokenWithoutMatching(lambda_stream);
		theAssignments.emplace(std::make_pair(assignmentName, *assignmentValue));
	});

	parseStream(theStream);
}

} // namespace commonItems

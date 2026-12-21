#include "Parser.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <limits>

#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "StringUtils.h"



using std::filesystem::path;
using std::filesystem::u8path;



namespace
{

// Characters that can be appended to a lexeme without any special handling. Everything else -
// whitespace, quotes, braces, operators, parentheses and the comment marker - takes the slow path,
// so both paths behave identically.
constexpr auto fastLexemeCharacters = [] {
	std::array<bool, 256> table{};
	table.fill(true);
	for (const auto character: {'#', '"', '(', ')', '{', '}', '=', '?', ' ', '\t', '\n', '\v', '\f', '\r'})
	{
		table[static_cast<unsigned char>(character)] = false;
	}
	return table;
}();

[[nodiscard]] constexpr bool isFastLexemeCharacter(const char character)
{
	return fastLexemeCharacters[static_cast<unsigned char>(character)];
}

} // namespace



namespace commonItems
{
std::string getNextLexeme(std::istream& theStream);
} // namespace commonItems

namespace
{

// Moves the stream to the character after the next newline.
void skipRestOfLine(std::istream& theStream)
{
	theStream.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

// A quote is escaped by an odd run of backslashes in front of it, as in the matcher for quotedStringRegex.
bool isQuoteEscaped(const std::string_view lexeme)
{
	auto backslashRun = std::string_view::size_type{0};
	for (auto it = lexeme.rbegin(); it != lexeme.rend() && *it == '\\'; ++it)
		++backslashRun;
	return backslashRun % 2 != 0;
}

// Hand-written matchers for the patterns in CommonRegexes.h. Each accepts exactly what std::regex_match accepts for its pattern.
// '.' in ECMAScript matches anything but a line break.

bool isLineBreak(const char character)
{
	return character == '\n' || character == '\r';
}

bool isQuoted(const std::string_view text)
{
	return text.size() >= 2 && text.front() == '"' && text.back() == '"';
}

std::string_view unquote(const std::string_view text)
{
	return text.substr(1, text.size() - 2);
}

bool hasOnlyDigits(const std::string_view text)
{
	return std::ranges::all_of(text, [](const unsigned char character) {
		return std::isdigit(character) != 0;
	});
}

// [^\?={}]+|".+"
bool matchesCatchall(const std::string_view text)
{
	if (!text.empty() && text.find_first_of("?={}") == std::string_view::npos)
		return true;
	return text.size() >= 3 && isQuoted(text) && std::ranges::none_of(unquote(text), isLineBreak);
}

// -?\d+
bool matchesInteger(std::string_view text)
{
	if (text.starts_with('-'))
		text.remove_prefix(1);
	return !text.empty() && hasOnlyDigits(text);
}

// "-?\d+"
bool matchesQuotedInteger(const std::string_view text)
{
	return isQuoted(text) && matchesInteger(unquote(text));
}

// -?\d+(\.\d+)?
bool matchesFloat(std::string_view text)
{
	if (text.starts_with('-'))
		text.remove_prefix(1);
	const auto integerPart = text.substr(0, text.find('.'));
	if (integerPart.empty() || !hasOnlyDigits(integerPart))
		return false;
	if (integerPart.size() == text.size())
		return true;
	const auto fraction = text.substr(integerPart.size() + 1);
	return !fraction.empty() && hasOnlyDigits(fraction);
}

// "-?\d+(\.\d+)?"
bool matchesQuotedFloat(const std::string_view text)
{
	return isQuoted(text) && matchesFloat(unquote(text));
}

// [^[:s:]={}\[\]"]+
bool matchesString(const std::string_view text)
{
	return !text.empty() && text.find_first_of(" \t\n\v\f\r={}[]\"") == std::string_view::npos;
}

// "(?:[^"\\\n]|\\[^\n])+"
bool matchesQuotedString(const std::string_view text)
{
	if (text.size() < 3 || !isQuoted(text))
		return false;
	const auto inner = unquote(text);
	for (auto i = std::string_view::size_type{0}; i < inner.size(); ++i)
	{
		const auto character = inner[i];
		if (character == '\n')
			return false;
		if (character == '\\')
		{
			// A backslash escapes the next character, so a quote after an odd run of backslashes doesn't close the string.
			if (i + 1 >= inner.size() || inner[i + 1] == '\n')
				return false;
			++i;
		}
		else if (character == '"')
		{
			return false;
		}
	}
	return true;
}

using matcherFunction = bool (*)(std::string_view);

matcherFunction findCommonMatcher(const std::string& pattern)
{
	using namespace commonItems;
	static const std::map<std::string, matcherFunction> matchers{
		 {catchallRegex, matchesCatchall},
		 {integerRegex, matchesInteger},
		 {quotedIntegerRegex, matchesQuotedInteger},
		 {floatRegex, matchesFloat},
		 {quotedFloatRegex, matchesQuotedFloat},
		 {stringRegex, matchesString},
		 {quotedStringRegex, matchesQuotedString},
	};
	if (const auto matcher = matchers.find(pattern); matcher != matchers.end())
		return matcher->second;
	return nullptr;
}

// Skips whitespace and comments, and consumes an "=" or "?=" if that's what comes next. Anything else is left in the stream.
bool startsWithEquals(std::istream& theStream)
{
	while (true)
	{
		const auto character = theStream.peek();
		if (character == std::char_traits<char>::eof())
			return false;
		if (std::isspace(character))
		{
			theStream.get();
			continue;
		}
		if (character == '#')
		{
			skipRestOfLine(theStream);
			continue;
		}
		break;
	}

	if (theStream.peek() == '=')
	{
		theStream.get();
		return true;
	}
	if (theStream.peek() == '?')
	{
		theStream.get();
		if (theStream.peek() == '=')
		{
			theStream.get();
			return true;
		}
		theStream.putback('?');
	}
	return false;
}
} // namespace


void commonItems::absorbBOM(std::istream& theStream)
{
	if (const auto firstChar = static_cast<char>(theStream.peek()); firstChar == '\xEF')
	{
		char bitBucket[3];
		theStream.read(bitBucket, sizeof bitBucket);
	}
}


void commonItems::parser::registerKeyword(const std::string& keyword, const parsingFunction& function)
{
	registeredKeywordStrings.insert(std::make_pair(keyword, function));
}


void commonItems::parser::registerKeyword(const std::string& keyword, const parsingFunctionStreamOnly& function)
{
	registeredKeywordStringsStreamOnly.insert(std::make_pair(keyword, function));
}


void commonItems::parser::registerRegex(const std::string& keyword, const parsingFunction& function)
{
	if (const auto matcher = findCommonMatcher(keyword); matcher)
		generatedRegexes.push_back({matcher, std::regex(), function});
	else
		generatedRegexes.push_back({nullptr, std::regex(keyword), function});
}


void commonItems::parser::IgnoreUnregisteredItems()
{
	registerRegex(catchallRegex, ignoreItem);
}


void commonItems::parser::IgnoreAndLogUnregisteredItems()
{
	registerRegex(catchallRegex, ignoreAndLogItem);
}


void commonItems::parser::IgnoreAndStoreUnregisteredItems(std::set<std::string>& ignored_tokens)
{
	registerRegex(catchallRegex, [&ignored_tokens](const std::string& key, std::istream& the_stream) {
		ignored_tokens.insert(key);
		ignoreItem(key, the_stream);
	});
}


void commonItems::parser::parseStream(std::istream& theStream)
{
	auto braceDepth = 0;
	auto value = false; // tracker to indicate whether we reached the value part of key=value pair
	scalar.reset();

	// An item's value is meant to be a block. Should it be a lone value instead (religion = none), we note it down and stop there,
	// instead of parsing whatever comes after it as if it were ours. We look at the start only: a file, or a bare block, is left as is.
	// Only whitespace and comments are skipped to look, and the lexer would skip those anyway. No seeking, as tellg/seekg can't be
	// trusted on text-mode files.
	if (startsWithEquals(theStream))
	{
		const auto next = getNextTokenWithoutMatching(theStream);
		if (!next)
			return;
		if (*next != "{")
		{
			scalar = remQuotes(*next);
			return;
		}
		value = true;
		braceDepth = 1;
	}

	while (true)
	{
		if (auto token = getNextToken(theStream); token)
		{
			if (*token == "=" || *token == "?=")
			{
				if (!value)
				{
					value = true; // swapping to value part.
					continue;
				}

				// value is positive, meaning we were at value, and now we're hitting an equal. This is bad. We need to
				// manually fast-forward to brace-lvl 0 and die. The token history is only built here, since the common
				// flow never reports it. A block that is never closed ends at the end of the stream.
				std::string tokensSoFar = *token;
				char inputChar;
				while (braceDepth != 0 && theStream >> inputChar)
				{
					if (inputChar == '{')
						braceDepth++;
					if (inputChar == '}')
						braceDepth--;
					if (!isspace(inputChar))
						tokensSoFar += inputChar;
				}
				Log(LogLevel::Warning) << "Broken token syntax at " << tokensSoFar;
				return;
			}
			if (*token == "{")
				braceDepth++;
			else if (*token == "}")
			{
				braceDepth--;
				if (braceDepth == 0)
					break;
			}
			else
				Log(LogLevel::Warning) << "Unknown token while parsing stream: " << *token;
		}
		else
			break;
	}
}


void commonItems::parser::parseFile(path filename)
{
	std::ifstream theFile(filename);
	if (!theFile.is_open())
	{
		Log(LogLevel::Error) << "Could not open " << filename << " for parsing.";
		return;
	}

	absorbBOM(theFile);
	parseStream(theFile);
	theFile.close();
}


void commonItems::parser::clearRegisteredKeywords() noexcept
{
	std::map<std::string, parsingFunction>().swap(registeredKeywordStrings);
	std::map<std::string, parsingFunctionStreamOnly>().swap(registeredKeywordStringsStreamOnly);
	std::vector<registeredRegex>().swap(generatedRegexes);
}

void commonItems::parser::operator()(std::istream& theStream)
{
	this->parseStream(theStream);
}

std::optional<std::string> commonItems::parser::getNextToken(std::istream& theStream)
{
	theStream >> std::noskipws;
	std::string toReturn;

	auto gotToken = false;
	while (!gotToken)
	{
		if (theStream.eof())
			return {};

		toReturn = getNextLexeme(theStream);

		const auto strippedLexeme = remQuotes(toReturn);
		const auto isLexemeQuoted = strippedLexeme.size() < toReturn.size();

		auto matched = tryToMatchAgainstKeywords(toReturn, strippedLexeme, isLexemeQuoted, theStream);

		if (!matched)
			matched = tryToMatchAgainstRegexes(toReturn, strippedLexeme, isLexemeQuoted, theStream);

		if (!matched)
			gotToken = true;
	}

	if (!toReturn.empty())
		return toReturn;
	return std::nullopt;
}


inline bool commonItems::parser::tryToMatchAgainstKeywords(const std::string& toReturn,
	 const std::string& strippedLexeme,
	 bool isLexemeQuoted,
	 std::istream& theStream)
{
	if (const auto& match = registeredKeywordStringsStreamOnly.find(toReturn); match != registeredKeywordStringsStreamOnly.end())
	{
		match->second(theStream);
		return true;
	}
	if (const auto& match = registeredKeywordStrings.find(toReturn); match != registeredKeywordStrings.end())
	{
		match->second(toReturn, theStream);
		return true;
	}
	if (isLexemeQuoted)
	{
		if (const auto& strippedMatch = registeredKeywordStringsStreamOnly.find(strippedLexeme); strippedMatch != registeredKeywordStringsStreamOnly.end())
		{
			strippedMatch->second(theStream);
			return true;
		}
		if (const auto& strippedMatch = registeredKeywordStrings.find(strippedLexeme); strippedMatch != registeredKeywordStrings.end())
		{
			strippedMatch->second(toReturn, theStream);
			return true;
		}
	}

	return false;
}

inline bool commonItems::parser::tryToMatchAgainstRegexes(const std::string& toReturn,
	 const std::string& strippedLexeme,
	 bool isLexemeQuoted,
	 std::istream& theStream)
{
	for (const auto& [commonMatcher, regex, parsingFunction]: generatedRegexes)
	{
		if (commonMatcher ? commonMatcher(toReturn) : std::regex_match(toReturn, regex))
		{
			parsingFunction(toReturn, theStream);
			return true;
		}
	}
	if (isLexemeQuoted)
	{
		for (const auto& [commonMatcher, regex, parsingFunction]: generatedRegexes)
		{
			if (commonMatcher ? commonMatcher(strippedLexeme) : std::regex_match(strippedLexeme, regex))
			{
				parsingFunction(toReturn, theStream);
				return true;
			}
		}
	}
	return false;
}


std::optional<std::string> commonItems::parser::getNextTokenWithoutMatching(std::istream& theStream)
{
	theStream >> std::noskipws;

	std::string toReturn;

	auto gotToken = false;
	while (!gotToken)
	{
		if (theStream.eof())
			return std::nullopt;

		toReturn = getNextLexeme(theStream);
		gotToken = true;
	}

	if (!toReturn.empty())
		return toReturn;
	return std::nullopt;
}


std::string commonItems::getNextLexeme(std::istream& theStream)
{
	theStream >> std::noskipws;

	std::string toReturn;

	auto inQuotes = false;
	auto inLiteralQuote = false;
	char previousCharacter = '\0';

	// Reading through the stream buffer directly keeps a per-character sentry out of the hot loop.
	const auto streamBuffer = theStream.rdbuf();
	while (true)
	{
		const auto nextCharacter = streamBuffer->sbumpc();
		if (nextCharacter == std::char_traits<char>::eof())
		{
			theStream.setstate(std::ios::eofbit);
			break;
		}
		const auto inputChar = static_cast<char>(nextCharacter);

		// Fast path: characters that need no special handling are appended directly.
		if (isFastLexemeCharacter(inputChar))
		{
			toReturn += inputChar;
			previousCharacter = inputChar;
			continue;
		}

		if (!inQuotes && inputChar == '#')
		{
			skipRestOfLine(theStream);
			if (!toReturn.empty())
				break;
		}
		else if (inputChar == '\n')
		{
			if (!inQuotes)
			{
				if (!toReturn.empty())
					break;
			}
			else
			{
				// fix paradox' mistake and don't break proper names in half
				toReturn += " ";
			}
		}
		else if (inputChar == '\"' && !inQuotes && toReturn.empty())
		{
			inQuotes = true;
			toReturn += inputChar;
		}
		else if (inputChar == '\"' && !inQuotes && toReturn.size() == 1 && toReturn.back() == 'R')
		{
			inLiteralQuote = true;
			toReturn.pop_back();
			toReturn += inputChar;
		}
		else if (inputChar == '(' && inLiteralQuote && toReturn.size() == 1)
		{
			continue;
		}
		else if (inputChar == '"' && inLiteralQuote && previousCharacter == ')')
		{
			toReturn.pop_back();
			toReturn += inputChar;
			break;
		}
		else if (inputChar == '"' && inQuotes && !isQuoteEscaped(toReturn))
		{
			toReturn += inputChar;
			break;
		}
		else if (!inQuotes && !inLiteralQuote && std::isspace(inputChar))
		{
			if (!toReturn.empty())
				break;
		}
		else if (!inQuotes && !inLiteralQuote && inputChar == '{')
		{
			if (toReturn.empty())
			{
				toReturn += inputChar;
			}
			else
			{
				theStream.putback('{');
			}
			break;
		}
		else if (!inQuotes && !inLiteralQuote && inputChar == '}')
		{
			if (toReturn.empty())
			{
				toReturn += inputChar;
			}
			else
			{
				theStream.putback('}');
			}
			break;
		}
		else if (!inQuotes && !inLiteralQuote && inputChar == '?')
		{
			// We've likely encountered the beginning of an ExistEquals operator.
			if (toReturn.empty() || theStream.peek() != '=')
			{
				toReturn += inputChar;
			}
			else
			{
				theStream.putback('?');
				break;
			}
		}
		else if (!inQuotes && !inLiteralQuote && inputChar == '=')
		{
			if (toReturn.empty() || toReturn == "?")
			{
				toReturn += inputChar;
			}
			else
			{
				theStream.putback('=');
			}
			break;
		}
		else
		{
			toReturn += inputChar;
		}

		previousCharacter = inputChar;
	}
	return toReturn;
}

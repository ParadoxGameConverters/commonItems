#ifndef PARSER_H
#define PARSER_H


#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <string_view>



// A parser for reading Paradox Script.

namespace commonItems
{
using parsingFunction = std::function<void(const std::string&, std::istream&)>;
using parsingFunctionStreamOnly = std::function<void(std::istream&)>;
void absorbBOM(std::istream& theStream);

class parser
{
  public:
	parser() = default;
	virtual ~parser() = default;
	parser(const parser&) = default;
	parser(parser&&) noexcept = default;
	parser& operator=(const parser&) = default;
	parser& operator=(parser&&) = default;

	void registerKeyword(const std::string& keyword, const parsingFunctionStreamOnly& function);
	void registerKeyword(const std::string& keyword,
		 const parsingFunction& function); // for the few keywords that need to be returned
	void registerRegex(const std::string& keyword, const parsingFunction& function);
	void IgnoreUnregisteredItems();
	void IgnoreAndLogUnregisteredItems();
	void IgnoreAndStoreUnregisteredItems(std::set<std::string>& ignored_tokens);

	void clearRegisteredKeywords() noexcept;

	void parseStream(std::istream& theStream);
	void parseFile(std::filesystem::path filename);

	// parseStream reads a block: "= { ... }". When the item holds a lone value instead ("religion = none"), it reads just that value
	// and stops. Ask before using what was parsed: foundScalar() says whether it was a lone value, and getScalar() what it was.
	// Both are reset on each parseStream.
	[[nodiscard]] bool foundScalar() const { return scalar.has_value(); }
	[[nodiscard]] const auto& getScalar() const { return scalar; }

	std::optional<std::string> getNextToken(std::istream& theStream);
	static std::optional<std::string> getNextTokenWithoutMatching(std::istream& theStream);
	// as a function object, parse the stream.
	virtual void operator()(std::istream& theStream);

  private:
	inline bool tryToMatchAgainstKeywords(const std::string& toReturn, const std::string& strippedLexeme, bool isLexemeQuoted, std::istream& theStream);
	inline bool tryToMatchAgainstRegexes(const std::string& toReturn, const std::string& strippedLexeme, bool isLexemeQuoted, std::istream& theStream);

	std::map<std::string, parsingFunctionStreamOnly> registeredKeywordStringsStreamOnly;
	std::map<std::string, parsingFunction> registeredKeywordStrings;
	// The patterns from CommonRegexes.h are matched by hand-written functions that agree with std::regex on them, as std::regex is
	// slow to build and to match. Any other pattern is compiled and matched by std::regex.
	struct registeredRegex
	{
		bool (*commonMatcher)(std::string_view) = nullptr;
		std::regex regex;
		parsingFunction function;
	};
	std::vector<registeredRegex> generatedRegexes;

	std::optional<std::string> scalar; // the lone value we found where a block should have been.
};
} // namespace commonItems
#endif // PARSER_H
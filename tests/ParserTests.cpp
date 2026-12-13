#include "../CommonRegexes.h"
#include "../Parser.h"
#include "../ParserHelpers.h"
#include <gmock/gmock-matchers.h>
#include <gtest/gtest.h>
#include <iterator>
#include <map>
#include <regex>
#include <sstream>
#include <vector>


namespace
{
// Whether a parser with only this regex registered hands the lexeme to it.
bool parserMatches(const std::string& pattern, const std::string& lexeme)
{
	auto matched = false;
	commonItems::parser parser;
	parser.registerRegex(pattern, [&matched]([[maybe_unused]] const std::string& unused, [[maybe_unused]] std::istream& theStream) {
		matched = true;
	});
	std::stringstream input{lexeme};
	parser.parseStream(input);
	return matched;
}

void expectSameAsStdRegex(const std::string& pattern, const std::vector<std::string>& lexemes)
{
	// The parser tries the lexeme as it is, then a quoted one without its quotes.
	const std::regex regex(pattern);
	for (const auto& lexeme: lexemes)
	{
		const auto quoted = lexeme.size() >= 2 && lexeme.starts_with('"') && lexeme.ends_with('"');
		const auto expected = std::regex_match(lexeme, regex) || (quoted && std::regex_match(lexeme.substr(1, lexeme.size() - 2), regex));
		EXPECT_EQ(expected, parserMatches(pattern, lexeme)) << pattern << " on " << lexeme;
	}
}


std::string parseAndCaptureLog(commonItems::parser& parser, std::istream& theStream)
{
	std::stringstream log;
	const auto std_out_buf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	parser.parseStream(theStream);

	std::cout.rdbuf(std_out_buf);
	return log.str();
}

} // namespace


TEST(Parser_Tests, AbsorbBOMAbsorbsBOM)
{
	std::stringstream input{"\xEF\xBB\xBFMore text"};
	commonItems::absorbBOM(input);

	char buffer[256];
	input.getline(buffer, sizeof buffer);
	EXPECT_EQ("More text", std::string{buffer});
}

TEST(Parser_Tests, AbsorbBOMDoesNotAbsorbNonBOM)
{
	std::stringstream input{"More text"};
	commonItems::absorbBOM(input);

	char buffer[256];
	input.getline(buffer, sizeof buffer);
	EXPECT_EQ("More text", std::string{buffer});
}

TEST(Parser_Tests, KeywordsAreMatched)
{
	std::stringstream input{"key = value"};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerKeyword("key", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("key", test.key);
	EXPECT_EQ("value", test.value);
}

TEST(Parser_Tests, KeywordsAreMatchedForExistsEquals)
{
	std::stringstream input{"key ?= value"};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerKeyword("key", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("key", test.key);
	EXPECT_EQ("value", test.value);
}

TEST(Parser_Tests, KeywordsAreMatchedForExistsEqualsWithoutPrecedingWhitespace)
{
	std::stringstream input{"key?= value"}; // no whitespace between key and ?=
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerKeyword("key", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("key", test.key);
	EXPECT_EQ("value", test.value);
}


TEST(Parser_Tests, KeywordsWithQuestionMarkInMiddleAreMatched)
{
	std::stringstream input{"key?morekey"}; // no whitespace between key and ?=
	const auto test = commonItems::parser::getNextTokenWithoutMatching(input);

	EXPECT_TRUE(test.has_value());
	EXPECT_EQ(test.value_or(""), "key?morekey");
}


TEST(Parser_Tests, FunctionObjectEquivalentToParse)
{
	std::stringstream input{"key = value"};
	std::string value;
	commonItems::parser parser{};
	parser.registerKeyword("key", [&value](std::istream& theStream) {
		value = commonItems::getString(theStream);
	});
	parser(input);
	EXPECT_EQ("value", value);
}

TEST(Parser_Tests, QuotedKeywordsAreMatched)
{
	std::stringstream input{"\"key\" = value"};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerKeyword("key", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("\"key\"", test.key);
	EXPECT_EQ("value", test.value);
}

TEST(Parser_Tests, QuotedKeywordsAreQuotedlyMatched)
{
	std::stringstream input{"\"key\" = value"};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerKeyword("\"key\"", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("\"key\"", test.key);
	EXPECT_EQ("value", test.value);
}


TEST(Parser_Tests, QuotedValuesAreParsed)
{
	std::stringstream input{R"(key = "value quote")"};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerKeyword("key", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("key", test.key);
	EXPECT_EQ("value quote", test.value);
}


TEST(Parser_Tests, QuotedValuesWithEscapedQuotesAreParsed)
{
	std::stringstream input{R"(key = "value \"quote\" string")"};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerKeyword("key", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("key", test.key);
	EXPECT_EQ(R"(value \"quote\" string)", test.value);
}


TEST(Parser_Tests, QuotedStringRegexMatchesKeysWithEscapedQuotes)
{
	std::stringstream input{R"("More \"This is you\" Flavor"="mod/more_this_is_you_flavor.mod")"};
	std::vector<std::string> keys;
	std::vector<std::string> values;
	commonItems::parser parser;
	parser.registerRegex(commonItems::quotedStringRegex, [&keys, &values](const std::string& key, std::istream& theStream) {
		keys.push_back(key);
		values.push_back(commonItems::getString(theStream));
	});

	parser.parseStream(input);

	const std::string expected_key = R"("More \"This is you\" Flavor")";
	ASSERT_EQ(1, keys.size());
	EXPECT_EQ(expected_key, keys[0]);
	ASSERT_EQ(1, values.size());
	EXPECT_EQ("mod/more_this_is_you_flavor.mod", values[0]);
}


TEST(Parser_Tests, StringLiteralsAreParsed)
{
	std::stringstream input{"key = R\"(value \"quote\" string)\""};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerKeyword("key", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("key", test.key);
	EXPECT_EQ(R"(value "quote" string)", test.value);
}


TEST(Parser_Tests, WrongKeywordsAreIgnored)
{
	std::stringstream input{"wrongkey = value"};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerKeyword("key", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	ASSERT_TRUE(test.key.empty());
	ASSERT_TRUE(test.value.empty());
}


TEST(Parser_Tests, RegexesAreMatched)
{
	std::stringstream input{"key = value"};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerRegex("[key]+", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("key", test.key);
	EXPECT_EQ("value", test.value);
}

TEST(Parser_Tests, RegexesAreMatchedOnExistsEquals)
{
	std::stringstream input1{"key ?= value"};
	std::stringstream input2{"key?= value"}; // no whitespace between key and ?=
	std::stringstream input3{"key ?=value"}; // no whitespace between ?= and value
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerRegex("[key]+", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};

	auto test = Test(input1);
	EXPECT_EQ("key", test.key);
	EXPECT_EQ("value", test.value);

	test = Test(input2);
	EXPECT_EQ("key", test.key);
	EXPECT_EQ("value", test.value);

	test = Test(input3);
	EXPECT_EQ("key", test.key);
	EXPECT_EQ("value", test.value);
}

TEST(Parser_Tests, WrongRegexesAreIgnored)
{
	std::stringstream input{"nonsense = value"};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerRegex("[key]+", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	ASSERT_TRUE(test.key.empty());
	ASSERT_TRUE(test.value.empty());
}

TEST(Parser_Tests, QuotedRegexesAreMatched)
{
	std::stringstream input{"\"key\" = value"};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerRegex("[key]+", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("\"key\"", test.key);
	EXPECT_EQ("value", test.value);
}

TEST(Parser_Tests, QuotedRegexesAreQuotedlyMatched)
{
	std::stringstream input{"\"key\" = value"};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerRegex("[k\"ey]+", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("\"key\"", test.key);
	EXPECT_EQ("value", test.value);
}

TEST(Parser_Tests, MisQuotedRegexesAreQuotedlyMatched)
{
	std::stringstream input{R"("\"key" = value)"};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerRegex(R"([k\"\\ey]+)", [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("\"\\\"key\"", test.key);
	EXPECT_EQ("value", test.value);
}

TEST(Parser_Tests, CatchAllCatchesQuotedKeys)
{
	std::stringstream input{"\"key\" = value"};
	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerRegex(commonItems::catchallRegex, [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("\"key\"", test.key);
	EXPECT_EQ("value", test.value);
}

TEST(Parser_Tests, CatchAllCatchesQuotedKeysWithWhitespaceInside)
{
	std::stringstream input;
	input << std::noskipws;
	input << "\"this\tis a\nkey\n\" = value";

	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerRegex(commonItems::catchallRegex, [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("\"this\tis a key \"", test.key); // newlines have been replaced with spaces. This is WAD.
	EXPECT_EQ("value", test.value);
}

TEST(Parser_Tests, CatchAllCatchesQuotedKeysWithFigurativeCrapInside)
{
	std::stringstream input;
	input << std::noskipws;
	input << "\"this = is a silly { key\t} \" = value";

	class Test: commonItems::parser
	{
	  public:
		explicit Test(std::istream& stream)
		{
			registerRegex(commonItems::catchallRegex, [this](const std::string& keyword, std::istream& theStream) {
				key = keyword;
				value = commonItems::getString(theStream);
			});
			parseStream(stream);
		}
		std::string key;
		std::string value;
	};
	const auto test = Test(input);

	EXPECT_EQ("\"this = is a silly { key\t} \"", test.key);
	EXPECT_EQ("value", test.value);
}


TEST(Parser_Tests, IgnoreUnregisteredItemsIgnoresUnregisteredItems)
{
	std::stringstream input;
	input << std::noskipws;
	input << "key = value\n";
	input << "key_two = { nested_item}\n";

	commonItems::parser parser;
	parser.IgnoreUnregisteredItems();


	std::stringstream log;
	auto std_out_buf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	parser.parseStream(input);

	std::cout.rdbuf(std_out_buf);
	std::string actual_output = log.str();

	EXPECT_TRUE(actual_output.empty());
}


TEST(Parser_Tests, IgnoreAndLogUnregisteredItemsIgnoresAndLogsUnregisteredItems)
{
	std::stringstream input;
	input << std::noskipws;
	input << "key = value\n";
	input << "key_two = { nested_item}\n";

	commonItems::parser parser;
	parser.IgnoreAndLogUnregisteredItems();


	std::stringstream log;
	auto std_out_buf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	parser.parseStream(input);

	std::cout.rdbuf(std_out_buf);
	std::string actual_output = log.str();

	EXPECT_THAT(actual_output, testing::HasSubstr(R"([DEBUG]     Ignoring keyword: key)"));
	EXPECT_THAT(actual_output, testing::HasSubstr(R"([DEBUG]     Ignoring keyword: key_two)"));
}

TEST(Parser_Tests, IgnoreAndLogUnregisteredItemsIgnoresAndLogsUnregisteredItemsOnExistsEquals)
{
	std::stringstream input;
	input << std::noskipws;
	input << "key ?= value1\n";
	input << "key_two ?= { nested_item}\n";
	input << "key_three?= value3\n"; // no space before the ExistsEquals
	input << "key_four ?=value4\n";	// no space after the ExistsEquals

	commonItems::parser parser;
	parser.IgnoreAndLogUnregisteredItems();


	std::stringstream log;
	auto std_out_buf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	parser.parseStream(input);

	std::cout.rdbuf(std_out_buf);
	std::string actual_output = log.str();

	EXPECT_THAT(actual_output, testing::HasSubstr(R"([DEBUG]     Ignoring keyword: key)"));
	EXPECT_THAT(actual_output, testing::HasSubstr(R"([DEBUG]     Ignoring keyword: key_two)"));
	EXPECT_THAT(actual_output, testing::HasSubstr(R"([DEBUG]     Ignoring keyword: key_three)"));
	EXPECT_THAT(actual_output, testing::HasSubstr(R"([DEBUG]     Ignoring keyword: key_four)"));
}


TEST(Parser_Tests, IgnoreAndStoreUnregisteredItemsIgnoresUnregisteredItems)
{
	std::stringstream input;
	input << std::noskipws;
	input << "key = value\n";
	input << "key_two = { nested_item}\n";

	std::set<std::string> ignored_items;
	commonItems::parser parser;
	parser.IgnoreAndStoreUnregisteredItems(ignored_items);


	parser.parseStream(input);

	EXPECT_THAT(ignored_items, testing::UnorderedElementsAre("key", "key_two"));
}

TEST(Parser_Tests, IgnoreAndStoreUnregisteredItemsIgnoresUnregisteredItemsOnExistsEquals)
{
	std::stringstream input;
	input << std::noskipws;
	input << "key ?= value1\n";
	input << "key_two ?= { nested_item}\n";
	input << "key_three?= value3\n"; // no space before the ExistsEquals
	input << "key_four ?=value4\n";	// no space after the ExistsEquals

	std::set<std::string> ignored_items;
	commonItems::parser parser;
	parser.IgnoreAndStoreUnregisteredItems(ignored_items);


	parser.parseStream(input);

	EXPECT_THAT(ignored_items, testing::UnorderedElementsAre("key", "key_two", "key_three", "key_four"));
}
TEST(Parser_Tests, LoneValueWhereBlockShouldBeIsNotedAndNothingIsSwallowed)
{
	// religion_a = none used to read on into religion_b and parse it as if it belonged to religion_a.
	std::stringstream input;
	input << "religion_a = none\n";
	input << "religion_b = { color = red }\n";

	std::map<std::string, std::string> colors;
	std::map<std::string, std::string> scalars;
	commonItems::parser religionsParser;
	religionsParser.registerRegex(commonItems::catchallRegex, [&colors, &scalars](const std::string& religion, std::istream& theStream) {
		std::string color;
		commonItems::parser religionParser;
		religionParser.registerKeyword("color", [&color](std::istream& theStream) {
			color = commonItems::getString(theStream);
		});
		religionParser.parseStream(theStream);
		if (religionParser.foundScalar())
			scalars.emplace(religion, *religionParser.getScalar());
		else
			colors.emplace(religion, color);
	});
	religionsParser.parseStream(input);

	EXPECT_THAT(scalars, testing::UnorderedElementsAre(testing::Pair("religion_a", "none")));
	EXPECT_THAT(colors, testing::UnorderedElementsAre(testing::Pair("religion_b", "red")));
}

TEST(Parser_Tests, QuotedLoneValuesAreUnquoted)
{
	std::stringstream input{"= \"none\" key = value"};
	commonItems::parser parser;

	parser.parseStream(input);

	ASSERT_TRUE(parser.foundScalar());
	EXPECT_EQ("none", *parser.getScalar());
	EXPECT_EQ(" key = value", std::string(std::istreambuf_iterator<char>(input), {})); // the rest is left alone.
}

TEST(Parser_Tests, LoneValueIsForgottenOnNextParse)
{
	std::stringstream input{"= none"};
	std::stringstream input2{"= { }"};
	commonItems::parser parser;

	parser.parseStream(input);
	EXPECT_TRUE(parser.foundScalar());
	parser.parseStream(input2);

	EXPECT_FALSE(parser.foundScalar());
	EXPECT_FALSE(parser.getScalar());
}

TEST(Parser_Tests, BlocksAndFilesAreNotLoneValues)
{
	std::stringstream block{"= { key = value }"};
	std::stringstream existsBlock{"?= { key = value }"};
	std::stringstream file{"key = value\nkey2 = value2"};
	std::stringstream bareBlock{"{ key = value }"};
	std::string value;
	commonItems::parser parser;
	parser.registerKeyword("key", [&value](std::istream& theStream) {
		value = commonItems::getString(theStream);
	});
	parser.IgnoreUnregisteredItems();

	for (auto* stream: {&block, &existsBlock, &file, &bareBlock})
	{
		value.clear();
		parser.parseStream(*stream);
		EXPECT_FALSE(parser.foundScalar());
		EXPECT_EQ("value", value);
	}
}

TEST(Parser_Tests, CommentsBeforeLoneValuesAreSkipped)
{
	std::stringstream input{"  # we're not sure about this one\n\t= none\nkey = value"};
	commonItems::parser parser;

	parser.parseStream(input);

	ASSERT_TRUE(parser.foundScalar());
	EXPECT_EQ("none", *parser.getScalar());
}

TEST(Parser_Tests, LoneValuesOnExistsEqualsAreNoted)
{
	std::stringstream input{"?= none"};
	commonItems::parser parser;

	parser.parseStream(input);

	ASSERT_TRUE(parser.foundScalar());
	EXPECT_EQ("none", *parser.getScalar());
}


TEST(Parser_Tests, CatchallRegexMatchesAsStdRegexDoes)
{
	expectSameAsStdRegex(commonItems::catchallRegex,
		 {"key", "123", "-1.5", "a^b", "a?b", "\"quoted { = } text\"", "\"x\"", "\"\"", "R\"(raw)\"", "\xC3\xA9t\xC3\xA9"});
}

TEST(Parser_Tests, IntegerRegexesMatchAsStdRegexDoes)
{
	const std::vector<std::string> lexemes{"0", "123", "-123", "-", "--1", "1-", "12.5", "\"42\"", "\"-42\"", "\"\"", "\"4 2\"", "x1"};
	expectSameAsStdRegex(commonItems::integerRegex, lexemes);
	expectSameAsStdRegex(commonItems::quotedIntegerRegex, lexemes);
}

TEST(Parser_Tests, FloatRegexesMatchAsStdRegexDoes)
{
	const std::vector<std::string> lexemes{"1", "-1", "1.5", "-1.25", "12x34", "1:2", "1.", ".5", "1.5.5", "1..5", "\"1.5\"", "\"12x34\"", "\"-\"", "abc"};
	expectSameAsStdRegex(commonItems::floatRegex, lexemes);
	expectSameAsStdRegex(commonItems::quotedFloatRegex, lexemes);
}

TEST(Parser_Tests, StringRegexesMatchAsStdRegexDoes)
{
	const std::vector<std::string> lexemes{"word",
		 "with_underscore",
		 "a^b",
		 "a[b",
		 "a]b",
		 "a\"b",
		 "\"quoted\"",
		 "\"two words\"",
		 "\"\"",
		 "\xC3\xA9t\xC3\xA9",
		 "\"a\\\\\"",
		 "\"a\\\"",
		 "\"C:\\path\"",
		 "\"C:\\path\\\"",
		 "\"More \\\"This is you\\\" Flavor\""};
	expectSameAsStdRegex(commonItems::stringRegex, lexemes);
	expectSameAsStdRegex(commonItems::quotedStringRegex, lexemes);
}

TEST(Parser_Tests, CaretIsAnOrdinaryCharacterInCatchallAndStringRegexes)
{
	EXPECT_TRUE(parserMatches(commonItems::catchallRegex, "a^b"));
	EXPECT_TRUE(parserMatches(commonItems::stringRegex, "a^b"));
	EXPECT_FALSE(parserMatches(commonItems::catchallRegex, "a?b"));
	EXPECT_FALSE(parserMatches(commonItems::stringRegex, "a[b"));
	EXPECT_FALSE(parserMatches(commonItems::stringRegex, "a]b"));
}

TEST(Parser_Tests, FloatRegexesNeedADotBetweenTheDigits)
{
	EXPECT_TRUE(parserMatches(commonItems::floatRegex, "-12.34"));
	EXPECT_TRUE(parserMatches(commonItems::quotedFloatRegex, "\"12.34\""));
	EXPECT_FALSE(parserMatches(commonItems::floatRegex, "12x34"));
	EXPECT_FALSE(parserMatches(commonItems::floatRegex, "1:2"));
	EXPECT_FALSE(parserMatches(commonItems::quotedFloatRegex, "\"12x34\""));
}

TEST(Parser_Tests, OtherRegexesStillGoThroughStdRegex)
{
	EXPECT_TRUE(parserMatches("SAV.*", "SAV0100"));
	EXPECT_FALSE(parserMatches("SAV.*", "save"));
	EXPECT_TRUE(parserMatches(commonItems::dateRegex, "1444.11.11"));
}


TEST(Parser_Tests, LexerSkipsCommentBetweenTokens)
{
	std::stringstream input{"value # a comment with { braces } and \"quotes\"\nnext"};

	const auto first = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(first.has_value());
	EXPECT_EQ("value", *first);

	const auto second = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(second.has_value());
	EXPECT_EQ("next", *second);
}


TEST(Parser_Tests, LexerSkipsCommentThatEndsTheStream)
{
	std::stringstream input{"value # no trailing newline"};

	const auto first = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(first.has_value());
	EXPECT_EQ("value", *first);

	EXPECT_FALSE(commonItems::parser::getNextTokenWithoutMatching(input).has_value());
}


TEST(Parser_Tests, LexerSkipsLoneHashThatEndsTheStream)
{
	std::stringstream input{"value #"};

	const auto first = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(first.has_value());
	EXPECT_EQ("value", *first);

	EXPECT_FALSE(commonItems::parser::getNextTokenWithoutMatching(input).has_value());
	EXPECT_TRUE(input.eof());
}


TEST(Parser_Tests, LexerKeepsHashInsideQuotes)
{
	std::stringstream input{"\"a # not a comment\" next"};

	const auto first = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(first.has_value());
	EXPECT_EQ("\"a # not a comment\"", *first);

	const auto second = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(second.has_value());
	EXPECT_EQ("next", *second);
}


TEST(Parser_Tests, LexerSkipsCommentsWithWindowsLineEndings)
{
	std::stringstream input{"first # a comment\r\nsecond # another one\r\n\r\nthird"};

	const auto first = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(first.has_value());
	EXPECT_EQ("first", *first);

	const auto second = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(second.has_value());
	EXPECT_EQ("second", *second);

	const auto third = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(third.has_value());
	EXPECT_EQ("third", *third);
}


TEST(Parser_Tests, LexerSkipsCommentsWithNonAsciiBytes)
{
	// UTF-8 "č", then 0xFF, which must not be taken for the end of the stream.
	std::stringstream input{"first # \xC4\x8D \xFF \x80\nsecond"};

	const auto first = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(first.has_value());
	EXPECT_EQ("first", *first);

	const auto second = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(second.has_value());
	EXPECT_EQ("second", *second);
}


TEST(Parser_Tests, CommentsAfterValuesAreSkipped)
{
	std::stringstream input;
	input << "first = value # a comment with { a brace\n";
	input << "second = \"quoted # not a comment\" # a comment with } a brace\n";
	input << "third = # a comment between the equals and the value\n";
	input << "\tvalue3\n";
	input << "fourth = { # a comment after the opening brace\n";
	input << "\tvalue4 # a comment after a block member\n";
	input << "} # a comment after the closing brace\n";
	input << "#";

	std::map<std::string, std::string> values;
	std::vector<std::string> blockValues;
	commonItems::parser parser;
	parser.registerKeyword("fourth", [&blockValues](std::istream& theStream) {
		blockValues = commonItems::getStrings(theStream);
	});
	parser.registerRegex(commonItems::catchallRegex, [&values](const std::string& keyword, std::istream& theStream) {
		values[keyword] = commonItems::getString(theStream);
	});
	parser.parseStream(input);

	EXPECT_THAT(values,
		 testing::UnorderedElementsAre(testing::Pair("first", "value"), testing::Pair("second", "quoted # not a comment"), testing::Pair("third", "value3")));
	EXPECT_THAT(blockValues, testing::ElementsAre("value4"));
}


TEST(Parser_Tests, BrokenTokenWarningQuotesTheOffendingTokenAndTheRestOfTheBlock)
{
	std::stringstream input{"key = { a = b = c }"};
	commonItems::parser parser;

	const auto log = parseAndCaptureLog(parser, input);

	// The history starts at the '=' that broke the syntax: the tokens read before it are gone,
	// and everything after it is echoed with the whitespace removed.
	EXPECT_THAT(log, testing::HasSubstr("[WARNING] Broken token syntax at =b=c}"));
	EXPECT_THAT(log, testing::Not(testing::HasSubstr("Broken token syntax at key")));
}


TEST(Parser_Tests, BrokenTokenWarningKeepsNestedBracesInTheRestOfTheBlock)
{
	std::stringstream input{"key = { a = b = { c } }"};
	commonItems::parser parser;

	const auto log = parseAndCaptureLog(parser, input);

	EXPECT_THAT(log, testing::HasSubstr("[WARNING] Broken token syntax at =b={c}}"));
}


TEST(Parser_Tests, BrokenTokenWarningDoesNotEchoTheBlockOpener)
{
	std::stringstream input{"= { a = b }"};
	commonItems::parser parser;

	const auto log = parseAndCaptureLog(parser, input);

	// A bare block opened by "= {" used to seed the history with the opener, which is now gone.
	EXPECT_THAT(log, testing::HasSubstr("[WARNING] Broken token syntax at =b}"));
	EXPECT_THAT(log, testing::Not(testing::HasSubstr("Broken token syntax at ={a=")));
}


TEST(Parser_Tests, BrokenTokenWarningStopsAtTheEndOfAnUnclosedBlock)
{
	// A truncated file, or braces inside comments and strings, can leave the block open until the end of the stream.
	std::stringstream input{"key = { a = b = { c"};
	commonItems::parser parser;

	const auto log = parseAndCaptureLog(parser, input);

	EXPECT_THAT(log, testing::HasSubstr("[WARNING] Broken token syntax at =b={c"));
	EXPECT_TRUE(input.eof());
}


TEST(Parser_Tests, LexerReturnsTokensLongerThanTheStreamBuffer)
{
	const std::string longToken(5000, 'x');
	std::stringstream input{longToken};

	const auto token = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(token.has_value());
	EXPECT_EQ(longToken, *token);
}


TEST(Parser_Tests, LexerSkipsCommentsLongerThanTheStreamBuffer)
{
	std::stringstream input;
	input << "first # " << std::string(4000, 'c') << "\nsecond";

	const auto first = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(first.has_value());
	EXPECT_EQ("first", *first);

	const auto second = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(second.has_value());
	EXPECT_EQ("second", *second);
}


TEST(Parser_Tests, LexerEndsQuotedStringAfterEvenBackslashRun)
{
	std::stringstream input{R"("a\\" = value)"};

	const auto token = commonItems::parser::getNextTokenWithoutMatching(input);

	const std::string expected = R"("a\\")";
	ASSERT_TRUE(token.has_value());
	EXPECT_EQ(expected, *token);
}


TEST(Parser_Tests, LexerKeepsQuoteEscapedByOddBackslashRunInQuotedString)
{
	std::stringstream input{R"("a\\\" b" = value)"};

	const auto token = commonItems::parser::getNextTokenWithoutMatching(input);

	const std::string expected = R"("a\\\" b")";
	ASSERT_TRUE(token.has_value());
	EXPECT_EQ(expected, *token);
}


TEST(Parser_Tests, LexerKeepsEscapedQuoteInQuotedString)
{
	std::stringstream input{R"("a\"b" = value)"};

	const auto token = commonItems::parser::getNextTokenWithoutMatching(input);

	const std::string expected = R"("a\"b")";
	ASSERT_TRUE(token.has_value());
	EXPECT_EQ(expected, *token);
}


TEST(Parser_Tests, LexerReportsEndOfStreamAfterTheLastToken)
{
	std::stringstream input{"token"};

	const auto token = commonItems::parser::getNextTokenWithoutMatching(input);
	ASSERT_TRUE(token.has_value());
	EXPECT_EQ("token", *token);

	EXPECT_TRUE(input.eof());
	EXPECT_FALSE(commonItems::parser::getNextTokenWithoutMatching(input).has_value());
}

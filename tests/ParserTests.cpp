#include "../CommonRegexes.h"
#include "../Parser.h"
#include "../ParserHelpers.h"
#include <gmock/gmock-matchers.h>
#include <gtest/gtest.h>
#include <iterator>
#include <map>
#include <sstream>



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


namespace
{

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

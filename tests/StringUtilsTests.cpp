#include "../StringUtils.h"
extern "C"
{
#include "../external/anyascii/utf8.h"
}
#include <gtest/gtest.h>



TEST(StringUtils_Tests, IsQuotedTrueWhenQuoted)
{
	EXPECT_TRUE(commonItems::IsQuoted(R"("quoted")"));
}


TEST(StringUtils_Tests, IsQuotedFalseWhenFirstQuoteMissing)
{
	EXPECT_FALSE(commonItems::IsQuoted(R"(partially_quoted")"));
}


TEST(StringUtils_Tests, IsQuotedFalseWhenLastQuoteMissing)
{
	EXPECT_FALSE(commonItems::IsQuoted(R"("partially_quoted)"));
}


TEST(StringUtils_Tests, IsQuotedFalseWhenBothQuotesMissing)
{
	EXPECT_FALSE(commonItems::IsQuoted(R"(unquoted)"));
}


TEST(StringUtils_Tests, RemQuotesRemovesQuotes)
{
	const std::string quotedString{R"("Quoted string")"};
	const auto unquotedString = commonItems::remQuotes(quotedString);

	ASSERT_EQ("Quoted string", unquotedString);
}


TEST(StringUtils_Tests, RemQuotesRequiresStartingQuotes)
{
	const std::string quotedString{R"(Quoted string")"};
	const auto unquotedString = commonItems::remQuotes(quotedString);

	ASSERT_EQ(R"(Quoted string")", unquotedString);
}


TEST(StringUtils_Tests, RemQuotesRequiresEndingQuotes)
{
	const std::string quotedString{R"("Quoted string)"};
	const auto unquotedString = commonItems::remQuotes(quotedString);

	ASSERT_EQ(R"("Quoted string)", unquotedString);
}


TEST(StringUtils_Tests, RemQuotesLeavesSingleQuote)
{
	const std::string quotedString{R"(")"};
	const auto unquotedString = commonItems::remQuotes(quotedString);

	ASSERT_EQ(R"(")", unquotedString);
}


TEST(StringUtils_Tests, AddQuotesTurnsEmptyStringIntoQuoted)
{
	const std::string unquotedString;
	const auto quotedString = commonItems::addQuotes(unquotedString);

	ASSERT_EQ(R"("")", quotedString);
}


TEST(StringUtils_Tests, AddQuotesLeavesAlreadyQuotedStringAlone)
{
	const std::string alreadyQuotedString{R"("already quoted")"};
	const auto quotedString = commonItems::addQuotes(alreadyQuotedString);

	ASSERT_EQ(R"("already quoted")", quotedString);
}


TEST(StringUtils_Tests, AddQuotesAddsQuotesToUnquotedString)
{
	const std::string unqQuotedString{R"(not quoted)"};
	const auto quotedString = commonItems::addQuotes(unqQuotedString);

	ASSERT_EQ(R"("not quoted")", quotedString);
}

TEST(StringUtils_Tests, AddQuotesLeavesSingleQuote)
{
	const std::string singleQuoteString{R"(")"};
	const auto quotedString = commonItems::addQuotes(singleQuoteString);

	ASSERT_EQ(R"(")", quotedString);
}

TEST(StringUtils_Tests, AddQuotesLeavesImproperlyQuotedStringAsIs)
{
	const std::string improperlyQuotedString{R"("c)"};
	const auto quotedString = commonItems::addQuotes(improperlyQuotedString);

	ASSERT_EQ(R"("c)", quotedString);
}

TEST(StringUtils_Tests, FoldToASCIILeavesASCIIAlone)
{
	EXPECT_EQ("Cezayir-i Garb 123 !?", commonItems::foldToASCII("Cezayir-i Garb 123 !?"));
}

TEST(StringUtils_Tests, FoldToASCIIFoldsPolishDiacritics)
{
	// Łódź ("d" is written as an octal escape so it doesn't extend the preceding hex escape)
	EXPECT_EQ("Lodz", commonItems::foldToASCII("\xC5\x81\xC3\xB3\144\xC5\xBA"));
	// Łękołody
	EXPECT_EQ("Lekolody", commonItems::foldToASCII("\xC5\x81\xC4\x99ko\xC5\x82ody"));
	// Żur
	EXPECT_EQ("Zur", commonItems::foldToASCII("\xC5\xBBur"));
	// Zürich
	EXPECT_EQ("Zurich", commonItems::foldToASCII("Z\xC3\xBCrich"));
}

TEST(StringUtils_Tests, FoldToASCIIFoldsExtendedLatin)
{
	// āăąēîïĩíĝġńñšŝśûůŷ
	EXPECT_EQ("aaaeiiiiggnnsssuuy",
		 commonItems::foldToASCII(
			  "\xC4\x81\xC4\x83\xC4\x85\xC4\x93\xC3\xAE\xC3\xAF\xC4\xA9\xC3\xAD\xC4\x9D\xC4\xA1\xC5\x84\xC3\xB1\xC5\xA1\xC5\x9D\xC5\x9B\xC3\xBB\xC5\xAF\xC5\xB7"));
	// Ý
	EXPECT_EQ("Y", commonItems::foldToASCII("\xC3\x9D"));
}

TEST(StringUtils_Tests, FoldToASCIIFoldsCyrillic)
{
	// Москва
	EXPECT_EQ("Moskva", commonItems::foldToASCII("\xD0\x9C\xD0\xBE\xD1\x81\xD0\xBA\xD0\xB2\xD0\xB0"));
}

TEST(StringUtils_Tests, FoldToASCIIFoldsGreek)
{
	// Αθήνα
	EXPECT_EQ("Athina", commonItems::foldToASCII("\xCE\x91\xCE\xB8\xCE\xAE\xCE\xBD\xCE\xB1"));
}

TEST(StringUtils_Tests, FoldToASCIIExpandsMultiCharacterFolds)
{
	// ß
	EXPECT_EQ("ss", commonItems::foldToASCII("\xC3\x9F"));
	// Æ
	EXPECT_EQ("Ae", commonItems::foldToASCII("\xC3\x86"));
	// €
	EXPECT_EQ("EUR", commonItems::foldToASCII("\xE2\x82\xAC"));
}

TEST(StringUtils_Tests, FoldToASCIIHandlesEmptyString)
{
	EXPECT_EQ("", commonItems::foldToASCII(""));
}

TEST(StringUtils_Tests, FoldToASCIIDropsCharactersWithoutASCIIEquivalent)
{
	// U+E000, a private use code point, surrounded by "a" and "b" ("b" is written as an octal escape so it doesn't extend the preceding hex escape)
	EXPECT_EQ("ab", commonItems::foldToASCII("a\xEE\x80\x80\142"));
}

TEST(StringUtils_Tests, FoldToASCIISurvivesTruncatedUTF8Input)
{
	// "ü" is 0xC3 0xBC; the trailing byte is missing.
	EXPECT_EQ("Endul", commonItems::foldToASCII("Endul\xC3"));
}

TEST(StringUtils_Tests, FoldToASCIISurvivesInvalidUTF8Input)
{
	// 0xE2 opens a three-byte sequence that "r" doesn't continue.
	EXPECT_EQ("Eyalet-i Cezayir-i Gb", commonItems::foldToASCII("Eyalet-i Cezayir-i G\xE2rb"));
}

TEST(StringUtils_Tests, Utf8DecodeDecodesValidCodePoint)
{
	uint32_t state = UTF8_ACCEPT;
	uint32_t codePoint = 0;
	utf8_decode(&state, &codePoint, 0xC5); // first byte of Ł
	EXPECT_NE(UTF8_ACCEPT, state);
	EXPECT_NE(UTF8_REJECT, state);
	utf8_decode(&state, &codePoint, 0x81); // second byte of Ł
	EXPECT_EQ(UTF8_ACCEPT, state);
	EXPECT_EQ(0x0141u, codePoint);
}

TEST(StringUtils_Tests, Utf8DecodeRejectsByteOutsideByteRange)
{
	uint32_t state = UTF8_ACCEPT;
	uint32_t codePoint = 0;
	utf8_decode(&state, &codePoint, 0x100);

	EXPECT_EQ(UTF8_REJECT, state);
}

TEST(StringUtils_Tests, Utf8DecodeRejectsHugeByte)
{
	uint32_t state = UTF8_ACCEPT;
	uint32_t codePoint = 0;
	utf8_decode(&state, &codePoint, 0xFFFFFFFF);

	EXPECT_EQ(UTF8_REJECT, state);
}

TEST(StringUtils_Tests, Utf8DecodeRejectsInvalidState)
{
	uint32_t state = 1000;
	uint32_t codePoint = 0;
	utf8_decode(&state, &codePoint, 'A');

	EXPECT_EQ(UTF8_REJECT, state);
}
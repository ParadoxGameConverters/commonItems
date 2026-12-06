#include "../CommonFunctions.h"
#include "../OSCompatibilityLayer.h"
#include <gtest/gtest.h>



TEST(OSCompatibilityLayerTests, EmptySteamIDReturnsNullopt)
{
	EXPECT_EQ(commonItems::getSteamInstallPath(""), std::nullopt);
}


TEST(OSCompatibilityLayerTests, EmptyGOGIDReturnsNullopt)
{
	EXPECT_EQ(commonItems::getGOGInstallPath(""), std::nullopt);
}


// Windows-1252 text fed as UTF-8, as happens with names read from EU4 saves. 0xE2 is "â" in Windows-1252, but in UTF-8 it opens a
// 3-byte sequence that "rb" doesn't complete.
TEST(OSCompatibilityLayerTests, ConvertUTF8ToASCIISurvivesInvalidUTF8Input)
{
	const auto ascii = commonItems::convertUTF8ToASCII("Eyalet-i Cezayir-i G\xe2rb");

	EXPECT_TRUE(ascii.starts_with("Eyalet-i Cezayir-i G"));
	EXPECT_TRUE(ascii.ends_with("rb"));
}


TEST(OSCompatibilityLayerTests, ConvertUTF8ToASCIISurvivesTruncatedUTF8Input)
{
	// "ü" is 0xC3 0xBC; the trailing byte is missing.
	const auto ascii = commonItems::convertUTF8ToASCII("Endul\xc3");

	EXPECT_TRUE(ascii.starts_with("Endul"));
}


TEST(OSCompatibilityLayerTests, ConvertUTF8ToASCIILeavesPlainASCIIAlone)
{
	EXPECT_EQ("Cezayir-i Garb", commonItems::convertUTF8ToASCII("Cezayir-i Garb"));
}


TEST(OSCompatibilityLayerTests, NormalizeUTF8PathSurvivesInvalidUTF8Input)
{
	const auto path = commonItems::normalizeUTF8Path("Eyalet-i Cezayir-i G\xe2rb");

	EXPECT_TRUE(path.starts_with("Eyalet-i Cezayir-i G"));
	EXPECT_TRUE(path.ends_with("rb"));
}


TEST(OSCompatibilityLayerTests, ConvertUTF8ToWin1252SurvivesInvalidUTF8Input)
{
	const auto win1252 = commonItems::convertUTF8ToWin1252("Eyalet-i Cezayir-i G\xe2rb");

	EXPECT_TRUE(win1252.starts_with("Eyalet-i Cezayir-i G"));
	EXPECT_TRUE(win1252.ends_with("rb"));
}

TEST(OSCompatibilityLayerTests, NormalizeUTF8PathReplacesReservedCharacters)
{
	EXPECT_EQ("a_b_c_d_e_f_g_h_i", commonItems::normalizeUTF8Path("a/b\\c:d*e?f\"g<h>i"));
}


TEST(OSCompatibilityLayerTests, NormalizeUTF8PathDropsTabsAndLineBreaks)
{
	EXPECT_EQ("abc", commonItems::normalizeUTF8Path("a\tb\nc"));
	EXPECT_EQ("abc", commonItems::normalizeUTF8Path("a\rb\tc"));
}


TEST(OSCompatibilityLayerTests, NormalizeUTF8PathKeepsOrdinaryCharacters)
{
	EXPECT_EQ("my file-name.dds", commonItems::normalizeUTF8Path("my file-name.dds"));
}


TEST(OSCompatibilityLayerTests, NormalizeStringPathReplacesSpacesAndDashes)
{
	EXPECT_EQ("my_file_name.dds", normalizeStringPath("my file-name.dds"));
}


TEST(OSCompatibilityLayerTests, NormalizeStringPathAlsoReplacesReservedCharacters)
{
	EXPECT_EQ("a_b_c", normalizeStringPath("a/b c"));
}

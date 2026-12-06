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
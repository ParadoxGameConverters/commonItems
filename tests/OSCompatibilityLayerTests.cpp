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
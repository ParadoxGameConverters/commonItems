#include "../ModLoader/Mod.h"
#include <gmock/gmock-matchers.h>
#include <gtest/gtest.h>
#include <set>
#include <string>
#include <vector>



using testing::UnorderedElementsAre;





TEST(ModTests, ParenthesizedModsCompareEqualByNameAndPath)
{
	const std::vector<Mod> mods{Mod{"", "modfilename1.mod"}, Mod{"", "oddlyshaped.mod.mod.mod.mod"}};

	EXPECT_THAT(mods, UnorderedElementsAre(Mod("", "oddlyshaped.mod.mod.mod.mod"), Mod("", "modfilename1.mod")));

	const Mod expected{.name = "The Mod", .path = "mod/themod.mod", .dependencies = {"Packed Mod"}};
	EXPECT_EQ(Mod("The Mod", "mod/themod.mod"), expected);
}

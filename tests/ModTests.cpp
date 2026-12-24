#include "../ModLoader/Mod.h"
#include <gmock/gmock-matchers.h>
#include <gtest/gtest.h>
#include <set>
#include <string>
#include <vector>



using testing::UnorderedElementsAre;



// Equality is by name and path only: dependencies and replacedFolders are derived by ModLoader
// after a mod is located, so they must not affect equality.
TEST(ModTests, ModsWithSameNameAndPathCompareEqual)
{
	const Mod mod("The Mod", "mod/themod.mod");

	EXPECT_EQ(mod, Mod("The Mod", "mod/themod.mod"));
}


TEST(ModTests, ModsWithDifferentDependenciesCompareEqual)
{
	const Mod mod("The Mod", "mod/themod.mod", std::set<Name>{"Packed Mod"});

	EXPECT_EQ(mod, Mod("The Mod", "mod/themod.mod", std::set<Name>{"Missing Mod"}));
	EXPECT_EQ(mod, Mod("The Mod", "mod/themod.mod"));
}


TEST(ModTests, ModsWithDifferentReplacedFoldersCompareEqual)
{
	const Mod mod("The Mod", "mod/themod.mod", {}, std::set<Path>{"common"});

	EXPECT_EQ(mod, Mod("The Mod", "mod/themod.mod", {}, std::set<Path>{"history"}));
	EXPECT_EQ(mod, Mod("The Mod", "mod/themod.mod"));
}


TEST(ModTests, ModsWithDifferentNamesDoNotCompareEqual)
{
	EXPECT_NE(Mod("The Mod", "mod/themod.mod"), Mod("A Different Mod", "mod/themod.mod"));
}


TEST(ModTests, ModsWithDifferentPathsDoNotCompareEqual)
{
	EXPECT_NE(Mod("The Mod", "mod/themod.mod"), Mod("The Mod", "mod/a_different_mod.mod"));
}
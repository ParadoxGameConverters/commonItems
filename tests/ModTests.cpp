#include "../ModLoader/Mod.h"
#include <gmock/gmock-matchers.h>
#include <gtest/gtest.h>
#include <set>
#include <string>
#include <vector>



using testing::UnorderedElementsAre;



TEST(ModTests, ParenthesizedConstructionWithNameAndPathWorks)
{
	const Mod mod("The Mod", "mod/themod.mod");

	EXPECT_EQ(mod.name, "The Mod");
	EXPECT_EQ(mod.path, Path("mod/themod.mod"));
	EXPECT_TRUE(mod.dependencies.empty());
	EXPECT_TRUE(mod.replacedFolders.empty());
}


TEST(ModTests, ParenthesizedConstructionWithDependenciesWorks)
{
	const Mod mod("The Mod", "mod/themod.mod", std::set<Name>{"Packed Mod", "Missing Mod"});

	EXPECT_EQ(mod.name, "The Mod");
	EXPECT_EQ(mod.path, Path("mod/themod.mod"));
	EXPECT_THAT(mod.dependencies, UnorderedElementsAre("Packed Mod", "Missing Mod"));
	EXPECT_TRUE(mod.replacedFolders.empty());
}


TEST(ModTests, ParenthesizedConstructionWithReplacedFoldersWorks)
{
	const Name name = "The Mod";
	const Path path = "mod/themod.mod";
	const std::set<Name> dependencies{"Packed Mod"};
	const std::set<Path> replacedFolders{"common", "history"};

	const Mod mod(name, path, dependencies, replacedFolders);

	EXPECT_EQ(mod.name, name);
	EXPECT_EQ(mod.path, path);
	EXPECT_THAT(mod.dependencies, UnorderedElementsAre("Packed Mod"));
	EXPECT_THAT(mod.replacedFolders, UnorderedElementsAre(Path("common"), Path("history")));
}


TEST(ModTests, ParenthesizedEmplaceBackWorks)
{
	std::vector<Mod> mods;
	mods.emplace_back(Mod("", "modfilename1.mod")); // the pattern CK2ToEU4's Configuration uses
	mods.emplace_back("The Mod", "mod/themod.mod");
	mods.emplace_back(Mod("Packed Mod", "mod/packedmod.mod", std::set<Name>{"The Mod"}));

	ASSERT_EQ(mods.size(), 3);
	EXPECT_EQ(mods[0].name, "");
	EXPECT_EQ(mods[0].path, Path("modfilename1.mod"));
	EXPECT_EQ(mods[1].name, "The Mod");
	EXPECT_EQ(mods[1].path, Path("mod/themod.mod"));
	EXPECT_THAT(mods[2].dependencies, UnorderedElementsAre("The Mod"));
}


TEST(ModTests, ParenthesizedModsCompareEqualByNameAndPath)
{
	const std::vector<Mod> mods{Mod{"", "modfilename1.mod"}, Mod{"", "oddlyshaped.mod.mod.mod.mod"}};

	EXPECT_THAT(mods, UnorderedElementsAre(Mod("", "oddlyshaped.mod.mod.mod.mod"), Mod("", "modfilename1.mod")));

	const Mod expected{.name = "The Mod", .path = "mod/themod.mod", .dependencies = {"Packed Mod"}};
	EXPECT_EQ(Mod("The Mod", "mod/themod.mod"), expected);
}

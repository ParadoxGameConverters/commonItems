#ifndef MOD_H_
#define MOD_H_


#include <filesystem>
#include <set>
#include <string>



using Name = std::string;
using Path = std::filesystem::path;

struct Mod
{
	Name name{};
	Path path{};
	std::set<Name> dependencies{};
	std::set<Path> replacedFolders{};
};


// Equality is by identity (name and path) only.
[[nodiscard]] inline bool operator==(const Mod& lhs, const Mod& rhs)
{
	return lhs.name == rhs.name && lhs.path == rhs.path;
}



#endif // MOD_H_
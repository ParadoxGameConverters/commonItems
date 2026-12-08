#include "LocalizationDatabase.h"

#include <algorithm>
#include <fstream>

#include "../CommonFunctions.h"
#include "../Log.h"
#include "../Parser.h"



using std::filesystem::path;
using std::filesystem::u8path;



commonItems::LocalizationDatabase::LocalizationDatabase(std::string base_language, std::vector<std::string> other_languages)
{
	// The base language is always the first header.
	language_headers_.reserve(other_languages.size() + 1);
	language_headers_.push_back({.header = "l_" + base_language + ":", .language = std::move(base_language)});
	for (auto& language: other_languages)
	{
		language_headers_.push_back({.header = "l_" + language + ":", .language = std::move(language)});
	}
}


void commonItems::LocalizationDatabase::ScrapeLocalizations(const ModFilesystem& mod_filesystem, const path& localization_folder)
{
	Log(LogLevel::Info) << "Reading Localization...";

	const auto localization_files = mod_filesystem.GetAllFilesInFolderRecursive(localization_folder);
	int lines_count = 0;
	for (const auto& file: localization_files)
	{
		if (file.extension() == ".yml")
		{
			lines_count += ScrapeFile(file);
		}
	}

	Log(LogLevel::Info) << lines_count << " localization lines read.";
}


int commonItems::LocalizationDatabase::ScrapeStream(std::istream& stream)
{
	absorbBOM(stream);
	int lines_read = 0;
	std::string current_language;

	// A single line buffer is reused, so only the scraped key and localization allocate.
	std::string line;
	while (std::getline(stream, line))
	{
		const auto stripped_line = StripLine(line);
		if (stripped_line.empty())
		{
			continue;
		}
		if (UpdateLanguage(stripped_line, current_language))
		{
			continue;
		}
		if (current_language.empty())
		{
			Log(LogLevel::Warning) << "Scraping loc line [" << line << "] without language specified!";
			continue;
		}
		const auto [key, localization] = ExtractKeyLocalizationPair(stripped_line);
		if (key.empty() || localization.empty())
		{
			continue;
		}

		std::string key_string(key);
		if (auto itr = localizations_.find(key_string); itr != localizations_.end())
		{
			itr->second.ModifyLocalization(current_language, std::string(localization));
		}
		else
		{
			LocalizationBlock new_block(key_string, language_headers_.front().language);
			new_block.ModifyLocalization(current_language, std::string(localization));
			localizations_.emplace(std::move(key_string), std::move(new_block));
		}
		++lines_read;
	}

	return lines_read;
}


std::optional<commonItems::LocalizationBlock> commonItems::LocalizationDatabase::GetLocalizationBlock(const std::string& key) const
{
	if (const auto itr = localizations_.find(key); itr != localizations_.end())
	{
		return itr->second;
	}
	return std::nullopt;
}


void commonItems::LocalizationDatabase::AddOrModifyLocalizationBlock(const std::string& key, const LocalizationBlock& new_block)
{
	{
		if (auto [itr, success] = localizations_.emplace(key, new_block); !success)
		{
			itr->second = new_block;
		}
	}
}


std::string_view commonItems::LocalizationDatabase::StripLine(const std::string& line)
{
	if (line.length() < 4)
	{
		return {};
	}

	const auto isspace = [](char x) {
		return std::isspace(static_cast<unsigned char>(x));
	};
	const auto first_non_space = std::ranges::find_if_not(line, isspace);
	if (first_non_space == line.end() || *first_non_space == '#')
	{
		return {};
	}

	const auto last_non_space = std::ranges::find_if_not(line.rbegin(), line.rend(), isspace);
	const std::string_view stripped_line(first_non_space, last_non_space.base());
	return stripped_line;
}


bool commonItems::LocalizationDatabase::UpdateLanguage(std::string_view line, std::string& current_language) const
{
	if (!line.starts_with("l_"))
	{
		return false;
	}

	// Only a bare "l_language:" line, optionally followed by a comment, is a header.
	// Keys such as l_german:1 "Deutsch" also start with l_.
	auto header_candidate = line.substr(0, line.find('#'));
	while (!header_candidate.empty() && std::isspace(static_cast<unsigned char>(header_candidate.back())))
	{
		header_candidate.remove_suffix(1);
	}
	if (!header_candidate.ends_with(':'))
	{
		return false;
	}

	for (const auto& [header, language]: language_headers_)
	{
		if (header_candidate == header)
		{
			current_language = language;
			return true;
		}
	}

	current_language.clear();
	return true;
}


commonItems::LocalizationDatabase::KeyLocalizationPair commonItems::LocalizationDatabase::ExtractKeyLocalizationPair(std::string_view line)
{
	const auto separator_location = line.find_first_of(':');
	if (separator_location == std::string_view::npos)
	{
		return {};
	}

	const auto key = line.substr(0, separator_location);
	const auto new_line = line.substr(separator_location + 1);
	const auto quote_index = new_line.find_first_of('\"');
	const auto quote_two_index = new_line.find_last_of('\"');
	if (quote_index == std::string_view::npos || quote_two_index == std::string_view::npos || quote_two_index - quote_index == 0)
	{
		// Malformed line - report no pair so the caller does not build strings it would discard.
		return {};
	}

	return {key, new_line.substr(quote_index + 1, quote_two_index - quote_index - 1)};
}


int commonItems::LocalizationDatabase::ScrapeFile(const path& file_path)
{
	std::ifstream file(file_path);
	if (!file.is_open())
	{
		return 0;
	}

	return ScrapeStream(file);
}

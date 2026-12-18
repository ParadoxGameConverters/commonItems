#include "StringUtils.h"
extern "C"
{
#include <external/anyascii/anyascii.h>
#include <external/anyascii/utf8.h>
}



namespace commonItems
{


bool IsQuoted(const std::string& string)
{
	return string.starts_with('"') && string.ends_with('"');
}


std::string remQuotes(const std::string& in)
{
	const auto length = in.size();

	if (length < 2)
	{
		return in;
	}

	if (!in.starts_with('"') || !in.ends_with('"'))
	{
		return in;
	}

	return in.substr(1, length - 2);
}


std::string addQuotes(const std::string& in)
{
	if (in.size() > 2 && in.starts_with('"') && in.ends_with('"'))
	{
		return in;
	}
	if (!in.starts_with('"') && !in.ends_with('"'))
	{
		return std::string{'"' + in + '"'};
	}
	return in;
}


std::string foldToASCII(const std::string& input)
{
	std::string folded;
	folded.reserve(input.size());

	uint32_t state = UTF8_ACCEPT;
	uint32_t codePoint = 0;
	for (const char character: input)
	{
		utf8_decode(&state, &codePoint, static_cast<uint32_t>(static_cast<unsigned char>(character)));
		if (state == UTF8_ACCEPT)
		{
			const char* ascii = nullptr;
			if (const auto asciiLength = anyascii(codePoint, &ascii); asciiLength > 0)
			{
				folded.append(ascii, asciiLength);
			}
		}
		else if (state == UTF8_REJECT)
		{
			// Malformed UTF-8, drop the offending byte and try to resync on the next one.
			state = UTF8_ACCEPT;
		}
	}

	return folded;
}

} // namespace commonItems
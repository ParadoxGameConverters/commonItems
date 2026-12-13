#include "Log.h"
#include "OSCompatibilityLayer.h"
#include <ctime>
#include <fstream>
#include <iostream>
#include <map>



namespace
{

LogLevel minimumLogLevel = LogLevel::Debug;

// Severity ranking, most severe first. Progress and Notice are special-purpose channels rather than severity levels,
// so they have no rank here and are never filtered out.
int severityRank(const LogLevel level)
{
	switch (level)
	{
		case LogLevel::Error:
			return 0;
		case LogLevel::Warning:
			return 1;
		case LogLevel::Info:
			return 2;
		case LogLevel::Debug:
			return 3;
		default:
			return -1;
	}
}

bool isSuppressed(const LogLevel level)
{
	const int rank = severityRank(level);
	const int minimumRank = severityRank(minimumLogLevel);
	if (rank < 0 || minimumRank < 0)
	{
		return false;
	}
	return rank > minimumRank;
}

} // namespace


void Log::setLogLevel(const LogLevel minimumLevel)
{
	minimumLogLevel = minimumLevel;
}


Log::Log(LogLevel level): logLevel(level)
{
	static bool log_file_created = false;
	if (!log_file_created)
	{
		std::ofstream logFile("log.txt", std::ofstream::trunc);
		log_file_created = true;
		logFile.close();
	}
}


Log::~Log()
{
	if (isSuppressed(logLevel))
	{
		return;
	}

	logMessageStream << std::endl;
	const auto logMessage = logMessageStream.str();
	WriteToConsole(logLevel, logMessage); // write to the console for the sake of tests and Frontend
	WriteToFile(logLevel, logMessage);
}


static const std::map<LogLevel, std::string> logLevelStrings = {{LogLevel::Error, "   [ERROR] "},
	 {LogLevel::Warning, " [WARNING] "},
	 {LogLevel::Info, "    [INFO] "},
	 {LogLevel::Debug, "   [DEBUG]     "},
	 {LogLevel::Progress, "[PROGRESS] "},
	 {LogLevel::Notice, "  [NOTICE] "}};

void Log::WriteToFile(LogLevel level, const std::string& logMessage)
{
	std::ofstream logFile("log.txt", std::ofstream::app);
	WriteTheTime(logFile);
	logFile << logLevelStrings.find(level)->second;
	logFile << logMessage;
}

void Log::WriteToConsole(LogLevel level, const std::string& logMessage)
{
	WriteTheTime(std::cout);
	std::cout << logLevelStrings.find(level)->second;
	std::cout << logMessage;
}

void Log::WriteTheTime(std::ostream& logFile)
{
	time_t rawTime;
	time(&rawTime);

	tm timeInfo{};
#if (defined(WIN32) || defined(_WIN32) || defined(__WIN32__))
	localtime_s(&timeInfo, &rawTime);
#else
	localtime_r(&rawTime, &timeInfo); // POSIX
#endif


	if (char timeBuffer[64]; strftime(timeBuffer, sizeof timeBuffer, "%Y-%m-%d %H:%M:%S ", &timeInfo) != 0)
	{
		logFile << timeBuffer;
	}
}

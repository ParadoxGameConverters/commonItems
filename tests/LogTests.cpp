#include "../Log.h"
#include <gmock/gmock-matchers.h>
#include <gtest/gtest.h>
#include <sstream>


TEST(Log_Tests, ErrorMessagesLogged)
{
	const std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	Log(LogLevel::Error) << "Error message";

	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([ERROR] Error message)"));
}


TEST(Log_Tests, WarningMessagesLogged)
{
	const std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	Log(LogLevel::Warning) << "Warning message";

	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Warning message)"));
}


TEST(Log_Tests, InfoMessagesLogged)
{
	const std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	Log(LogLevel::Info) << "Info message";

	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([INFO] Info message)"));
}


TEST(Log_Tests, DebugMessagesLogged)
{
	const std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	Log(LogLevel::Debug) << "Debug message";

	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Debug message)"));
}

TEST(Log_Tests, ProgressMessagesLogged)
{
	const std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	Log(LogLevel::Progress) << "Progress message";

	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([PROGRESS] Progress message)"));
}

TEST(Log_Tests, NoticeMessagesLogged)
{
	const std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	Log(LogLevel::Notice) << "Notice message";

	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([NOTICE] Notice message)"));
}


class LogFilter_Tests: public testing::Test
{
  protected:
	void TearDown() override
	{
		Log::setLogLevel(LogLevel::Debug); // restore the default so other tests are unaffected
	}
};


TEST_F(LogFilter_Tests, DebugMessagesSuppressedWhenMinimumIsInfo)
{
	Log::setLogLevel(LogLevel::Info);

	const std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	Log(LogLevel::Debug) << "Debug message";

	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("Debug message")));
}


TEST_F(LogFilter_Tests, InfoAndAboveLoggedWhenMinimumIsInfo)
{
	Log::setLogLevel(LogLevel::Info);

	const std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	Log(LogLevel::Info) << "Info message";
	Log(LogLevel::Warning) << "Warning message";
	Log(LogLevel::Error) << "Error message";

	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([INFO] Info message)"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Warning message)"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([ERROR] Error message)"));
}


TEST_F(LogFilter_Tests, InfoMessagesSuppressedWhenMinimumIsWarning)
{
	Log::setLogLevel(LogLevel::Warning);

	const std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	Log(LogLevel::Info) << "Info message";

	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("Info message")));
}


TEST_F(LogFilter_Tests, ProgressAndNoticeBypassMinimumLevel)
{
	Log::setLogLevel(LogLevel::Error);

	const std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	Log(LogLevel::Progress) << "Progress message";
	Log(LogLevel::Notice) << "Notice message";

	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([PROGRESS] Progress message)"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([NOTICE] Notice message)"));
}


TEST_F(LogFilter_Tests, DebugMessagesLoggedAfterResettingLevel)
{
	Log::setLogLevel(LogLevel::Info);
	Log::setLogLevel(LogLevel::Debug);

	const std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	Log(LogLevel::Debug) << "Debug message";

	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Debug message)"));
}

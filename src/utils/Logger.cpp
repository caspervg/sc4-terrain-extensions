#include "Logger.h"

#include <Windows.h>

#include <filesystem>
#include <cstdlib>

#include "spdlog/sinks/msvc_sink.h"

std::shared_ptr<spdlog::logger> Logger::s_logger = nullptr;
bool Logger::s_initialized = false;
std::string Logger::s_logName = "UnknownDllMod";

namespace {
// The player can move Documents, for example to OneDrive. This runs in DllMain, where the shell
// functions for this are not safe, so it reads the registry.
std::filesystem::path GetLogDirectory()
{
    char documents[MAX_PATH]{};
    DWORD size = sizeof(documents);
    if (RegGetValueA(HKEY_CURRENT_USER,
                     "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\User Shell Folders",
                     "Personal", RRF_RT_REG_SZ, nullptr, documents, &size) == ERROR_SUCCESS && documents[0] != '\0')
    {
        return std::filesystem::path(documents) / "SimCity 4";
    }

    const char* userProfile = std::getenv("USERPROFILE");
    return userProfile ? std::filesystem::path(userProfile) / "Documents" / "SimCity 4" : std::filesystem::path();
}
}

std::shared_ptr<spdlog::logger> Logger::Get()
{
    if (!s_initialized)
    {
        Initialize();
    }
    return s_logger;
}

void Logger::Initialize(const std::string &logName)
{
    if (s_initialized && s_logger)
    {
        return;
    }

    s_logName = logName;

    try
    {
        // Create multiple sinks: console (MSVC debug output) and file
        std::vector<spdlog::sink_ptr> sinks;
        sinks.push_back(std::make_shared<spdlog::sinks::msvc_sink_mt>());
        
        // Add file sink - write to user's Documents folder where SC4 can find it
        const std::filesystem::path logDir = GetLogDirectory();
        if (!logDir.empty())
        {
            std::filesystem::create_directories(logDir);
            
            std::string logPath = (logDir / (s_logName + ".log")).string();
            sinks.push_back(std::make_shared<spdlog::sinks::basic_file_sink_mt>(logPath, true));
        }
        
        s_logger = std::make_shared<spdlog::logger>(s_logName, sinks.begin(), sinks.end());
        s_logger->set_level(spdlog::level::debug);
        s_logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%n] [%l] %v");
        s_logger->flush_on(spdlog::level::debug); // Flush on every log message
        
        s_initialized = true;
        
        s_logger->info("{} logger initialized", s_logName);
        if (!logDir.empty())
        {
            std::string logPath = (logDir / (s_logName + ".log")).string();
            s_logger->info("Logging to file: {}", logPath);
        }
    }
    catch (const std::exception& e)
    {
        // Fallback to console-only logging if file creation fails
        auto consoleSink = std::make_shared<spdlog::sinks::msvc_sink_mt>();
        s_logger = std::make_shared<spdlog::logger>(s_logName, consoleSink);
        s_logger->set_level(spdlog::level::debug);
        s_logger->error("Failed to initialize file logging: {}", e.what());
        s_initialized = true;
    }
}

void Logger::Shutdown()
{
    if (s_logger)
    {
        s_logger->info("{} logger shutting down", s_logName);
        s_logger->flush();
        s_logger.reset();
    }
    s_initialized = false;
}
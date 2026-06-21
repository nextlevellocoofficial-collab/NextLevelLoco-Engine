// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "types.hpp"
#include <cstdio>
#include <cstdarg>
#include <mutex>

enum class LogLevel : u8 {
    LEVEL_DEBUG,
    LEVEL_INFO,
    LEVEL_WARN,
    LEVEL_ERROR,
    LEVEL_FATAL
};

class Logger {
public:
    static Logger& instance();

    void set_level(LogLevel level);
    void set_file(const char* filepath);
    void log(LogLevel level, const char* file, u32 line, const char* fmt, ...);
    void shutdown();

private:
    Logger() = default;
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    LogLevel level_{LogLevel::LEVEL_DEBUG};
    FILE* file_{nullptr};
    std::mutex mutex_;
};

#define LOG_DEBUG(...)   Logger::instance().log(LogLevel::LEVEL_DEBUG, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_INFO(...)    Logger::instance().log(LogLevel::LEVEL_INFO,  __FILE__, __LINE__, __VA_ARGS__)
#define LOG_WARN(...)    Logger::instance().log(LogLevel::LEVEL_WARN,  __FILE__, __LINE__, __VA_ARGS__)
#define LOG_ERROR(...)   Logger::instance().log(LogLevel::LEVEL_ERROR, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_FATAL(...)   Logger::instance().log(LogLevel::LEVEL_FATAL, __FILE__, __LINE__, __VA_ARGS__)

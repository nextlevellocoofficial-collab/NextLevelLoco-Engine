// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "logger.hpp"
#include <ctime>
#include <cstring>

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

Logger::~Logger() {
    shutdown();
}

void Logger::set_level(LogLevel level) {
    level_ = level;
}

void Logger::set_file(const char* filepath) {
    std::lock_guard lock(mutex_);
    if (file_) fclose(file_);
    fopen_s(&file_, filepath, "a");
}

void Logger::log(LogLevel level, const char* file, u32 line, const char* fmt, ...) {
    if (level < level_) return;

    static const char* level_names[] = {"DEBUG", "INFO", "WARN", "ERROR", "FATAL"};
    u8 level_idx = (u8)level;
    if (level_idx > 4) level_idx = 4;

    time_t now;
    time(&now);
    struct tm local;
    localtime_s(&local, &now);

    char time_buf[32];
    strftime(time_buf, sizeof(time_buf), "%H:%M:%S", &local);

    va_list args;
    va_start(args, fmt);

    std::lock_guard lock(mutex_);

    printf("[%s] [%s] %s:%u: ", time_buf, level_names[(u8)level], file, line);
    vprintf(fmt, args);
    printf("\n");

    if (file_) {
        fprintf(file_, "[%s] [%s] %s:%u: ", time_buf, level_names[(u8)level], file, line);
        vfprintf(file_, fmt, args);
        fprintf(file_, "\n");
        fflush(file_);
    }

    va_end(args);

    if (level == LogLevel::LEVEL_FATAL) {
        fflush(stdout);
        __debugbreak();
    }
}

void Logger::shutdown() {
    std::lock_guard lock(mutex_);
    if (file_) {
        fclose(file_);
        file_ = nullptr;
    }
}

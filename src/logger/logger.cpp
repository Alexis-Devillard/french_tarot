#include "logger.h"

#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

void initLogger(bool toFile, const std::string &path)
{
    std::shared_ptr<spdlog::logger> logger;

    if (toFile) {
        logger = spdlog::basic_logger_mt("tarot_app", path, true);
    } else {
        logger = spdlog::stdout_color_mt("tarot_app");
    }

    // info by default, replace by debug if needed
    logger->set_level(spdlog::level::info);
    spdlog::set_default_logger(logger);
}
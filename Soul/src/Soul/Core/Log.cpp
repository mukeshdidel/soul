#include "Soulpch.h"
#include "Log.h"

#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>

namespace Soul
{
    Ref<spdlog::logger> Log::s_CoreLogger;
    Ref<spdlog::logger> Log::s_ClientLogger;

    void Log::Init()
    {
        if (s_CoreLogger)
            return;

        std::filesystem::create_directories("logs");

        auto consoleSink =
            CreateRef<spdlog::sinks::stdout_color_sink_mt>();

        auto fileSink =
           CreateRef<spdlog::sinks::basic_file_sink_mt>(
                "logs/Soul.log",
                false
            );

        std::vector<spdlog::sink_ptr> logSinks =
        {
            consoleSink,
            fileSink
        };

        s_CoreLogger = CreateRef<spdlog::logger>(
            "SOUL",
            logSinks.begin(),
            logSinks.end()
        );

        s_ClientLogger = CreateRef<spdlog::logger>(
            "APP",
            logSinks.begin(),
            logSinks.end()
        );

        s_CoreLogger->set_pattern("%^[%T] %n: %v%$");
        s_ClientLogger->set_pattern("%^[%T] %n: %v%$");

        s_CoreLogger->set_level(spdlog::level::trace);
        s_ClientLogger->set_level(spdlog::level::trace);

        s_CoreLogger->flush_on(spdlog::level::err);
        s_ClientLogger->flush_on(spdlog::level::err);

        spdlog::register_logger(s_CoreLogger);
        spdlog::register_logger(s_ClientLogger);
    }

    void Log::Shutdown()
    {
        s_CoreLogger.reset();
        s_ClientLogger.reset();

        spdlog::shutdown();
    }

    Ref<spdlog::logger>& Log::GetCoreLogger()
    {
        return s_CoreLogger;
    }

    Ref<spdlog::logger>& Log::GetClientLogger()
    {
        return s_ClientLogger;
    }
}
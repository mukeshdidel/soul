#pragma once

#include <spdlog/spdlog.h>
#include <Soul/Core/Base.h>


namespace Soul {
	class Log {
	public:
		static void Init();
		static void Shutdown();

		static Ref<spdlog::logger>& GetCoreLogger();
		static Ref<spdlog::logger>& GetClientLogger();

	private:
		static Ref<spdlog::logger> s_CoreLogger;
		static Ref<spdlog::logger> s_ClientLogger;
	};
}



#define SOUL_CORE_TRACE(...)    ::Soul::Log::GetCoreLogger()->trace(__VA_ARGS__)
#define SOUL_CORE_INFO(...)     ::Soul::Log::GetCoreLogger()->info(__VA_ARGS__)
#define SOUL_CORE_WARN(...)     ::Soul::Log::GetCoreLogger()->warn(__VA_ARGS__)
#define SOUL_CORE_ERROR(...)    ::Soul::Log::GetCoreLogger()->error(__VA_ARGS__)
#define SOUL_CORE_CRITICAL(...) ::Soul::Log::GetCoreLogger()->critical(__VA_ARGS__)


#define SOUL_TRACE(...)         ::Soul::Log::GetClientLogger()->trace(__VA_ARGS__)
#define SOUL_INFO(...)          ::Soul::Log::GetClientLogger()->info(__VA_ARGS__)
#define SOUL_WARN(...)          ::Soul::Log::GetClientLogger()->warn(__VA_ARGS__)
#define SOUL_ERROR(...)         ::Soul::Log::GetClientLogger()->error(__VA_ARGS__)
#define SOUL_CRITICAL(...)      ::Soul::Log::GetClientLogger()->critical(__VA_ARGS__)
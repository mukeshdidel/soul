#pragma once
#include <Soul.h>
#include <Soulpch.h>


#ifdef SL_PLATFORM_WINDOWS

extern Soul::Application* Soul::CreateApplication(const std::vector<std::string>& args);

int main(int argc, char** argv)
{
	auto app = Soul::CreateApplication(std::vector<std::string>(argv, argv + argc));
	app->Run();
	delete app;
}
#endif

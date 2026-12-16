
workspace "Soul"
    architecture "x64"
    startproject "Sandbox"
    cppdialect "C++20"

    configurations
    {
        "Debug",
        "Release",
        "Dist"
    }

outdir = "%{cfg.buildcfg}-%{cfg.system}-%{cfg.architecture}"

IncludeDir = {}

-- IncludeDir["GLFW"]        = "Soul/vendor/GLFW/include"
-- IncludeDir["Glad"]        = "Soul/vendor/Glad/include"
-- IncludeDir["entt"]        = "Soul/vendor/entt/include"
-- IncludeDir["glm"]         = "Soul/vendor/glm"
-- IncludeDir["stb_image"]   = "Soul/vendor/stb_image/include"
-- IncludeDir["Assimp"]      = "Soul/vendor/assimp/include"
-- IncludeDir["AssimpBuild"] = "Soul/vendor/assimp/build-static-vs2026/include"
-- IncludeDir["ImGui"]       = "Soul/vendor/imgui"
IncludeDir["spdlog"]       = "ThirdParty/spdlog/include"
IncludeDir["json"]        = "ThirdParty/json/"

LibraryDir = {}

-- LibraryDir["AssimpDebug"] = "Soul/vendor/assimp/build-static-vs2026/lib/Debug"
-- LibraryDir["AssimpRelease"] = "Soul/vendor/assimp/build-static-vs2026/lib/Release"
-- LibraryDir["ZlibDebug"] = "Soul/vendor/assimp/build-static-vs2026/contrib/zlib/Debug"
-- LibraryDir["ZlibRelease"] = "Soul/vendor/assimp/build-static-vs2026/contrib/zlib/Release"

-- include "Soul/vendor/GLFW"
-- include "Soul/vendor/Glad"
-- include "Soul/vendor/imgui"


project "Soul"
    location "Soul"
    kind "StaticLib"
    staticruntime "on"
    language "C++"

    targetdir ("bin/" .. outdir .. "/%{prj.name}")
    objdir ("bin-int/" .. outdir .. "/%{prj.name}")

    pchheader "Soulpch.h"
    pchsource "Soul/src/Soulpch.cpp"

    files
    {
        "%{prj.name}/src/**.h",
        "%{prj.name}/src/**.cpp",

        

        -- "%{prj.name}/vendor/entt/include/**.hpp",
        -- "%{prj.name}/vendor/glm/glm/**.hpp",

        -- "%{prj.name}/vendor/stb_image/include/stb_image.h",
        -- "%{prj.name}/vendor/stb_image/include/stb_image.cpp"
    }

    includedirs
    {
        "%{prj.name}/src",
        -- "%{IncludeDir.GLFW}",
        -- "%{IncludeDir.Glad}",
        -- "%{IncludeDir.entt}",
        -- "%{IncludeDir.glm}",
        -- "%{IncludeDir.stb_image}",
        -- "%{IncludeDir.Assimp}",
        -- "%{IncludeDir.AssimpBuild}",
        "%{IncludeDir.spdlog}",
        "%{IncludeDir.json}"
    }

    libdirs
    {
        "spdlog"
    }

    links
    {
        -- "GLFW",
        -- "Glad"
    }

    filter "system:windows"
        systemversion "latest"

        defines
        {
            "SL_PLATFORM_WINDOWS",
            "GLFW_INCLUDE_NONE"
        }

        buildoptions
        {
            "/utf-8"
        }

    filter "configurations:Debug"
        defines { "SOUL_ENABLE_ASSERTS" }
        runtime "Debug"
        staticruntime "on"
        symbols "on"

    filter "configurations:Release"
        runtime "Release"
        staticruntime "on"
        optimize "on"

    filter "configurations:Dist"
        runtime "Release"
        staticruntime "on"
        optimize "on"

    filter {}

		
-- project "Sandbox"
-- 	location "Sandbox"
-- 	kind "ConsoleApp"
-- 	staticruntime "on"
-- 	language "C++"
-- 	cppdialect "C++20"



-- 	targetdir ("bin/" .. outdir .. "/%{prj.name}")
-- 	objdir ("bin-int/" .. outdir .. "/%{prj.name}")
	
-- 	files
-- 	{
-- 		"%{prj.name}/src/**.h",
-- 		"%{prj.name}/src/**.cpp",
-- 	}
-- 	includedirs
-- 	{
-- 		"Soul/src",
-- 		"Soul/vendor",
-- 		"%{IncludeDir.glm}",
-- 		"%{IncludeDir.entt}",
--         "%{IncludeDir.Assimp}",
--         "%{IncludeDir.AssimpBuild}"
-- 	}

-- 	links
-- 	{
-- 		"Soul"
-- 	}

-- 	filter "system:windows"
-- 		cppdialect "C++20"

-- 		systemversion "latest"

-- 		defines
-- 		{
-- 			"SL_PLATFORM_WINDOWS"
-- 		}
		
-- 		buildoptions 
-- 		{ 
-- 			"/utf-8" 
-- 		}
--     filter "configurations:Debug"
--         runtime "Debug"
--         staticruntime "on"
--         symbols "on"

--         libdirs {
--             "%{LibraryDir.AssimpDebug}",
--             "%{LibraryDir.ZlibDebug}"
--         }

--         links {
--             "assimp-vc145-mtd",
--             "zlibstaticd"
--         }

--     filter "configurations:Release"
--         runtime "Release"
--         staticruntime "on"
--         optimize "on"

--         libdirs {
--             "%{LibraryDir.AssimpRelease}",
--             "%{LibraryDir.ZlibRelease}"
--         }

--         links {
--             "assimp-vc145-mt",
--             "zlibstatic"
--         }

--     filter "configurations:Dist"
--         runtime "Release"
--         staticruntime "on"
--         optimize "on"

--         libdirs {
--             "%{LibraryDir.AssimpRelease}",
--             "%{LibraryDir.ZlibRelease}"
--         }

--         links {
--             "assimp-vc145-mt",
--             "zlibstatic"
--         }

--     filter {}


-- project "Soul-Editor"
--     location "Soul-Editor"
--     kind "ConsoleApp"
--     staticruntime "on"
--     language "C++"
--     cppdialect "C++20"

--     targetdir ("bin/" .. outdir .. "/%{prj.name}")
--     objdir ("bin-int/" .. outdir .. "/%{prj.name}")

--     files
--     {
--         "%{prj.name}/src/**.h",
--         "%{prj.name}/src/**.cpp"
--     }

--     includedirs
--     {
--         "Soul/src",
--         "Soul/vendor",
--         "%{IncludeDir.GLFW}",
--         "%{IncludeDir.Glad}",
--         "%{IncludeDir.ImGui}",
--         "%{IncludeDir.glm}",
--         "%{IncludeDir.entt}",
--         "%{IncludeDir.Assimp}",
--         "%{IncludeDir.AssimpBuild}"
--     }

--     links
--     {
--         "Soul",
--         "ImGui",
--         "GLFW",
--         "Glad",
--         "opengl32.lib"
--     }

    
--     filter "system:windows"
--         systemversion "latest"

--         defines
--         {
--             "SL_PLATFORM_WINDOWS",
--             "GLFW_INCLUDE_NONE"
--         }

--         buildoptions
--         {
--             "/utf-8"
--         }

--     filter "configurations:Debug"
--         runtime "Debug"
--         staticruntime "on"
--         symbols "on"

--         libdirs
--         {
--             "%{LibraryDir.AssimpDebug}",
--             "%{LibraryDir.ZlibDebug}"
--         }

--         links
--         {
--             "assimp-vc145-mtd",
--             "zlibstaticd"
--         }

--     filter "configurations:Release"
--         runtime "Release"
--         staticruntime "on"
--         optimize "on"

--         libdirs
--         {
--             "%{LibraryDir.AssimpRelease}",
--             "%{LibraryDir.ZlibRelease}"
--         }

--         links
--         {
--             "assimp-vc145-mt",
--             "zlibstatic"
--         }

--     filter "configurations:Dist"
--         runtime "Release"
--         staticruntime "on"
--         optimize "on"

--         libdirs
--         {
--             "%{LibraryDir.AssimpRelease}",
--             "%{LibraryDir.ZlibRelease}"
--         }

--         links
--         {
--             "assimp-vc145-mt",
--             "zlibstatic"
--         }

--     filter {}
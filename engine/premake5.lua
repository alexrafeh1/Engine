conan = {}
configs = {
    { name = "Debug",          conan_conf = "debug_x86_64" },
    { name = "Release",        conan_conf = "release_x86_64" },
    { name = "RelWithDebInfo", conan_conf = "relwithdebinfo_x86_64" },
}

for _, cfg in ipairs(configs) do
    include("build/deps/" .. cfg.name .. "/build/generators/conandeps.premake5.lua")
end

function conan_config_exec()
    for _, cfg in ipairs(configs) do
        filter("configurations:" .. cfg.name)
            conan_setup(cfg.conan_conf)
        filter {}
    end
end

function conan_config_lib()
    for _, cfg in ipairs(configs) do
        filter("configurations:" .. cfg.name)
            conan_setup_build(cfg.conan_conf)
        filter {}
    end
end



        workspace "Motor"
            configurations { "Debug","Release","RelWithDebInfo" }

            architecture "x64"
            location "build"
            cppdialect "c++20"
            startproject "Window"
            
            filter "configurations:Debug"
                defines { "DEBUG" }
                symbols "On"
                runtime "Debug"

            filter "configurations:Release"
                defines { "NDEBUG" }
                optimize "On"
                runtime "Release"

            filter "configurations:RelWithDebInfo"
                defines { "NDEBUG" }
                optimize "On"
                runtime "Release"
                symbols "On"

            filter {}


        project "Motor"
            kind "StaticLib"
            targetdir "build/%{cfg.buildcfg}"
            includedirs {"include","deps","deps/imgui","deps/imgui/backends","deps/glm","deps/Perlin","data"}

            conan_config_lib()


            files {
                "premake.lua",

                "src/**.h",
                "src/**.hpp",
                "src/**.cpp",
                "include/**.h",
                "include/**.hpp",
                "data/**.*",
                "deps/imgui/**.h",
                "deps/imgui/**.cpp",
                "deps/Perlin/**.h",
                "deps/Perlin/**.cpp",
            }

    project "window"
            kind "ConsoleApp"
            language "c++"
            targetdir "build/%{prj.name}/%{cfg.buildcfg}" 
            includedirs "include"
            links "Motor"
            conan_config_exec()
            files "example/window.cpp"

    -- Standalone demo: original Motor library and the same Conan configuration.
    project "reactor"
            kind "ConsoleApp"
            language "c++"
            targetdir "build/%{prj.name}/%{cfg.buildcfg}"
            debugdir "."
            includedirs { "include", "deps", "deps/imgui", "deps/imgui/backends" }
            links "Motor"
            conan_config_exec()
            files { "example/reactor.cpp", "example/reactor_rules.h" }

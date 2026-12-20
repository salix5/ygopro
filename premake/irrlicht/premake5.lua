project "irrlicht"
    kind "StaticLib"
    cppdialect "C++17"

    includedirs { "include" }

    exceptionhandling "Off"
    rtti "Off"
    dofile("defines.lua")

    files {
        "include/*.h",
        "source/Irrlicht/*.cpp",
    }

    filter "not action:vs*"
        cppdialect "gnu++17"
        warnings "Extra"
        disablewarnings { "unused-parameter" }

    -- Irrlicht relies on the MSVC-specific _DEBUG macro to detect Debug builds.
    filter "configurations:Debug"
        defines "_DEBUG"

    filter { "system:macosx" }
        defines { "GL_SILENCE_DEPRECATION" }
        files {
            "source/Irrlicht/*.mm",
        }
        buildoptions { "-Wno-deprecated-declarations" }

    filter { "system:macosx", "files:source/Irrlicht/Irrlicht.cpp or source/Irrlicht/COSOperator.cpp" }
        compileas "Objective-C++" 

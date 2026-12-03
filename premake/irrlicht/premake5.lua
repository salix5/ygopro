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

    filter { "system:windows" }
        if USE_DXSDK then
            includedirs { "$(DXSDK_DIR)Include" }
            defines { "IRR_COMPILE_WITH_DX9_DEV_PACK" }
        else
            defines { "NO_IRR_COMPILE_WITH_DIRECT3D_9_" }
        end

    filter { "system:macosx" }
        defines { "GL_SILENCE_DEPRECATION" }
        files {
            "source/Irrlicht/*.mm",
        }
        buildoptions { "-Wno-deprecated-declarations" }

    filter { "system:macosx", "files:source/Irrlicht/Irrlicht.cpp or source/Irrlicht/COSOperator.cpp" }
        compileas "Objective-C++" 

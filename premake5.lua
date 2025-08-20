newoption {
    trigger = "build-engine",
    description = "Builds the engine instead of using a prebuilt one"
}
conan = {}
configs = {'Debug','Release','RelWithDebInfo'}
    for i = 1,3 do

    include("build/deps/"..configs[i].."/conanbuildinfo.premake.lua")
    conan[configs[i]] = {}
    local cfg = conan[configs[i]]
    cfg["build_type"] = conan_build_type
    cfg["arch"] = conan_arch
    cfg["includedirs"] = conan_includedirs
    cfg["libdirs"] = conan_libdirs
    cfg["bindirs"] = conan_bindirs
    cfg["libs"] = conan_libs
    cfg["system_libs"] = conan_system_libs
    cfg["defines"] = conan_defines
    cfg["cxxflags"] = conan_cxxflags
    cfg["cflags"] = conan_cflags
    cfg["sharedlinkflags"] = conan_sharedlinkflags
    cfg["exelinkflags"] = conan_exelinkflags
    cfg["frameworks"] = conan_frameworks

    end

function conan_config_exec()

configs = {'Debug','Release','RelWithDebInfo'}
    for i = 1,3 do

    local cfg = conan[configs[i]]
    filter("configurations:"..configs[i])

    linkoptions { cfg["exelinkflags"] }
    includedirs{ cfg["includedirs"] }
    libdirs{ cfg["libdirs"] }
    links{ cfg["libs"] }
    links{ cfg["system_libs"] }
    links{ cfg["frameworks"] }
    links{ cfg["assimp"] }
    
    defines{ cfg["defines"] }
    if not _OPTIONS["build-engine"] then 
        libdirs { "deps/Luqui/" .. configs[i] }
    end
    filter{}

    end

end

function conan_config_lib()

configs = {'Debug','Release','RelWithDebInfo'}
    for i = 1,3 do

    local cfg = conan[configs[i]]
    filter("configurations:"..configs[i])

    linkoptions { cfg["sharedlinkflags"] }
    includedirs{ cfg["includedirs"] }
    defines{ cfg["defines"] }

    filter{}

    end

end

-- Variables para la detecci�n de Python
python_include_path = ""
python_lib_path = ""
python_lib_name = ""

-- Funci�n para detectar Python de forma espec�fica
function enable_python()
    print("Buscando Python en Program Files...")
    
    -- Mira directamente en las rutas exactas donde parece estar instalado
    local possible_paths = {
        "C:/Program Files/Python313",
        "C:/Program Files/Python312",
        "C:/Program Files/Python311",
        "C:/Program Files/Python310"
    }
    
    for _, path in ipairs(possible_paths) do
        print("Comprobando: " .. path)
        if os.isdir(path) then
            local include_path = path .. "/include"
            local lib_path = path .. "/libs"
            
            -- Extraer n�mero de versi�n del path
            local version = path:match("Python(%d+)")
            
            -- Verificar que los directorios necesarios existen
            if os.isdir(include_path) and os.isdir(lib_path) then
                python_include_path = include_path
                python_lib_path = lib_path
                python_lib_name = "python" .. version
                
                print("Python encontrado en: " .. path)
                print("Include path: " .. python_include_path)
                print("Lib path: " .. python_lib_path)
                print("Lib name: " .. python_lib_name)
                return true
            else
                print("Carpeta Python encontrada en " .. path .. " pero faltan include o libs")
                -- Si encontramos la carpeta pero faltan subdirectorios, imprime m�s informaci�n
                print("   include existe: " .. tostring(os.isdir(include_path)))
                print("   libs existe: " .. tostring(os.isdir(lib_path)))
            end
        end
    end
    
    print("No se pudo encontrar Python en las rutas esperadas")
    return false
end

-- Funci�n para configurar Python en un proyecto
function configure_python_support()
    local python_support = enable_python()
    
    if python_support then
        print("Configurando proyecto con soporte para Python:")
        print("  Include: " .. python_include_path)
        print("  Libs: " .. python_lib_path)
        print("  Lib name: " .. python_lib_name)
        
        includedirs { python_include_path }
        libdirs { python_lib_path }
        links { python_lib_name }
        defines { "HAS_PYTHON_SUPPORT" }
        
        print("Soporte de Python activado correctamente")
    else
        defines { "NO_PYTHON_SUPPORT" }
        print("Soporte de Python desactivado - Python no detectado")
    end
end
workspace "LUQUI"

configurations { "Debug", "Release", "RelWithDebInfo" }
architecture "x64"
location "build"
cppdialect "c++17"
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

if _OPTIONS["build-engine"] then 
        if os.isfile("build_engine.lua") then 
            include("build_engine.lua")
        end
    end

project "LUQUI"

    kind "StaticLib"
    targetdir "build/%{cfg.buildcfg}"
    includedirs { "include", "deps/assimp/include", "deps/glew/include",  "deps/glm", "deps/stb", "data", "deps/imgui"} 
    libdirs { "deps/assimp/lib", "deps/glew/lib"}
    -- UseLibs {"glload", "freeglut"}
    conan_config_lib()
    files {
        "premake5.lua",
        "src/build/conanfile.txt",
        "src/build/conan.lua",
        -- "src/stdafx.cpp", "src/stdafx.hpp",
        "src/WindowSystem.cpp", "include/WindowSystem.hpp",
        "src/Window.cpp", "include/Window.hpp",
        "src/Figure.cpp", "include/Figure.hpp",
        "src/Input.cpp", "include/Input.hpp",
        "src/Shader.cpp", "include/Shader.hpp",
        "src/Program.cpp", "include/Program.hpp",
        "src/ModelLoader/Model.cpp", "include/ModelLoader/Model.hpp",
        "src/ModelLoader/Mesh.cpp", "include/ModelLoader/Mesh.hpp",
        "include/common.hpp", "src/stb_image.cpp",
         "src/DeferredRenderer.cpp", "include/DeferredRenderer.hpp",
         "src/SkyBox.cpp","include/SkyBox.hpp",
        "src/JobSystem.cpp", "include/JobSystem.hpp",
        "src/Scripting.cpp", "include/Scripting.hpp",
        "src/Scripting/PythonScript.cpp", "include/Scripting/PythonScript.hpp",
        "src/Scripting/PythonEngineModule.cpp", "include/Scripting/PythonEngineModule.hpp",
        "src/Imgui.cpp", "include/Imgui.hpp",
        "src/ECS/Component.cpp", "include/ECS/Component.hpp",
        "src/ECS/System.cpp", "include/ECS/System.hpp",
        "src/ECS/ECSManager.cpp", "include/ECS/ECSManager.hpp",
        
        "deps/imgui/imgui.h",  "deps/imgui/imgui.cpp",
        "deps/imgui/imgui_impl_opengl3.h", "deps/imgui/imgui_impl_opengl3.cpp",
        "deps/imgui/imgui_impl_glfw.h", "deps/imgui/imgui_impl_glfw.cpp",
        "deps/imgui/imgui_tables.cpp", "deps/imgui/imgui_draw.cpp", "deps/imgui/imgui_widgets.cpp",
        "deps/imgui/imgui_stdlib.h", "deps/imgui/imgui_stdlib.cpp",
    }

    -- A�adir soporte para Python
    configure_python_support()


project "01_Window"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/01_Window/main.cpp"
    configure_python_support()

project "02_Triangle"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/02_Triangle/main.cpp"
    configure_python_support()

project "03_Triangle_With_Input"

kind "ConsoleApp"
language "C++"
targetdir "build/%{prj.name}/%{cfg.buildcfg}"
includedirs "include"
links "LUQUI"
conan_config_exec("Debug")
conan_config_exec("Release")
conan_config_exec("RelWithDebInfo")
debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
files "examples/03_Triangle_With_Input/main.cpp"
configure_python_support()

project "04_OBJLoader"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/04_OBJLoader/main.cpp"
    configure_python_support()

project "05_JobSystem"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/05_JobSystem/main.cpp"
    configure_python_support()


project "06_ECS"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/06_ECS/main.cpp"
    configure_python_support()

project "07_BasicScripting"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/07_BasicScripting/main.cpp"
    configure_python_support()

project "08_Lights"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/08_Lights/main.cpp"
    configure_python_support()

project "09_Camera"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/09_Camera/main.cpp"
    configure_python_support()

project "10_ImGui"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/10_ImGui/main.cpp"
    configure_python_support()

project "11_Shadows"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/11_ForwardShadow/main.cpp"
    configure_python_support()

project "12_Deferred"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/12_Deferred/main.cpp"
    configure_python_support()

project "14_PythonScripting"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/14_PythonScripting/main.cpp"
    configure_python_support()
    
project "15_SkyBox"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/15_SkyBox/main.cpp"
    configure_python_support()

project "16_SkyBoxForward"

    kind "ConsoleApp"
    language "C++"
    targetdir "build/%{prj.name}/%{cfg.buildcfg}"
    includedirs "include"
    links "LUQUI"
    conan_config_exec("Debug")
    conan_config_exec("Release")
    conan_config_exec("RelWithDebInfo")
    debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
    files "examples/16_SkyBoxForward/main.cpp"
    configure_python_support()

project "17_MegaDemo"

kind "ConsoleApp"
language "C++"
targetdir "build/%{prj.name}/%{cfg.buildcfg}"
links "LUQUI"
includedirs "include"
conan_config_exec("Debug")
conan_config_exec("Release")
conan_config_exec("RelWithDebInfo")
debugargs { _MAIN_SCRIPT_DIR .. "/src/data" }
files "examples/17_MegaDemo/main.cpp"
configure_python_support()
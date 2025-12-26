cmake_minimum_required(VERSION 3.30)
project(Hypersphere)

set(CMAKE_CXX_STANDARD 26)

# Bring in p-ranav/glob via FetchContent (master branch)
include(FetchContent)


add_executable(Hypersphere src/main.cpp
        src/Script/ScriptHost.cpp
        src/Script/Init/CoreBindings.cpp
        src/Script/Init/MathBindings.cpp
        src/Script/Init/RenderingBindings.cpp
        src/Script/Init/AssimpBindings.cpp
        src/Script/Init/UIBindings.cpp
        src/Script/JSHelper.cpp
        src/Application.cpp
        src/FileSystem.cpp
        src/Object.cpp
        src/Log.cpp
        src/Script/Modules.cpp
        src/Script/Tracer.cpp
        src/Script/Api/Application.cpp
        src/Script/Api/Console.cpp
        src/Script/Api/Window.cpp
        src/Script/Api/Render/RenderContext.cpp
        src/Script/Api/Render/SwapChain.cpp
        src/Script/Api/Render/Image.cpp
        src/Script/Api/Render/ImageView.cpp
        src/Script/Api/Render/RenderPass.cpp
        src/Script/Api/Render/Framebuffer.cpp
        src/Script/Api/Render/DescriptorSetLayout.cpp
        src/Script/Api/Render/PipelineLayout.cpp
        src/Script/Api/Render/GraphicsPipeline.cpp
        src/Script/Api/Render/DynamicGraphicsPipeline.cpp
        src/Script/Api/Render/ComputePipeline.cpp
        src/Script/Api/Render/VertexBufferLayout.cpp
        src/Script/Api/Render/Shader.cpp
        src/Script/Api/Render/CommandBuffer.cpp
        src/Script/Api/FileSystem.cpp
        src/Script/Api/Render/Sampler.cpp
        src/Script/Api/Render/ImGUITexture.cpp
        src/Script/Api/Math/Vec3.cpp
        src/Window.cpp
        src/Event.cpp
        src/Render/Context.cpp
        src/Render/SwapChain.cpp
        src/Render/DebugMarkers.cpp
        src/Render/Fence.cpp
        src/Render/Framebuffer.cpp
        src/Render/Image.cpp
        src/Render/ImageView.cpp
        src/Render/Semaphore.cpp
        src/Render/SynchronizationFrame.cpp
        src/Render/Buffer.cpp
        src/Render/Command.cpp
        src/Render/CommandBuffer.cpp
        src/Render/CommandPool.cpp
        src/Render/DescriptorPool.cpp
        src/Render/DescriptorSet.cpp
        src/Render/DescriptorSetLayout.cpp
        src/Render/Sampler.cpp
        src/Render/DynamicGraphicsPipeline.cpp
        src/Render/GraphicsPipeline.cpp
        src/Render/ComputePipeline.cpp
        src/Render/PipelineLayout.cpp
        src/Render/Utils.cpp
        src/Render/RenderPass.cpp
        src/Render/Shader.cpp
        src/Render/VertexBufferLayout.cpp
        src/Time.cpp
        src/AsyncFileSystem.cpp
        src/ThirdParty/StbImage.cpp
        src/Script/Api/Math/Vec4.cpp
        src/Script/Api/Math/Vec2.cpp
        src/Script/Api/Math/Quat.cpp
        src/Script/Api/Math/Mat4.cpp
        src/Script/Api/Math/Mat3.cpp
        src/Script/Api/Render/Buffer.cpp
        src/Script/Api/Render/DescriptorSet.cpp
        src/Script/Api/Assimp/AiScene.cpp
        src/Script/Api/Assimp/AiMesh.cpp
        src/Script/Api/Assimp/AiNode.cpp
        src/Script/Api/Assimp/AiMaterial.cpp
        src/Script/Api/Assimp/AiNode.cpp
        src/Script/Api/Assimp/AiFace.cpp
        src/ThirdParty/TinyExr.cpp
        src/ThirdParty/ImGui.cpp
        src/Script/StackFormatter.cpp
        src/Script/Api/UI/UIContainer.cpp
        src/Script/Api/UI/UIWidget.cpp
        src/Script/Api/UI/UIWindow.cpp
        src/Script/Api/UI/UIText.cpp
        src/Script/Api/UI/Fields/UITextField.cpp
        src/Script/Api/UI/Fields/UIFloatField.cpp
        src/Script/Api/UI/Fields/UIIntField.cpp
        src/Script/Api/UI/UIPropertyItem.cpp
        src/Script/Api/UI/UIPropertyList.cpp
        src/Script/Api/Math/IVec2.cpp
        src/Script/Api/Math/IVec3.cpp
        src/Script/Api/Math/IVec4.cpp
        src/Script/Api/Math/UVec2.cpp
        src/Script/Api/Math/UVec3.cpp
        src/Script/Api/Math/UVec4.cpp
        src/Script/Api/Math/VecUtils.cpp
        src/Render/ImGUITexture.cpp
        src/Script/Api/Render/ImGUITexture.cpp
        src/Script/Api/UI/UITexture.cpp
        src/Script/Api/UI/Fields/UISelectField.cpp
        src/Script/Api/UI/UIButton.cpp
        src/Script/Api/UI/UIToolbar.cpp
        src/Script/Api/UI/UIScrollableContainer.cpp
        src/Script/Api/UI/Fields/UICheckbox.cpp
        src/Script/JSHelper2.cpp
        src/Script/Api/UI/Fields/UIVecFields.cpp
        src/Script/Api/Assimp/AiTexture.cpp
        src/Script/Api/UI/UIID.cpp
        src/Script/Api/UI/UIWindowClass.cpp
        src/Script/Api/UI/UIDockSpace.cpp
        src/Script/SourceMap.cpp
        src/Script/Api/UI/UISection.cpp
        src/Script/Api/UI/UIDropTarget.cpp
        src/Script/Api/UI/UIRow.cpp
        src/Script/Api/UI/UICell.cpp
        src/Script/Api/UI/UITable.cpp
        src/Script/Api/UI/UIBrick.cpp
        src/Script/Api/Crypto.cpp
        src/Script/Api/UI/UIUtils.cpp
        src/Script/Api/UI/UIObjectList.cpp
        src/Script/Api/UI/UIObjectListItem.cpp
        src/Script/Api/UI/UIHorizontalContainer.cpp
        src/Script/Api/UI/UIIcon.cpp
        src/Script/Api/UI/Nodes/UINodeEditor.cpp
        src/Script/Api/UI/Nodes/UINode.cpp
        src/Script/Api/UI/UIDragSource.cpp
        src/Script/Api/UI/Nodes/UIAttribute.cpp
        src/Script/Api/UI/UISameLine.cpp
        src/Script/Api/UI/UIPopup.cpp
        src/Script/Api/UI/UIMenu.cpp
        src/Script/Api/UI/UIMenuItem.cpp
        src/Script/Api/Subprocess.cpp
        src/Script/Api/File.cpp
        src/Script/Api/TextEncoder.cpp
        src/Script/Api/TextDecoder.cpp
        src/Script/Api/UI/UIMenuBar.cpp
        src/Script/Api/Dispatch.cpp
        src/Script/Api/Job.cpp
        src/Script/Api/FileWatcher.cpp
        src/Script/Api/WatchHandle.cpp
        src/FileWatcher.cpp
)


if (HS_DEBUG)
    target_compile_definitions(Hypersphere PUBLIC -DHS_ENABLE_VALIDATION_LAYERS=1 -DHS_DEBUG=1)
endif ()

# Bring in fmtlib/fmt via FetchContent (tag 12.1.0)
# Disable fmt tests/docs when fetched to keep the build lean
set(FMT_TEST OFF CACHE BOOL "Disable fmt tests" FORCE)
set(FMT_DOC OFF CACHE BOOL "Disable fmt docs" FORCE)
set(FMT_HEADER_ONLY OFF CACHE BOOL "Enable header-only mode" FORCE)
set(FMT_USE_LOCALE ON CACHE BOOL "Enable locale support" FORCE)
FetchContent_Declare(
        fmt
        GIT_REPOSITORY https://github.com/fmtlib/fmt.git
        GIT_TAG 12.1.0
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(fmt)

target_link_libraries(Hypersphere PRIVATE fmt::fmt)

FetchContent_Declare(
        glob
        GIT_REPOSITORY https://github.com/p-ranav/glob.git
        GIT_TAG master
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(glob)

target_link_libraries(Hypersphere PRIVATE Glob)

# Add subprocess.h (sheredom/subprocess.h) - master branch
FetchContent_Declare(
        subprocess_h
        GIT_REPOSITORY https://github.com/sheredom/subprocess.h.git
        GIT_TAG master
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(subprocess_h)
# expose the fetched directory so includes like <subprocess.h> work
target_include_directories(Hypersphere PUBLIC ${subprocess_h_SOURCE_DIR})

find_package(Vulkan REQUIRED)

target_include_directories(Hypersphere PUBLIC ${Vulkan_INCLUDE_DIRS})
target_link_libraries(Hypersphere PRIVATE Vulkan::Vulkan)

find_package(glfw3 3.3 REQUIRED)

target_include_directories(Hypersphere PUBLIC ${GLFW3_INCLUDE_DIR})
target_link_libraries(Hypersphere PRIVATE glfw)

find_package(glm REQUIRED)

target_include_directories(Hypersphere PUBLIC ${GLM_INCLUDE_DIRS})
target_link_libraries(Hypersphere PRIVATE ${GLM_LIBRARIES})

FetchContent_Declare(
        VulkanMemoryAllocator
        GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
        GIT_TAG master
)
FetchContent_MakeAvailable(VulkanMemoryAllocator)

target_link_libraries(Hypersphere PRIVATE GPUOpen::VulkanMemoryAllocator)

# Add nativefiledialog-extended (btzy/nativefiledialog-extended) via FetchContent (master branch)
FetchContent_Declare(
        nativefiledialog_extended
        GIT_REPOSITORY https://github.com/btzy/nativefiledialog-extended.git
        GIT_TAG master
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(nativefiledialog_extended)

# The fetched project may define different target names (for example: nfd, nativefiledialog, nativefiledialog-extended).
# Try a few common names and otherwise provide include directories and an INTERFACE target so consumers can link against it.
if (TARGET nativefiledialog-extended)
    target_link_libraries(Hypersphere PRIVATE nativefiledialog-extended)
elseif (TARGET nativefiledialog)
    target_link_libraries(Hypersphere PRIVATE nativefiledialog)
elseif (TARGET nfd)
    target_link_libraries(Hypersphere PRIVATE nfd)
else ()
    # Expose headers from the fetched source so includes like <nfd.h> or <nativefiledialog/nfd.h> work.
    target_include_directories(Hypersphere PUBLIC ${nativefiledialog_extended_SOURCE_DIR}/include)
    # Create a simple INTERFACE target so other code can link against a stable name if needed.
    if (NOT TARGET nfd_ext::nfd)
        add_library(nfd_ext INTERFACE)
        target_include_directories(nfd_ext INTERFACE ${nativefiledialog_extended_SOURCE_DIR}/include)
        add_library(nfd_ext::nfd ALIAS nfd_ext)
    endif ()
    target_link_libraries(Hypersphere PRIVATE nfd_ext::nfd)
endif ()

# Fetch tinyexr (v1.0.12)
FetchContent_Declare(
        tinyexr
        GIT_REPOSITORY https://github.com/syoyo/tinyexr.git
        GIT_TAG v1.0.12
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(tinyexr)

target_include_directories(Hypersphere PUBLIC ${tinyexr_SOURCE_DIR})

## Link tinyexr to the executable (the upstream CMake provides target `tinyexr`)
#target_link_libraries(Hypersphere PRIVATE tinyexr)

# Bring in nothings/stb via FetchContent (master branch)
FetchContent_Declare(
        stb
        GIT_REPOSITORY https://github.com/nothings/stb.git
        GIT_TAG master
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(stb)

# Create an INTERFACE target for stb headers and link it
if (NOT TARGET stb::stb)
    add_library(stb INTERFACE)
    target_include_directories(stb INTERFACE ${stb_SOURCE_DIR})
    add_library(stb::stb ALIAS stb)
endif ()

target_link_libraries(Hypersphere PRIVATE stb::stb)

# Fetch ImGui (ocornut/imgui) - tag v1.92.4-docking
# We make the source available so the project's existing `src/ThirdParty/ImGui.cpp`
# which #includes imgui.cpp / backends/*.cpp can find those files via include path.
FetchContent_Declare(
        imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.92.4-docking
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imgui)

# Expose ImGui source dir so #include <imgui.cpp> and backend includes resolve
target_include_directories(Hypersphere PUBLIC ${imgui_SOURCE_DIR})

# Create a proper imgui target so downstream projects (like imnodes) which
# expect an imgui CMake target (e.g. imgui::imgui) will find and link against it.
# We build a STATIC library from the core imgui sources fetched above and
# provide an alias imgui::imgui that other CMakeLists (imnodes) can reference.
add_library(imgui STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR})
add_library(imgui::imgui ALIAS imgui)

# Tell imnodes which imgui target name to use so it doesn't try to call
# find_package(imgui) itself. Set this before making `imnodes` available.
set(IMNODES_IMGUI_TARGET_NAME imgui::imgui)

# Add imnodes (Nelarius/imnodes v0.5) via FetchContent. This is placed next to ImGui
# so the project's existing ImGui-based sources can find imnodes headers/sources.
FetchContent_Declare(
        imnodes
        GIT_REPOSITORY https://github.com/Nelarius/imnodes.git
        GIT_TAG master
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imnodes)

target_include_directories(Hypersphere PUBLIC "${imnodes_SOURCE_DIR}")

find_package(Assimp REQUIRED)
target_include_directories(Hypersphere PUBLIC ${ASSIMP_INCLUDE_DIRS})
target_link_libraries(Hypersphere PRIVATE ${ASSIMP_LIBRARIES})

# if macos
if (APPLE)
    target_include_directories(Hypersphere PUBLIC /opt/homebrew/include/mozjs-140)
    target_link_directories(Hypersphere PUBLIC /opt/homebrew/lib)
endif ()

target_link_libraries(Hypersphere PRIVATE mozjs-140)

# Bring in nlohmann/json (v3.12.0) via FetchContent
FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.12.0
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(nlohmann_json)
target_link_libraries(Hypersphere PRIVATE nlohmann_json::nlohmann_json)

FetchContent_Declare(
        efsw
        GIT_REPOSITORY https://github.com/SpartanJ/efsw.git
        GIT_TAG master
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(efsw)

# efsw exports a CMake target in typical setups; prefer imported target if present.
# Fall back to including headers if the target name differs in a given revision.
if (TARGET efsw::efsw)
    target_link_libraries(Hypersphere PRIVATE efsw::efsw)
elseif (TARGET efsw)
    target_link_libraries(Hypersphere PRIVATE efsw)
else ()
    target_include_directories(Hypersphere PUBLIC ${efsw_SOURCE_DIR}/include)
endif ()

function(add_shaders TARGET_NAME)
    set(SHADER_SOURCE_FILES ${ARGN}) # the rest of arguments to this function will be assigned as shader source files

    # Validate that source files have been passed
    list(LENGTH SHADER_SOURCE_FILES FILE_COUNT)
    if (FILE_COUNT EQUAL 0)
        message(FATAL_ERROR "Cannot create a shaders target without any source files")
    endif ()

    set(SHADER_COMMANDS)
    set(SHADER_PRODUCTS)

    foreach (SHADER_SOURCE IN LISTS SHADER_SOURCE_FILES)
        cmake_path(ABSOLUTE_PATH SHADER_SOURCE NORMALIZE)
        cmake_path(GET SHADER_SOURCE FILENAME SHADER_NAME)

        # Build command
        list(APPEND SHADER_COMMAND COMMAND)
        list(APPEND SHADER_COMMAND Vulkan::glslc)
        list(APPEND SHADER_COMMAND "${SHADER_SOURCE}")
        list(APPEND SHADER_COMMAND "-o")
        list(APPEND SHADER_COMMAND "${CMAKE_CURRENT_BINARY_DIR}/game/shaders/${SHADER_NAME}.spv")

        # Add product
        list(APPEND SHADER_PRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/game/shaders/${SHADER_NAME}.spv")

    endforeach ()

    add_custom_target(${TARGET_NAME} ALL
            COMMENT "Compiling Shaders [${TARGET_NAME}] ${SHADER_SOURCE_FILES}"
            SOURCES ${SHADER_SOURCE_FILES}
            BYPRODUCTS ${SHADER_PRODUCTS}
            COMMAND ${SHADER_COMMAND}
    )
endfunction()

set(SHADER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/game/src/shaders)
file(GLOB SHADERS ${SHADER_DIR}/*.frag ${SHADER_DIR}/*.vert)
add_shaders(HypersphereShaders ${SHADERS})

add_dependencies(Hypersphere HypersphereShaders)

# Build game (npm run build) when TS files in game/src change
file(GLOB_RECURSE GAME_TS_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/game/src/*.ts"
)
# Track assets so copying is triggered when they change
file(GLOB_RECURSE GAME_ASSET_FILES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/game/assets/*"
)
set(GAME_NPM_STAMP "${CMAKE_CURRENT_SOURCE_DIR}/game/dist/.npm_build.stamp")

add_custom_command(
        OUTPUT ${GAME_NPM_STAMP}
        COMMAND ${CMAKE_COMMAND} -E echo "Building game with npm (game/)"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/game"
        COMMAND ${CMAKE_COMMAND} -E chdir "${CMAKE_CURRENT_SOURCE_DIR}/game" npm run build

        COMMAND ${CMAKE_COMMAND} -E echo "Creating symlink -> ${CMAKE_CURRENT_BINARY_DIR}/game/assets"
        # Ensure any existing path is removed so we can create the symlink
        COMMAND ${CMAKE_COMMAND} -E remove_directory "${CMAKE_CURRENT_BINARY_DIR}/game/assets"
        COMMAND ${CMAKE_COMMAND} -E create_symlink
        "${CMAKE_CURRENT_SOURCE_DIR}/game/assets"
        "${CMAKE_CURRENT_BINARY_DIR}/game/assets"

        COMMAND ${CMAKE_COMMAND} -E echo "Copying package.json -> ${CMAKE_CURRENT_BINARY_DIR}/game/package.json"
        COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/game/package.json"
        "${CMAKE_CURRENT_BINARY_DIR}/game/package.json"
        COMMAND ${CMAKE_COMMAND} -E echo "Copying package-lock.json -> ${CMAKE_CURRENT_BINARY_DIR}/game/package-lock.json"
        COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/game/package-lock.json"
        "${CMAKE_CURRENT_BINARY_DIR}/game/package-lock.json"
        # install packages with npm ci
        COMMAND ${CMAKE_COMMAND} -E echo "Running npm ci in game/ (ensures node_modules are installed)"
        COMMAND ${CMAKE_COMMAND} -E chdir "${CMAKE_CURRENT_BINARY_DIR}/game" npm ci --omit=dev
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/game/src/shaders/includes"
        "${CMAKE_CURRENT_BINARY_DIR}/game/shaders/includes"
        # Touch a stamp file to indicate the build is complete
        COMMAND ${CMAKE_COMMAND} -E touch ${GAME_NPM_STAMP}
        DEPENDS ${GAME_TS_SOURCES}
        ${GAME_ASSET_FILES}
        "${CMAKE_CURRENT_SOURCE_DIR}/game/package.json"
        "${CMAKE_CURRENT_SOURCE_DIR}/game/tsconfig.json"
        COMMENT "Running npm run build in game/ (updates when TS and asset files change)"
        VERBATIM
)

add_custom_target(GameBuild DEPENDS ${GAME_NPM_STAMP})

# Add a custom target that copies the packaged game files from source to the build
# directory. This ensures game assets from `game/dist` are available in
# `${CMAKE_CURRENT_BINARY_DIR}/game` at build time.
add_custom_target(CopyGameDist ALL
        COMMENT "Copying game/dist -> ${CMAKE_CURRENT_BINARY_DIR}/game/src"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/game/src"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/game/dist"
        "${CMAKE_CURRENT_BINARY_DIR}/game/src"
)

# Ensure the shader build runs after the dist copy so compiled shader outputs
# in `${CMAKE_CURRENT_BINARY_DIR}/game/shaders` are not overwritten by the copy.
add_dependencies(HypersphereShaders CopyGameDist)

# Ensure copy runs after npm build
add_dependencies(CopyGameDist GameBuild)

#src
add_executable(GEngine
	"main.cpp" "game.cpp" "game.hpp"
	"core/InputSystem.cpp" "core/Time.cpp" "core/Transform.cpp"
	"core/GameObject.cpp" "core/Scene.cpp"
	"core/FileLoader.hpp" "core/ResourceManager.hpp" "core/Component.hpp"
	"Renderer/Shader.cpp" "Renderer/Texture.cpp" "Renderer/Renderer_2d.cpp"
	"Renderer/Camera.cpp" "Renderer/SpriteRenderer.cpp"
	"game/DemoComponents.hpp" "game/TestComponent.hpp"
	"game/ComponentDemo.cpp" "game/ComponentDemo.hpp")

set_property(TARGET GEngine PROPERTY CXX_STANDARD 20)
set_property(TARGET GEngine PROPERTY CXX_STANDARD_REQUIRED TRUE)

target_link_libraries(GEngine PRIVATE
	SDL3::SDL3
	SDL3_image::SDL3_image
	GLAD
	glm::glm-header-only
)

add_custom_target(AssetCopy
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different "${ASSETS_INPUT_DIRECTORY}" "$<TARGET_FILE_DIR:GEngine>/assets"
    COMMENT "Copying assets to build directory: $<TARGET_FILE_DIR:GEngine>/assets")

add_dependencies(GEngine AssetCopy)

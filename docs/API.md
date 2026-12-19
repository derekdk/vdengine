# VDE API Reference

This document provides a reference for the public API of the Vulkan Display Engine.

VDE has a two-layer architecture:

1. **Low-Level Rendering Layer** — Direct Vulkan abstractions (`Window`, `VulkanContext`, `Camera`, `Texture`, etc.)
2. **Game API Layer** — High-level game framework (`Game`, `Scene`, `Entity`, physics, audio, etc.)

Most users should start with the [Game API](#game-api-layer). The low-level layer is available for advanced rendering needs.

## Core Headers

Include all Game API functionality with a single header:

```cpp
#include <vde/api/GameAPI.h>
```

Or include the low-level rendering core:

```cpp
#include <vde/Core.h>
```

---

# Low-Level Rendering Layer

---

## vde::Window

**Header**: `<vde/Window.h>`

Manages a GLFW window with Vulkan support.

### Constructor

```cpp
Window(uint32_t width, uint32_t height, const char* title);
```

Creates a window with the specified dimensions and title.

### Methods

| Method | Description |
|--------|-------------|
| `bool shouldClose() const` | Returns true if window close was requested |
| `void pollEvents()` | Polls for window events |
| `GLFWwindow* getHandle() const` | Returns underlying GLFW handle |
| `uint32_t getWidth() const` | Current width in pixels |
| `uint32_t getHeight() const` | Current height in pixels |
| `void setResolution(uint32_t width, uint32_t height)` | Set window resolution |
| `void setFullscreen(bool fullscreen)` | Toggle fullscreen mode |
| `bool isFullscreen() const` | Check fullscreen state |
| `void setResizeCallback(ResizeCallback)` | Set window resize callback |
| `static const Resolution& getResolution(size_t index)` | Get predefined resolution by index |
| `static size_t getResolutionCount()` | Get number of predefined resolutions |
| `static const Resolution* getResolutions()` | Get array of predefined resolutions |

### Types

```cpp
struct Resolution {
    uint32_t width;
    uint32_t height;
    const char* name;
};

using ResizeCallback = std::function<void(uint32_t, uint32_t)>;
```

---

## vde::VulkanContext

**Header**: `<vde/VulkanContext.h>`

Core Vulkan context managing instance, device, and swapchain.

### Methods

| Method | Description |
|--------|-------------|
| `void initialize(Window* window)` | Initialize Vulkan with the given window (throws on failure) |
| `void cleanup()` | Destroy all Vulkan resources |
| `void recreateSwapchain(uint32_t width, uint32_t height)` | Recreate swapchain after resize |
| `void drawFrame()` | Render a single frame |
| `void setRenderCallback(RenderCallback)` | Set the per-frame render callback |
| `void setClearColor(const glm::vec4&)` | Set the clear color |
| `const glm::vec4& getClearColor() const` | Get the current clear color |

### Accessors

| Method | Returns |
|--------|---------|
| `VkInstance getInstance() const` | Vulkan instance handle |
| `VkPhysicalDevice getPhysicalDevice()` | Physical device handle |
| `VkDevice getDevice()` | Logical device handle |
| `VkQueue getGraphicsQueue()` | Graphics queue |
| `VkQueue getPresentQueue()` | Present queue |
| `uint32_t getGraphicsQueueFamily()` | Graphics queue family index |
| `VkRenderPass getRenderPass()` | Main render pass |
| `VkCommandPool getCommandPool()` | Command pool for graphics |
| `VkExtent2D getSwapChainExtent()` | Swapchain dimensions |
| `uint32_t getCurrentFrame()` | Current frame-in-flight index |
| `VkCommandBuffer getCurrentCommandBuffer() const` | Command buffer for current frame |
| `VkBuffer getCurrentUniformBuffer() const` | Uniform buffer for current frame |
| `VkDescriptorSet getCurrentUBODescriptorSet() const` | UBO descriptor set for current frame |
| `Camera& getCamera()` | Engine camera used for rendering |
| `DescriptorManager& getDescriptorManager()` | Descriptor manager instance |

### Types

```cpp
using RenderCallback = std::function<void(VkCommandBuffer)>;
```

---

## vde::Camera

**Header**: `<vde/Camera.h>`

3D camera with orbital controls and projection management.

### Setup Methods

| Method | Description |
|--------|-------------|
| `void setPosition(const glm::vec3&)` | Set camera position |
| `void setTarget(const glm::vec3&)` | Set look-at target |
| `void setUp(const glm::vec3&)` | Set up direction |
| `void setFromPitchYaw(float dist, float pitch, float yaw, const glm::vec3& target)` | Set orbital parameters |

### Movement Methods

| Method | Description |
|--------|-------------|
| `void translate(const glm::vec3&)` | Move camera and target |
| `void pan(float dx, float dy)` | Pan in view plane |
| `void zoom(float delta)` | Zoom toward/away from target |

### Projection Methods

| Method | Description |
|--------|-------------|
| `void setPerspective(float fov, float aspect, float near, float far)` | Set projection parameters |
| `void setOrthographic(float left, float right, float bottom, float top, float near, float far)` | Set orthographic projection |
| `bool isOrthographic() const` | Check if orthographic projection is active |
| `void setAspectRatio(float aspect)` | Update aspect ratio |
| `void setFOV(float fov)` | Update field of view |

### Matrix Accessors

| Method | Returns |
|--------|---------|
| `glm::mat4 getViewMatrix()` | View matrix |
| `glm::mat4 getProjectionMatrix()` | Projection matrix (Vulkan Y-flip) |
| `glm::mat4 getViewProjectionMatrix()` | Combined VP matrix |

### Projection Accessors

| Method | Returns |
|--------|---------|
| `float getFOV() const` | Field of view in degrees |
| `float getAspectRatio() const` | Aspect ratio |
| `float getNearPlane() const` | Near clipping plane |
| `float getFarPlane() const` | Far clipping plane |

### Constants

```cpp
static constexpr float MIN_DISTANCE = 1.0f;
static constexpr float MAX_DISTANCE = 100.0f;
static constexpr float MIN_PITCH = 5.0f;
static constexpr float MAX_PITCH = 89.0f;
```

---

## vde::Texture

**Header**: `<vde/Texture.h>`

Vulkan texture loading and management.

### Methods

| Method | Description |
|--------|-------------|
| `bool loadFromFile(const std::string& path)` | Load texture data into CPU memory |
| `bool loadFromData(const uint8_t* pixels, uint32_t width, uint32_t height)` | Load texture from raw pixel data |
| `bool uploadToGPU(VulkanContext* context)` | Create GPU objects and upload data |
| `bool isOnGPU() const` | Check if texture is uploaded to GPU |
| `void freeGPUResources(VkDevice device)` | Free GPU objects (keep CPU data) |
| `void cleanup()` | Destroy CPU and GPU resources |
| `bool isValid() const` | Check if image, view, and sampler are created |
| `bool loadFromFile(const std::string& path, VkDevice, VkPhysicalDevice, VkCommandPool, VkQueue)` | Legacy one-step load/upload |
| `bool createFromData(const uint8_t* pixels, uint32_t width, uint32_t height, VkDevice, VkPhysicalDevice, VkCommandPool, VkQueue)` | Legacy one-step load/upload |

### Accessors

| Method | Returns |
|--------|---------|
| `VkImage getImage()` | Vulkan image handle |
| `VkImageView getImageView()` | Image view handle |
| `VkSampler getSampler()` | Sampler handle |
| `uint32_t getWidth()` | Texture width |
| `uint32_t getHeight()` | Texture height |

---

## vde::BufferUtils

**Header**: `<vde/BufferUtils.h>`

Static utility class for Vulkan buffer operations.

### Initialization

```cpp
static void init(VkDevice, VkPhysicalDevice, VkCommandPool, VkQueue);
static bool isInitialized();
static void reset();
```

### Buffer Operations

```cpp
static uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);

static void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                         VkMemoryPropertyFlags properties,
                         VkBuffer& buffer, VkDeviceMemory& memory);

static void copyBuffer(VkBuffer src, VkBuffer dst, VkDeviceSize size);

static VkCommandBuffer beginSingleTimeCommands();
static void endSingleTimeCommands(VkCommandBuffer cmd);

static void createDeviceLocalBuffer(const void* data, VkDeviceSize size,
                                    VkBufferUsageFlags usage,
                                    VkBuffer& buffer, VkDeviceMemory& memory);

static void createMappedBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                               VkBuffer& buffer, VkDeviceMemory& memory,
                               void** mappedMemory);
```

---

## vde::ShaderCache

**Header**: `<vde/ShaderCache.h>`

Shader compilation and caching.

### Constructor

```cpp
ShaderCache(const std::string& cacheDirectory = "cache/shaders");
```

### Methods

| Method | Description |
|--------|-------------|
| `bool initialize()` | Initialize cache and load manifest |
| `std::vector<uint32_t> loadShader(const std::string& path, std::optional<ShaderStage> stage = std::nullopt)` | Load from cache or compile |
| `std::vector<uint32_t> reloadShader(const std::string& path)` | Force recompile a shader |
| `bool hasSourceChanged(const std::string& path) const` | Check if source differs from cache |
| `void invalidate(const std::string& path)` | Invalidate a cached shader |
| `void clearCache()` | Clear all cached files |
| `bool saveManifest()` | Save cache manifest to disk |
| `std::vector<std::string> hotReload()` | Recompile changed shaders |
| `void setEnabled(bool enabled)` | Enable or disable caching |
| `bool isEnabled() const` | Check if caching is enabled |
| `bool isInitialized() const` | Check if cache is initialized |
| `size_t getCacheEntryCount() const` | Number of cache entries |
| `size_t getCacheHits() const` | Cache hit count |
| `size_t getCacheMisses() const` | Cache miss count |
| `const std::string& getLastError() const` | Last error message |
| `const std::string& getCacheDirectory() const` | Cache directory path |

---

## vde::HexGeometry

**Header**: `<vde/HexGeometry.h>`

Hexagon mesh generation.

### Constructor

```cpp
HexGeometry(float size = 1.0f, HexOrientation orientation = HexOrientation::FlatTop);
```

### Methods

| Method | Description |
|--------|-------------|
| `HexMesh generateHex(const glm::vec3& center = glm::vec3(0))` | Generate hex mesh |
| `std::vector<glm::vec3> getCornerPositions(const glm::vec3& center)` | Get corner positions |
| `float getSize()` | Outer radius |
| `float getWidth()` | Width (tip to tip or flat to flat) |
| `float getHeight()` | Height |

### Types

```cpp
enum class HexOrientation {
    FlatTop,    // Flat edge at top
    PointyTop   // Point at top
};

struct HexMesh {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};
```

---

## vde::Types

**Header**: `<vde/Types.h>`

Common data structures.

### Vertex

```cpp
struct Vertex {
    glm::vec3 position;
    glm::vec3 color;
    glm::vec2 texCoord;
    
    static VkVertexInputBindingDescription getBindingDescription();
    static std::array<VkVertexInputAttributeDescription, 3> getAttributeDescriptions();
};
```

### UniformBufferObject

```cpp
struct UniformBufferObject {
    glm::mat4 model;
    glm::mat4 view;
    glm::mat4 proj;
};
```

### Lighting and Material GPU Types

```cpp
constexpr uint32_t MAX_LIGHTS = 8;

struct GPULight {
    glm::vec4 positionAndType;
    glm::vec4 directionAndRange;
    glm::vec4 colorAndIntensity;
    glm::vec4 spotParams;
};

struct LightingUBO {
    glm::vec4 ambientColorAndIntensity;
    glm::ivec4 lightCounts;
    GPULight lights[MAX_LIGHTS];
};

struct MaterialPushConstants {
    glm::vec4 albedo;
    glm::vec4 emission;
    float roughness;
    float metallic;
    float normalStrength;
    float padding;
};
```

---

## Version Information

```cpp
namespace vde {
    struct Version {
        static constexpr int MAJOR = 0;
        static constexpr int MINOR = 1;
        static constexpr int PATCH = 0;

        static const char* getString();
    };
}
```

---

## Error Handling

Most VDE functions throw `std::runtime_error` on failure:

```cpp
try {
    context.initialize(&window);
} catch (const std::runtime_error& e) {
    std::cerr << "Initialization failed: " << e.what() << std::endl;
}
```

Functions that may fail gracefully return `bool`:

```cpp
if (!texture.loadFromFile("missing.png")) {
    // Handle missing texture
}
```

---

# Game API Layer

The Game API provides a high-level framework for building games on top of the Vulkan rendering layer. It manages scenes, entities, resources, input, audio, physics, and multi-scene scheduling.

## Gameplay authoring

These utilities are available through `<vde/api/GameAPI.h>` or their individual headers.
They use ordinary `Scene`, `SpriteEntity`, and `TextEntity` objects without changing
rendering or introducing a scene graph.

### SceneAuthoring.h

```cpp
struct SpriteOptions {
    glm::vec2 position{0.0f};
    glm::vec2 size{1.0f};
    Color color{};
    bool visible = true;
};
struct TextOptions {
    std::string text;
    const BitmapFont* font = &BitmapFont::small();
    TextStyle style{};
    glm::vec2 position{0.0f};
    glm::vec2 anchor{0.5f, 0.5f};
    float height = 0.0f;
    float maxWidth = 0.0f;
};

SpriteEntity::Ref createSprite(Scene&, const SpriteOptions&);
TextEntity::Ref createText(Scene&, const TextOptions&);
```

Sprites are centered, untextured XY rectangles; `size` supplies world width/height
and Z starts at zero. Text is configured before attachment and its texture is
rebuilt lazily by `TextEntity`. Zero `height` disables auto-sizing; zero `maxWidth`
disables the width limit. A positive width limit requires positive height.
Font references must outlive their entities (built-in fonts are permanent singletons).

Invalid input throws `std::runtime_error` before attaching an entity: positions must
be finite, sprite sizes positive and finite, RGBA channels finite in `[0,1]`,
anchors finite in `[0,1]`, height/width finite and nonnegative, font non-null,
`pixelScale >= 1`, and `letterSpacing >= 0`. Text dimensions must fit the bitmap
renderer's integer and allocation-size representation.

### SpritePool.h

`SpritePool(Scene&, const SpriteOptions&, size_t capacity)` creates fixed-capacity
hidden, inactive sprites, ignoring the descriptor's initial visibility. Zero capacity
is allowed. It is noncopyable/nonmovable; the scene must outlive it. Destruction
removes its sprites from the scene.

- `Entry` contains `SpriteEntity::Ref entity`, `glm::vec2 velocity{0}`, and `bool active=false`.
- `trySpawn(glm::vec2)` returns a stable `Entry*`, or `nullptr` when full; it shows
  the sprite, activates it, and clears velocity.
- `retire(Entry&)` hides/deactivates an owned entry and clears velocity; repeated
  retirement is harmless, but retiring another pool's entry throws.
- `reset()` retires all entries.
- `entries()` returns `std::span<Entry>` or `std::span<const Entry>`. Entry handles
  remain stable until pool destruction; do not replace entity references or
  directly change lifecycle flags/visibility.
- `update(float dt)` moves active sprites from their **entity** positions using
  velocity, preserving Z. There is no duplicate position state.
- `retireOutside(const WorldBounds2D&)` retires active sprites whose centers are
  outside inclusive bounds; extents are deliberately ignored.

Nonfinite positions/velocities, negative or nonfinite `dt`, and nonfinite/reversed
bounds throw `std::runtime_error`. Movement and bounds retirement validate all active
entries before mutating any of them.

### SpriteGroup.h

`SpriteGroup` is a default-constructed, noncopyable/nonmovable, translation-only
group with strong child references. It does not attach or remove entities.
`add(SpriteEntity::Ref, glm::vec2 localPosition)` records the child's current
visibility and immediately positions it at group position plus local offset.
Null or duplicate children and nonfinite positions throw `std::runtime_error`.

`setPosition(glm::vec2)` and `getPosition()` control world XY translation, preserving
child Z, scale, and rotation. `setVisible(bool)` combines group visibility with
each child's stored local visibility. Use `setChildVisible(SpriteEntity::Ref, bool)`
to persist child visibility: a retired enemy stays hidden after a group hide/show.
Unknown children throw. Direct child position edits are overwritten by the next
group translation; direct visibility edits do not change stored local visibility.

### StateBindings.h

`StateBindings` is noncopyable/nonmovable and header-only. State owners must outlive
the bindings; text targets are held weakly, and expired targets are skipped.

```cpp
struct State { int score = 0; bool playing = true; std::string player = "P1"; };
State state; // Declare before bindings so it outlives them.
vde::StateBindings bindings;
bindings.expose("score", state, &State::score);
bindings.expose("playing", state, &State::playing);
bindings.bindText(scoreLabel, state, &State::score, "SCORE: ");
bindings.bindText(playerLabel, state, &State::player, "PLAYER: ");
bindings.updateText();
auto score = bindings.getValue("score"); // optional<double>, read from live state
```

`expose(name, state, memberPointer)` accepts arithmetic members, converting bool to
`0.0`/`1.0`. Keys must match ASCII `[a-z_][a-z0-9_]*`; invalid/duplicate keys and
null member pointers throw `std::runtime_error`. Unknown valid keys return
`std::nullopt`; nonfinite exposed values throw. Scenes can delegate
`getScriptStateValue(key)` to `bindings.getValue(key)`.

`bindText(target, state, memberPointer, prefix)` accepts arithmetic or `std::string`
members. The resulting text is literal prefix plus `std::to_string(value)` (bool
is `"0"`/`"1"`) or the string member, without a formatting DSL. Null targets/member
pointers throw. `updateText()` calls `setText()` only when the resulting string
differs from its last update.

### GameDefinition.h

`GameDefinition::parse(std::string_view, std::string sourceName="<memory>")` and
`GameDefinition::load(const std::filesystem::path&)` return validated definitions,
without attaching entities. JSON is a private implementation dependency.

```json
{
  "version": 1,
  "tuning": { "speed": 3.5, "lives": 3, "title": "Arcade" },
  "sprites": {
    "projectile": { "size": [0.15, 0.45], "color": "#00FF0080" },
    "star": { "color": [0.27, 0.39, 0.62, 1] }
  },
  "texts": {
    "score": {
      "text": "SCORE: 0", "font": "small", "color": "#FFFFFF",
      "pixelScale": 2, "letterSpacing": 1,
      "position": [-4, 5], "anchor": [0, 0.5], "height": 0.4, "maxWidth": 3
    }
  }
}
```

The root requires integer `"version": 1`; `tuning`, `sprites`, and `texts` are
optional object maps. All descriptor properties are optional and use the authoring
defaults above. Sprite fields are `position`, `size`, `color`, and `visible`.
Text fields are **flattened**: `text`, `font`, `color`, `pixelScale`, `letterSpacing`,
`position`, `anchor`, `height`, and `maxWidth` (not a nested `style` object).
Fonts are exactly `"small"` or `"large"`. Vectors contain exactly two numbers.
Colors accept `#RRGGBB`, `#RRGGBBAA`, or normalized three/four-channel numeric arrays;
omitted alpha defaults to one. Eight-digit hex always uses its final two digits
as alpha, including colors with leading zeroes.

`sprite(name)` / `text(name)` return `const SpriteOptions&` / `const TextOptions&`.
`number(name)` returns `double`, `integer(name)` returns `int` only for exact
integral in-range numbers, and `string(name)` returns a string; tuning accepts only
numbers or strings, also suitable for metadata. Missing names, wrong types,
unknown fields, duplicate object keys, invalid constraints, nonfinite/out-of-range
numbers, unsupported versions/fonts, and file errors throw `std::runtime_error`
with the source name and field path. There are no assets, descriptor references,
or hot reload. Descriptor references last until the definition is destroyed,
moved from, or assigned to.

#### Typed lookups, validator chains, and reusable readers

`get<T>(name)` supports `float`, `double`, `int`, and `std::string`, using the same
lookup and type checks as the existing accessors. Numeric values are finite;
float conversion rejects overflow and nonzero values that round to zero, while
ordinary representable rounding (such as `0.32` to float) is allowed. Integer
conversion rejects fractional and out-of-range values before casting.

```cpp
using namespace vde;

auto speed = definition.get<float, Positive, LessThan<100>>("speed");
auto lives = definition.get<int, Positive>("lives");
auto volume = definition.get<float>("volume", InRange{0.0f, 1.0f});

const auto positiveNumber = definition.reader<float, Positive>();
auto playerSpeed = positiveNumber("playerSpeed");
auto fireInterval = positiveNumber("fireInterval");

const auto boundedSpeed = definition.reader<float>(Positive{}, Below{maximumSpeed});
auto enemySpeed = boundedSpeed("enemySpeed");
```

Validators run left to right on the **converted target value**, must all pass,
and never clamp or replace values. Validation stops at the first failed predicate.
Errors include the definition's source, `$.tuning.<key>`, the converted value,
and the failed constraint. Built-ins in `ValueValidators.h` are `Positive`
(`> 0`), `NonNegative` (`>= 0`), `LessThan<Limit>` (exclusive compile-time bound),
`Below{limit}` (exclusive runtime bound), and `InRange{min, max}` (inclusive).

Custom validators implement a const-callable `operator()(const T&)` returning a
boolean-compatible result and `description()` returning text convertible to
`std::string_view`. Keep predicates side-effect-free; describe failures rather
than transforming the value. Default-constructed types can be passed as a
template pack; configured instances can be supplied as function arguments.

Readers borrow the definition and delegate to `get()`. The definition must
outlive them; `reader()` calls on temporary definitions are deleted. Runtime
readers capture validator instances by value, so temporary validators and later
changes to the original bound do not invalidate or alter the reader's policy.
No `std::function` or heap allocation is needed for the reader callable.

### ActionInputHandler.h and named input

`ActionInputHandler` owns an `InputActionMap`, exposed by `actions()` and its
`getActionMap()` override. It forwards keyboard/gamepad callbacks and gamepad
disconnects to the map, including input delivered by scripts. Overrides should
call the adapter's base callbacks to retain this routing.

`InputActionMap::bindKeys(name, {key1, key2, ...})` binds alternative keys.
`digitalAxis(negativeAction, positiveAction)` returns digital `-1`, `0`, or `+1`
from held action states; opposing actions cancel.
Use `consumePressed(name)` for one-shot actions. For per-frame pressed/released
flags, the caller must invoke `advanceFrame()` after that frame's queries; the
adapter does not advance automatically.

---

## vde::Game

**Header**: `<vde/api/Game.h>`

Main game class managing the game loop, scenes, and all engine subsystems.

### Basic Usage

```cpp
vde::Game game;
vde::GameSettings settings;
settings.gameName = "My Game";
settings.setWindowSize(1280, 720);

game.initialize(settings);
game.addScene("main", new MainScene());
game.setActiveScene("main");
game.run();
```

### Initialization & Lifecycle

| Method | Description |
|--------|-------------|
| `bool initialize(const GameSettings&)` | Initialize engine with settings |
| `void shutdown()` | Shutdown engine and release resources |
| `bool isInitialized() const` | Check if engine is initialized |
| `void run()` | Run the main game loop (blocks until quit) |
| `void quit()` | Request the game to exit |
| `bool isRunning() const` | Check if game loop is running |

### Scene Management

| Method | Description |
|--------|-------------|
| `void addScene(const std::string& name, Scene*)` | Add a scene (Game takes ownership) |
| `void addScene(const std::string& name, std::unique_ptr<Scene>)` | Add a scene (unique_ptr) |
| `void removeScene(const std::string& name)` | Remove a scene by name. The name can be passed directly from `getActiveSceneGroup().sceneNames`. Removal during a scene-flow operation or manual transition step waits until that operation finishes; during a scheduler frame with an active transition, it waits until the next frame boundary. The removed scene stays alive until scheduler tasks and in-flight frames that may reference it have completed. |
| `Scene* getScene(const std::string& name)` | Get a scene by name |
| `void setActiveScene(const std::string& name)` | Set the active scene (clears the scene stack) |
| `Scene* getActiveScene()` | Get the currently active scene |
| `void setActiveSceneGroup(const SceneGroup&)` | Activate multiple scenes simultaneously (clears the scene stack) |
| `const SceneGroup& getActiveSceneGroup() const` | Get current active scene group |
| `void pushScene(const std::string& name)` | Push a scene; the current scene/group is paused and stays visible beneath it |
| `void popScene()` | Pop scene and resume the previous one |
| `size_t getSceneStackDepth() const` | Number of paused groups beneath the active group |
| `std::vector<std::string> getVisibleSceneNames() const` | Scenes drawn each frame, bottom to top; during an active effect, destination capture scenes not already listed follow the source scenes |
| `bool hasPendingSceneChanges() const` | Scene-flow requests queued for the next frame |
| `void applyPendingSceneChanges()` | Apply queued requests now (frame-boundary step; for manual frame stepping) |

While the loop is running, scene-flow calls (`setActiveScene`, `setActiveSceneGroup`, `pushScene`,
`popScene`, transitions, `cancelTransition`) take effect at the start of the next frame, in call
order. Animated transition completion goes through the same queue: a cancellation queued before
completion keeps the source group visible without drawing a destination frame, even if the
effect finishes later in that frame. Before `run()`,
scene-flow calls apply immediately.

### Input Focus (Split-Screen)

| Method | Description |
|--------|-------------|
| `void setFocusedScene(const std::string& name)` | Set which scene receives keyboard input (applies while it is in the active group) |
| `Scene* getFocusedScene()` | Get the focused scene |
| `Scene* getSceneAtScreenPosition(double x, double y)` | Get scene under mouse cursor |

### Scheduler

| Method | Description |
|--------|-------------|
| `Scheduler& getScheduler()` | Get the task scheduler |

### Input

| Method | Description |
|--------|-------------|
| `void setInputHandler(InputHandler*)` | Set global input handler (not owned) |
| `InputHandler* getInputHandler()` | Get global input handler |

### Timing

| Method | Description |
|--------|-------------|
| `float getDeltaTime() const` | Time since last frame (seconds) |
| `double getTotalTime() const` | Total time since start (seconds) |
| `float getFPS() const` | Current frames per second |
| `uint64_t getFrameCount() const` | Current frame number |

### Window & Settings

The system cursor is visible by default. To hide it while it is over the game window's
client area, set `settings.display.cursorVisible = false` before `game.initialize(settings)`.
This does not capture the mouse or change movement and button input.

After initialization, use `game.setCursorVisible(true)` to restore the cursor without
changing other display settings. You can also include cursor visibility in
`game.applyDisplaySettings(...)`.

The shared game debug overlay honors this setting. If you integrate ImGui's GLFW backend
directly, use `ImGuiConfigFlags_NoMouseCursorChange` while the cursor is hidden so the backend
does not restore the system cursor.

| Method | Description |
|--------|-------------|
| `Window* getWindow()` | Get the game window |
| `VulkanContext* getVulkanContext()` | Get the Vulkan context |
| `ResourceManager& getResourceManager()` | Get global resource manager |
| `const GameSettings& getSettings() const` | Get current settings |
| `void applyDisplaySettings(const DisplaySettings&)` | Apply display settings |
| `void applyGraphicsSettings(const GraphicsSettings&)` | Apply graphics settings |

### Callbacks

| Method | Description |
|--------|-------------|
| `void setResizeCallback(std::function<void(uint32_t, uint32_t)>)` | Window resize callback |
| `void setFocusCallback(std::function<void(bool)>)` | Window focus callback |

### Virtual Methods (for subclassing)

| Method | Description |
|--------|-------------|
| `virtual void onStart()` | Called before game loop starts |
| `virtual void onUpdate(float dt)` | Called every frame before scene update |
| `virtual void onRender()` | Called every frame after scene render |
| `virtual void onShutdown()` | Called during shutdown |

---

## vde::Scene

**Header**: `<vde/api/Scene.h>`

Represents a game scene/state managing entities, resources, camera, lighting, and world bounds.

### Lifecycle

| Method | Description |
|--------|-------------|
| `virtual void onEnter()` | Called when scene becomes active |
| `virtual void onExit()` | Called when scene is deactivated |
| `virtual void onPause()` | Called when another scene is pushed |
| `virtual void onResume()` | Called when returned to top of stack |
| `virtual void update(float deltaTime)` | Update scene (calls entity updates) |
| `virtual void render()` | Render scene entities |

### Phase Callbacks (Opt-In)

When enabled, the scheduler splits `update()` into three ordered phases:

| Method | Description |
|--------|-------------|
| `void enablePhaseCallbacks()` | Enable 3-phase update model |
| `bool usesPhaseCallbacks() const` | Check if phase callbacks enabled |
| `virtual void updateGameLogic(float dt)` | GameLogic phase (AI, input, spawning) |
| `virtual void updateAudio(float dt)` | Audio phase (drains audio event queue) |
| `virtual void updateVisuals(float dt)` | Visual phase (animation, particles) |
| `virtual void updateCameraDependentVisuals(float dt)` | Post-camera visual phase for transforms that need the final camera position |

### Audio Event Queue

| Method | Description |
|--------|-------------|
| `void queueAudioEvent(const AudioEvent&)` | Queue audio event for Audio phase |
| `void playSFX(shared_ptr<AudioClip>, volume, pitch, loop)` | Queue a PlaySFX event |
| `void playSFXAt(shared_ptr<AudioClip>, x, y, z, volume, pitch)` | Queue positional audio |
| `size_t getAudioEventQueueSize() const` | Pending audio event count |

### Entity Management

| Method | Description |
|--------|-------------|
| `template<T, Args...> shared_ptr<T> addEntity(Args&&...)` | Create and add entity |
| `EntityId addEntity(Entity::Ref)` | Add existing entity |
| `Entity* getEntity(EntityId)` | Get entity by ID |
| `Entity* getEntityByName(const std::string&)` | Get entity by name |
| `Entity* getEntityByPhysicsBody(PhysicsBodyId)` | Find entity owning a physics body |
| `template<T> vector<shared_ptr<T>> getEntitiesOfType()` | Get all entities of type |
| `void removeEntity(EntityId)` | Remove entity by ID |
| `void clearEntities()` | Remove all entities |
| `const vector<Entity::Ref>& getEntities() const` | Get all entities |

### Resource Management

| Method | Description |
|--------|-------------|
| `template<T> ResourceId addResource(const std::string& path)` | Add resource from file |
| `template<T> ResourceId addResource(ResourcePtr<T>)` | Add pre-created resource |
| `template<T> T* getResource(ResourceId)` | Get resource by ID |
| `void removeResource(ResourceId)` | Remove resource |

### Camera & Lighting

| Method | Description |
|--------|-------------|
| `void setup2D(float viewWidth, float viewHeight, const Color& bgColor = Color::black())` | Quick 2D setup: Camera2D with given world-unit viewport + white LightBox + bg color |
| `void setCamera(std::unique_ptr<GameCamera>)` | Set scene camera |
| `void setCamera(GameCamera*)` | Set scene camera (takes ownership) |
| `GameCamera* getCamera()` | Get scene camera |
| `void setLightBox(std::unique_ptr<LightBox>)` | Set lighting configuration |
| `void setLightBox(LightBox*)` | Set lighting (takes ownership) |
| `LightBox* getLightBox()` | Get lighting configuration |
| `const LightBox& getEffectiveLighting() const` | Get effective lighting (default if none set) |

### Background & Priority

| Method | Description |
|--------|-------------|
| `void setContinueInBackground(bool)` | Enable updates when scene is not active |
| `bool getContinueInBackground() const` | Check background update state |
| `void setUpdatePriority(int)` | Set update order priority (lower = first) |
| `int getUpdatePriority() const` | Get update priority |

### Viewport

| Method | Description |
|--------|-------------|
| `void setViewportRect(const ViewportRect&)` | Set viewport sub-region (normalized 0-1) |
| `const ViewportRect& getViewportRect() const` | Get viewport rect (default: full window) |

### Physics

| Method | Description |
|--------|-------------|
| `void enablePhysics(const PhysicsConfig&)` | Enable physics for this scene |
| `void disablePhysics()` | Disable physics |
| `bool hasPhysics() const` | Check if physics is enabled |
| `PhysicsScene* getPhysicsScene()` | Get physics scene (nullptr if disabled) |

### Input & Misc

| Method | Description |
|--------|-------------|
| `void setInputHandler(InputHandler*)` | Set scene input handler (not owned) |
| `InputHandler* getInputHandler()` | Get input handler (falls back to Game's) |
| `Game* getGame()` | Get owning Game |
| `void setBackgroundColor(const Color&)` | Set clear/background color |
| `const Color& getBackgroundColor() const` | Get background color |

### World Bounds

| Method | Description |
|--------|-------------|
| `void setWorldBounds(const WorldBounds&)` | Set 3D world bounds |
| `const WorldBounds& getWorldBounds() const` | Get world bounds |
| `bool is2D() const` | Check if scene is 2D |
| `void setCameraBounds2D(const CameraBounds2D&)` | Set 2D camera bounds |
| `CameraBounds2D& getCameraBounds2D()` | Get 2D camera bounds |

---

## vde::Entity

**Header**: `<vde/api/Entity.h>`

Base class for all game entities with transform (position, rotation, scale).

### Core

| Method | Description |
|--------|-------------|
| `EntityId getId() const` | Unique entity ID |
| `const std::string& getName() const` | Entity name |
| `void setName(const std::string&)` | Set entity name |

### Transform

| Method | Description |
|--------|-------------|
| `void setPosition(float x, float y, float z)` | Set position |
| `void setPosition(const Position&)` | Set position (struct) |
| `void setPosition(const glm::vec3&)` | Set position (vec3) |
| `const Position& getPosition() const` | Get position |
| `void setRotation(float pitch, float yaw, float roll)` | Set rotation (degrees) |
| `const Rotation& getRotation() const` | Get rotation |
| `void setScale(float uniform)` | Set uniform scale |
| `void setScale(float x, float y, float z)` | Set non-uniform scale |
| `const Scale& getScale() const` | Get scale |
| `const Transform& getTransform() const` | Get full transform |
| `void setTransform(const Transform&)` | Set full transform |
| `glm::mat4 getModelMatrix() const` | Get model matrix for rendering |

### Visibility & Lifecycle

| Method | Description |
|--------|-------------|
| `void setVisible(bool)` | Set visibility |
| `bool isVisible() const` | Check visibility |
| `virtual void onAttach(Scene*)` | Called when added to scene |
| `virtual void onDetach()` | Called when removed from scene |
| `virtual void update(float dt)` | Per-frame update |
| `virtual void render()` | Per-frame render |

---

## vde::MeshEntity

**Header**: `<vde/api/Entity.h>`

Entity that renders a 3D mesh with optional material and texture.

### Methods

| Method | Description |
|--------|-------------|
| `void setMesh(shared_ptr<Mesh>)` | Set mesh directly |
| `shared_ptr<Mesh> getMesh() const` | Get mesh |
| `void setMeshId(ResourceId)` | Set mesh by resource ID |
| `void setTexture(shared_ptr<Texture>)` | Set texture directly |
| `void setTextureId(ResourceId)` | Set texture by resource ID |
| `void setColor(const Color&)` | Set base color/tint |
| `const Color& getColor() const` | Get color |
| `void setMaterial(shared_ptr<Material>)` | Set material |
| `shared_ptr<Material> getMaterial() const` | Get material |
| `bool hasMaterial() const` | Check if material is set |

---

## vde::SpriteEntity

**Header**: `<vde/api/Entity.h>`

Entity that renders a 2D sprite with texture, color tint, UV rect, and anchor point.

Drawn textures, whether assigned directly or by scene resource ID, remain alive until
their frame slot is reused after its GPU fence completes (or the device is idle at cleanup).

### Methods

| Method | Description |
|--------|-------------|
| `void setTexture(shared_ptr<Texture>)` | Set sprite texture |
| `void setTextureId(ResourceId)` | Set texture by resource ID |
| `void setColor(const Color&)` | Set color/tint |
| `const Color& getColor() const` | Get color |
| `void setUVRect(float u, float v, float w, float h)` | Set UV sub-rectangle (sprite sheets) |
| `void setAnchor(float x, float y)` | Set anchor point (0-1; 0.5, 0.5 = center) |
| `float getAnchorX() const` | Get anchor X |
| `float getAnchorY() const` | Get anchor Y |
| `void setFlipX(bool)` | Mirror the sprite horizontally |
| `void setFlipY(bool)` | Mirror the sprite vertically |
| `bool isFlippedX() const` | Check horizontal flip state |
| `bool isFlippedY() const` | Check vertical flip state |
| `void sizeToFit(float worldHeight, float maxWidth = 0.0f)` | Scale the sprite to a world height while preserving texture aspect ratio |

---

## vde::SpriteAnimation

**Header**: `<vde/api/SpriteAnimation.h>`

Named frame clip for SpriteSheet-backed sprite playback.

### Types

```cpp
struct Frame {
    int spriteIndex = 0;
    float duration = 0.1f;
};
```

### Constructors

```cpp
SpriteAnimation();
explicit SpriteAnimation(std::string name);
```

### Methods

| Method | Description |
|--------|-------------|
| `void addFrame(int spriteIndex, float duration = 0.1f)` | Append a frame referencing a SpriteSheet index |
| `void setLooping(bool)` | Enable or disable looping |
| `bool isLooping() const` | Check looping state |
| `void setName(std::string)` | Set clip name |
| `const std::string& getName() const` | Get clip name |
| `int getFrameCount() const` | Get number of frames |
| `float getTotalDuration() const` | Get one-pass clip duration |
| `int getFrameAtTime(float time) const` | Resolve active frame index for elapsed time |
| `const Frame& getFrame(int index) const` | Get a frame by clip-local index |

---

## vde::AnimatedSpriteEntity

**Header**: `<vde/api/AnimatedSpriteEntity.h>`

SpriteEntity wrapper for named SpriteSheet-based animation states.

### Methods

| Method | Description |
|--------|-------------|
| `void setSpriteSheet(shared_ptr<SpriteSheet>)` | Assign the atlas used for frame lookup and apply its texture to the sprite |
| `shared_ptr<SpriteSheet> getSpriteSheet() const` | Get the active SpriteSheet |
| `void addAnimation(const std::string& name, SpriteAnimation animation)` | Add or replace a named clip |
| `bool hasAnimation(const std::string& name) const` | Check whether a named clip exists |
| `const SpriteAnimation& getAnimation(const std::string& name) const` | Get a named clip |
| `void play(const std::string& name, bool reset = true)` | Start or resume playback of a named state |
| `void pause()` | Pause playback without resetting frame/time |
| `void resume()` | Resume a paused clip |
| `void stop()` | Stop playback and return to the first frame of the current clip |
| `void setSpeed(float speed)` | Set playback speed multiplier |
| `float getSpeed() const` | Get playback speed multiplier |
| `bool isPlaying() const` | Check whether playback is advancing |
| `bool isPaused() const` | Check whether playback is paused |
| `bool isAnimationFinished() const` | Check whether the current one-shot clip finished naturally |
| `const std::string& getCurrentAnimation() const` | Get the active state name |
| `int getCurrentFrame() const` | Get the active frame index inside the current clip |
| `void onFrameEvent(const std::string& animName, int frameIndex, FrameCallback callback)` | Register a callback for a frame-entry event |
| `void addConditionalTransition(const std::string& from, const std::string& to, TransitionPredicate predicate, float blendDuration = 0.0f, BlendCallback blendCallback = {}, bool resetPlayback = true)` | Register a conditional state change evaluated after playback updates |
| `void addFinishedTransition(const std::string& from, const std::string& to, float blendDuration = 0.0f, BlendCallback blendCallback = {}, bool resetPlayback = true)` | Transition automatically when a non-looping state finishes |
| `void clearTransitions(const std::string& from)` | Remove all transitions from one source state |
| `void clearAllTransitions()` | Remove all registered transitions |
| `bool hasActiveBlend() const` | Check whether a transition blend window is active |
| `float getBlendProgress() const` | Get current blend progress from 0..1 |
| `const std::string& getBlendSourceAnimation() const` | Get the source state for the active blend |
| `const std::string& getBlendTargetAnimation() const` | Get the target state for the active blend |
| `void update(float deltaTime) override` | Advance playback and update the sprite UV rect |

Notes:

- Transition predicates are evaluated in insertion order after playback updates.
- Transition endpoints must already be registered via addAnimation() before you add a transition that references them.
- Blend callbacks are optional and provide a lightweight hook for transition-time effects; this is not a full blend-graph system.

---

## vde::SpriteAnimationImport

**Header**: `<vde/api/SpriteAnimationImport.h>`

Import helpers for SpriteSheet-backed clip data.

### Types

```cpp
struct ImportedSpriteAnimationSet {
    SpriteSheet::Ref spriteSheet;
    std::unordered_map<std::string, SpriteAnimation> animations;
    std::vector<std::string> frameNames;
};
```

### Methods

| Method | Description |
|--------|-------------|
| `static ImportedSpriteAnimationSet importAsepriteJson(shared_ptr<Texture> texture, const std::string& jsonText)` | Import atlas regions and tagged clips from Aseprite-style JSON text |
| `static ImportedSpriteAnimationSet importAsepriteJsonFile(shared_ptr<Texture> texture, const std::string& jsonPath)` | Import atlas regions and tagged clips from an Aseprite-style JSON file |

Notes:

- The current import helper expects the atlas texture to be loaded separately.
- The imported clip names come from Aseprite frame tags when present; otherwise one single-frame clip is generated per exported frame.

---

## vde::TileMap

**Header**: `<vde/api/TileMap.h>`

Mesh-backed layered tilemap for 2D level rendering.

### Tile Collision Types

```cpp
enum class TileCollisionKind : uint8_t {
    None,
    Solid,
    OneWay,
};

struct TileCollisionRect {
    glm::vec2 center;
    glm::vec2 halfExtents;
    TileCollisionKind kind;
    int layerIndex;
};

struct TileVisibilityBounds {
    int minColumn;
    int maxColumn;
    int minRow;
    int maxRow;
    bool empty() const;
};
```

### Construction

```cpp
TileMap(float tileWidth, float tileHeight, int columns, int rows);
```

### Core Methods

| Method | Description |
|--------|-------------|
| `void setLayerName(int layerIndex, const std::string& name)` | Rename a tile layer |
| `int addLayer(const std::string& name = {})` | Add a new tile layer and return its zero-based index |
| `int getLayerCount() const` | Get the number of layers |
| `const LayerInfo& getLayerInfo(int layerIndex) const` | Read layer name, visibility, and depth |
| `void setLayerVisible(int layerIndex, bool visible)` | Toggle rendering for a layer |
| `void setLayerDepth(int layerIndex, float depth)` | Set the layer's local Z depth |
| `void setTileSet(shared_ptr<SpriteSheet>)` | Bind the SpriteSheet used for tile IDs |
| `shared_ptr<SpriteSheet> getTileSet() const` | Get the bound SpriteSheet |
| `shared_ptr<TileMap> clone() const` | Copy CPU-side tile, layer, collision, transform, and tileset state without scene or mesh ownership |
| `void setTile(int column, int row, int tileId)` | Set a tile on the base layer |
| `void setTile(int layerIndex, int column, int row, int tileId)` | Set a tile on a specific layer |
| `int getTile(int column, int row) const` | Read a tile from the base layer |
| `int getTile(int layerIndex, int column, int row) const` | Read a tile from a specific layer |
| `void fillRegion(int startColumn, int startRow, int endColumn, int endRow, int tileId)` | Fill an inclusive region on the base layer |
| `void fillRegion(int layerIndex, int startColumn, int startRow, int endColumn, int endRow, int tileId)` | Fill an inclusive region on a specific layer |
| `void loadFromArray(const std::vector<int>& tiles)` | Replace the base layer from a row-major tile array |
| `void loadLayerFromArray(int layerIndex, const std::vector<int>& tiles)` | Replace a specific layer from a row-major tile array |
| `void setCulling(bool enabled)` | Enable or disable camera-visible mesh rebuilding |
| `bool isCullingEnabled() const` | Query whether culling is active |
| `TileVisibilityBounds computeVisibleBounds(const Rect2D& rect) const` | Convert a world-space rectangle into tile coordinates |
| `TileVisibilityBounds computeVisibleBoundsFromCamera() const` | Use the active `Camera2D` visible rect for culling |
| `TileVisibilityBounds getLastVisibleBounds() const` | Inspect the most recent rendered tile bounds |
| `void setCollisionKind(int tileId, TileCollisionKind kind)` | Assign collision meaning to a tile ID |
| `TileCollisionKind getCollisionKind(int tileId) const` | Read the collision meaning for a tile ID |
| `std::vector<TileCollisionRect> extractCollisionRects(int layerIndex = -1) const` | Merge tiles into world-space solid and one-way collision rectangles |

### Notes

- Tile coordinates use a bottom-left origin in local tilemap space.
- `TileMap::kEmptyTile` clears a tile slot without requiring an atlas entry.
- Rendering batches only the currently visible tiles into a mesh when culling is enabled.
- One-way collision extraction is row-based so platform spans remain top-only surfaces for gameplay code.

---

## vde::TileMapImport

**Header**: `<vde/api/TileMapImport.h>`

Import helper that translates a documented Tiled JSON subset into the runtime `TileMap` workflow.

### Import Types

```cpp
using TileMapImportPropertyValue = std::variant<bool, int, float, std::string>;

struct ImportedTileObject {
    int id;
    std::string name;
    std::string type;
    std::string layerName;
    glm::vec2 position;
    glm::vec2 size;
    bool point;
    bool visible;
    float rotationDegrees;
    TileCollisionKind collisionKind;
    std::unordered_map<std::string, TileMapImportPropertyValue> properties;
};

struct ImportedTileMap {
    std::shared_ptr<TileMap> tileMap;
    std::vector<ImportedTileObject> objects;
};

struct TileMapImportOptions {
    float tileWidth = 1.0f;
    float tileHeight = 1.0f;
    float layerDepthStep = 0.05f;
    bool importObjectLayers = true;
};
```

### Methods

| Method | Description |
|--------|-------------|
| `static ImportedTileMap importTiledJson(const shared_ptr<Texture>& texture, const std::string& jsonText, const TileMapImportOptions& options = {})` | Import Tiled JSON text using a caller-provided tileset texture |
| `static ImportedTileMap importTiledJsonFile(VulkanContext* context, const std::string& jsonPath, const TileMapImportOptions& options = {})` | Import a `.tmj` / Tiled JSON file and load its referenced tileset image |

### Supported Subset

- Finite orthogonal maps with `renderorder: right-down`
- Inline integer tile-layer data arrays (no encoding, compression, or chunks)
- One embedded image tileset
- Optional object layers containing point or axis-aligned rectangle objects
- Bool, int, float, and string custom properties

### Notes

- Tiled's top-down tile rows are flipped into `TileMap`'s bottom-left origin automatically.
- Imported object positions are converted into TileMap local/world units using a bottom-left origin.
- Tile collision kinds can be authored through tileset tile properties such as `collision = "solid"` or `collision = "oneway"`.
- Unsupported features throw actionable exceptions instead of silently falling back, including infinite maps, external TSX tilesets, multiple tilesets, encoded layers, and flipped or rotated tile GIDs.

---

## vde::RepeatingBackground

**Header**: `<vde/api/TileMap.h>`

Repeating textured background helper for 2D parallax layers.

### Construction

```cpp
RepeatingBackground(shared_ptr<Texture> texture, float tileSize, int tilesX, int tilesY);
RepeatingBackground(shared_ptr<Texture> texture, float tileWidth, float tileHeight,
                    int tilesX, int tilesY);
```

### Methods

| Method | Description |
|--------|-------------|
| `void setParallaxFactor(float factorX, float factorY)` | Set how strongly the layer follows the camera |
| `glm::vec2 getParallaxFactor() const` | Read the current parallax factor |
| `void setScrollVelocity(float velocityX, float velocityY)` | Set autonomous scroll velocity in world units per second |
| `glm::vec2 getScrollVelocity() const` | Read the autonomous scroll velocity |
| `void setScrollOffset(float offsetX, float offsetY)` | Override the scroll offset directly |
| `glm::vec2 getScrollOffset() const` | Read the current scroll offset |
| `void update(float deltaTime) override` | Advance autonomous scrolling |

### Notes

- The helper rebuilds only enough quads to cover the active `Camera2D` view.
- Parallax is applied relative to the camera position, so slower factors naturally create background depth.

---

## vde::GameCamera

**Header**: `<vde/api/GameCamera.h>`

Base class for simplified game cameras wrapping the low-level `Camera`.

### Base Methods

| Method | Description |
|--------|-------------|
| `Camera& getCamera()` | Get underlying engine camera |
| `glm::mat4 getViewMatrix() const` | Get view matrix |
| `glm::mat4 getProjectionMatrix() const` | Get projection matrix |
| `glm::mat4 getViewProjectionMatrix() const` | Get combined VP matrix |
| `void setAspectRatio(float)` | Set aspect ratio |
| `void setNearPlane(float)` | Set near clip plane |
| `void setFarPlane(float)` | Set far clip plane |
| `virtual void update(float dt)` | Per-frame update |
| `void applyTo(VulkanContext&)` | Apply matrices to Vulkan context |
| `Ray screenToWorldRay(float x, float y, float w, float h) const` | Unproject screen to world ray |

### SimpleCamera

First-person style camera with direct position and direction control.

```cpp
SimpleCamera();
SimpleCamera(const Position& position, const Direction& direction);
```

| Method | Description |
|--------|-------------|
| `void setPosition(const Position&)` | Set camera position |
| `Position getPosition() const` | Get position |
| `void setDirection(const Direction&)` | Set look direction |
| `void setFieldOfView(float fov)` | Set FOV (degrees) |
| `void move(const Direction& delta)` | Move camera |
| `void rotate(float deltaPitch, float deltaYaw)` | Rotate camera |

### OrbitCamera

Third-person camera orbiting around a target point.

```cpp
OrbitCamera();
OrbitCamera(const Position& target, float distance, float pitch = 45.0f, float yaw = 0.0f);
```

| Method | Description |
|--------|-------------|
| `void setTarget(const Position&)` | Set orbit target |
| `void setDistance(float)` | Set orbit distance |
| `void setPitch(float)` | Set pitch angle (degrees) |
| `void setYaw(float)` | Set yaw angle (degrees) |
| `void setFieldOfView(float)` | Set FOV (degrees) |
| `void rotate(float deltaPitch, float deltaYaw)` | Rotate around target |
| `void zoom(float delta)` | Zoom in/out |
| `void pan(float deltaX, float deltaY)` | Pan (moves target) |
| `void setZoomLimits(float min, float max)` | Set distance limits |
| `void setPitchLimits(float min, float max)` | Set pitch limits |

### Camera2D

Orthographic camera for 2D games.

```cpp
Camera2D();
Camera2D(float width, float height);
```

| Method | Description |
|--------|-------------|
| `void setPosition(float x, float y)` | Set camera center |
| `glm::vec2 getPosition() const` | Get position |
| `void setZoom(float)` | Set zoom level (1.0 = normal) |
| `float getZoom() const` | Get zoom |
| `void setRotation(float degrees)` | Set rotation |
| `void setViewportSize(float w, float h)` | Set viewport size |
| `void move(float dx, float dy)` | Move camera |
| `void followTarget(const glm::vec2& target, float speed = 5.0f)` | Request smoothed follow toward a target position for the current frame |
| `void setDeadzone(float width, float height)` | Keep the followed target inside a centered rectangle before the camera moves |
| `void setLookAhead(float maxDistance, float lookAheadSeconds = 0.15f, float smoothing = 8.0f)` | Offset follow by recent target velocity |
| `void shake(float intensity, float durationSec, float decayRate = 5.0f)` | Apply time-limited decaying screen shake |
| `void zoomTo(float targetZoom, float speed)` | Smoothly interpolate toward a target zoom level |
| `Rect2D getVisibleRect() const` | Query the current visible world-space rectangle |

Notes:

- `followTarget()` is intended to be called during your scene update with the target's current world position.
- All feel helpers are optional and preserve the old `Camera2D` behavior until explicitly enabled.
- The engine advances `Camera2D::update()` automatically during normal scene execution, so `shake()` and `zoomTo()` animate without extra wiring.

---

## vde::Material

**Header**: `<vde/api/Material.h>`

Surface material properties for mesh rendering (Blinn-Phong lighting model).

### Constructor

```cpp
Material();
Material(const Color& albedo, float roughness, float metallic, float emission = 0.0f);
```

### Methods

| Method | Description |
|--------|-------------|
| `void setAlbedo(const Color&)` | Set base color |
| `const Color& getAlbedo() const` | Get base color |
| `void setRoughness(float)` | Set roughness (0-1) |
| `void setMetallic(float)` | Set metalness (0-1) |
| `void setEmission(float)` | Set emission intensity |
| `void setEmissionColor(const Color&)` | Set emission color |

### Factory Methods

| Factory | Description |
|---------|-------------|
| `Material::createDefault()` | Standard gray material |
| `Material::createColored(Color)` | Simple colored material |
| `Material::createMetallic(Color, roughness)` | Metallic surface |
| `Material::createEmissive(Color, intensity)` | Glowing material |
| `Material::createGlass(opacity)` | Transparent glass |

---

## vde::LightBox

**Header**: `<vde/api/LightBox.h>`

Lighting configuration for a scene. Supports up to 8 lights.

### Methods

| Method | Description |
|--------|-------------|
| `void setAmbientColor(const Color&)` | Set ambient light color |
| `void setAmbientIntensity(float)` | Set ambient intensity |
| `size_t addLight(const Light&)` | Add a light (returns index) |
| `void removeLight(size_t index)` | Remove a light |
| `void clearLights()` | Remove all lights |

### Presets

| Class | Description |
|-------|-------------|
| `SimpleColorLightBox(Color)` | Single-color ambient with directional light |
| `ThreePointLightBox()` | Classic key/fill/back 3-point lighting |

### Light Types

```cpp
struct Light {
    LightType type;     // Directional, Point, Spot
    Color color;
    float intensity;
    Position position;  // Point/Spot only
    Direction direction; // Directional/Spot only
    float range;        // Point/Spot attenuation range
    float spotInnerAngle, spotOuterAngle; // Spot only
};
```

---

## vde::InputHandler

**Header**: `<vde/api/InputHandler.h>`

Abstract interface for handling keyboard, mouse, and gamepad input. Subclass and attach to Game or Scene.

### Virtual Methods

#### Keyboard

| Method | Description |
|--------|-------------|
| `virtual void onKeyPress(int key)` | Key pressed |
| `virtual void onKeyRelease(int key)` | Key released |
| `virtual void onKeyRepeat(int key)` | Key held (repeat) |
| `virtual void onCharInput(unsigned int codepoint)` | Character input (text entry) |

#### Mouse

| Method | Description |
|--------|-------------|
| `virtual void onMouseButtonPress(int button, double x, double y)` | Mouse button pressed |
| `virtual void onMouseButtonRelease(int button, double x, double y)` | Mouse button released |
| `virtual void onMouseMove(double x, double y)` | Mouse moved |
| `virtual void onMouseScroll(double xOffset, double yOffset)` | Mouse scroll |
| `virtual void onMouseEnter()` | Mouse entered window |
| `virtual void onMouseLeave()` | Mouse left window |

#### Gamepad

| Method | Description |
|--------|-------------|
| `virtual void onGamepadConnect(int gamepadId, const char* name)` | Gamepad connected |
| `virtual void onGamepadDisconnect(int gamepadId)` | Gamepad disconnected |
| `virtual void onGamepadButtonPress(int gamepadId, int button)` | Gamepad button pressed |
| `virtual void onGamepadButtonRelease(int gamepadId, int button)` | Gamepad button released |
| `virtual void onGamepadAxis(int gamepadId, int axis, float value)` | Gamepad axis changed |

### Query Methods (Polling)

| Method | Description |
|--------|-------------|
| `bool isKeyPressed(int key) const` | Check if key is pressed |
| `bool isMouseButtonPressed(int button) const` | Check if mouse button is pressed |
| `void getMousePosition(double& x, double& y) const` | Get mouse position |
| `bool isGamepadConnected(int gamepadId) const` | Check if gamepad is connected |
| `bool isGamepadButtonPressed(int gamepadId, int button) const` | Check if gamepad button is pressed |
| `float getGamepadAxis(int gamepadId, int axis) const` | Get gamepad axis value (-1 to 1 for sticks, 0 to 1 for triggers) |
| `float getDeadZone() const` | Get axis dead zone threshold |
| `void setDeadZone(float deadZone)` | Set axis dead zone threshold (default 0.1) |

### Constants

Key, mouse button, and gamepad constants are defined in `<vde/api/KeyCodes.h>`:

**Keyboard**: `KEY_A`-`KEY_Z`, `KEY_0`-`KEY_9`, `KEY_SPACE`, `KEY_ESCAPE`, `KEY_ENTER`, arrow keys, function keys, etc.  
**Mouse**: `MOUSE_BUTTON_LEFT`, `MOUSE_BUTTON_RIGHT`, `MOUSE_BUTTON_MIDDLE`  
**Gamepads**: `JOYSTICK_1`-`JOYSTICK_16` (slots), `GAMEPAD_BUTTON_A/B/X/Y`, `GAMEPAD_BUTTON_LEFT/RIGHT_BUMPER`, `GAMEPAD_BUTTON_DPAD_*`, `GAMEPAD_AXIS_LEFT_X/Y`, `GAMEPAD_AXIS_RIGHT_X/Y`, `GAMEPAD_AXIS_LEFT/RIGHT_TRIGGER`

### Notes

- Gamepad input uses GLFW's standardized gamepad mapping (Xbox/PlayStation layout)
- Dead zone is applied to analog axes (values below threshold report as 0.0)
- State is tracked internally for polling methods
- Multiple gamepads (up to 16) are supported independently

---

## vde::InputActionMap

**Header**: `<vde/api/InputActionMap.h>` (also included via `GameAPI.h`)

Higher-level input-action mapping that translates keyboard and gamepad input into named gameplay actions.

### Core Concepts

| Type | Description |
|------|-------------|
| `InputActionBinding` | One physical binding: keyboard key, gamepad button, or thresholded gamepad axis direction |
| `InputAction` | Serializable action definition with a name and one or more bindings |
| `InputActionMap` | Runtime state tracker for named actions with held/pressed/released queries |

### Binding Methods

| Method | Description |
|--------|-------------|
| `void addAction(const std::string& name)` | Register an action name without bindings yet |
| `void addBinding(const std::string& name, const InputActionBinding& binding)` | Append one keyboard/gamepad binding to an action |
| `void setBindings(const std::string& name, const std::vector<InputActionBinding>& bindings)` | Replace all bindings for an action |
| `void clearBindings(const std::string& name)` | Remove only the bindings for one action |
| `std::vector<InputAction> getActions() const` | Enumerate current action definitions |

### Event Forwarding

| Method | Description |
|--------|-------------|
| `void handleKeyPress(int key)` | Call from `InputHandler::onKeyPress()` |
| `void handleKeyRelease(int key)` | Call from `InputHandler::onKeyRelease()` |
| `void handleGamepadButtonPress(int gamepadId, int button)` | Call from `InputHandler::onGamepadButtonPress()` |
| `void handleGamepadButtonRelease(int gamepadId, int button)` | Call from `InputHandler::onGamepadButtonRelease()` |
| `void handleGamepadAxis(int gamepadId, int axis, float value)` | Call from `InputHandler::onGamepadAxis()` for thresholded axis actions |
| `void advanceFrame()` | Clear edge-trigger flags after a frame/update tick |

### Query Methods

| Method | Description |
|--------|-------------|
| `bool isPressed(const std::string& name) const` | Returns `true` if the action became active this frame |
| `bool isHeld(const std::string& name) const` | Returns `true` while any bound source is active |
| `bool isReleased(const std::string& name) const` | Returns `true` if the action became inactive this frame |
| `bool consumePressed(const std::string& name)` | Returns `true` once, then clears the pressed edge |
| `bool consumeReleased(const std::string& name)` | Returns `true` once, then clears the released edge |

### Persistence

| Method | Description |
|--------|-------------|
| `bool saveBindings(const std::string& storageKey) const` | Serialize bindings through `StorageManager` |
| `bool loadBindings(const std::string& storageKey)` | Restore bindings from `StorageManager` |

### Notes

- Multiple keyboard and gamepad sources can drive the same named action.
- Axis bindings are digital thresholds layered on top of the engine's dead-zone filtered `onGamepadAxis()` values.
- `InputActionMap` is the action-layer API; `KeyStateTracker` remains the lighter-weight helper for simple held/one-shot key mappings.
- See `examples/input_actions_demo` for a runnable action-map example with persistence and preset swapping.

---

## vde::KeyStateTracker

**Header**: `<vde/api/KeyStateTracker.h>` (also included via `GameAPI.h`)

Utility class that maps key codes to named actions, eliminating per-key boolean state tracking.

### Binding Methods

| Method | Description |
|--------|-------------|
| `void bindHeld(int keyCode, const std::string& name)` | Bind key to a held (continuous) action |
| `void bindOneShot(int keyCode, const std::string& name)` | Bind key to a one-shot (consume-once) action |

### Event Forwarding

| Method | Description |
|--------|-------------|
| `void handlePress(int key)` | Call from `onKeyPress()` |
| `void handleRelease(int key)` | Call from `onKeyRelease()` |

### Query Methods

| Method | Description |
|--------|-------------|
| `bool isHeld(const std::string& name) const` | Returns `true` every frame the key is down |
| `bool consume(const std::string& name)` | Returns `true` once per press, then `false` until re-pressed |

### Notes

- Multiple keys can be bound to the same action name (e.g., `KEY_LEFT` and `KEY_A` both mapped to `"left"`)
- `isHeld()` returns `true` for held bindings only; `consume()` returns `true` for one-shot bindings only

---

## vde::ResourceManager

**Header**: `<vde/api/ResourceManager.h>`

Global resource cache with automatic deduplication using weak references.

### Methods

| Method | Description |
|--------|-------------|
| `template<T> ResourcePtr<T> load(const std::string& path)` | Load or retrieve cached resource |
| `template<T> ResourcePtr<T> add(const std::string& key, ResourcePtr<T>)` | Add pre-created resource (weak cache — expires when external refs drop) |
| `template<T> ResourcePtr<T> addPersistent(const std::string& key, ResourcePtr<T>)` | Add with strong cache — survives until `remove()` or `clear()` |
| `template<T> ResourcePtr<T> get(const std::string& path)` | Get cached resource |
| `bool has(const std::string& path) const` | Check if resource is cached |
| `void remove(const std::string& path)` | Remove from cache |
| `void clear()` | Clear all cached resources |
| `size_t getCachedCount() const` | Number of cached resources |

---

## vde::Scheduler

**Header**: `<vde/api/Scheduler.h>`

Task-graph scheduler that manages per-frame execution order. Tasks are topologically sorted with phase-based tiebreaking.

### Task Phases

```cpp
enum class TaskPhase : uint8_t {
    Input = 0,        // Input processing
    GameLogic = 1,    // Scene update / game logic
    Audio = 2,        // Audio processing
    Physics = 3,      // Physics simulation
    PostPhysics = 4,  // Post-physics sync
    PreRender = 5,    // Camera apply, lights, UBO writes
    Render = 6        // Vulkan command recording
};
```

### Methods

| Method | Description |
|--------|-------------|
| `TaskId addTask(const TaskDescriptor&)` | Add a task (returns unique ID) |
| `void removeTask(TaskId)` | Remove a task |
| `void clear()` | Remove all tasks |
| `void execute()` | Execute all tasks in sorted order |
| `size_t getTaskCount() const` | Number of registered tasks |
| `bool hasTask(TaskId) const` | Check task existence |
| `std::string getTaskName(TaskId) const` | Get task name |
| `const vector<TaskId>& getLastExecutionOrder() const` | Execution order from last run |
| `void setWorkerThreadCount(size_t)` | Set parallel worker threads (0 = single-threaded) |
| `size_t getWorkerThreadCount() const` | Get worker thread count |

### TaskDescriptor

```cpp
struct TaskDescriptor {
    std::string name;                        // Human-readable name
    TaskPhase phase = TaskPhase::GameLogic;  // Execution phase (tiebreaker)
    std::function<void()> work;              // Work function
    std::vector<TaskId> dependsOn;           // Dependencies
    bool mainThreadOnly = true;              // Must run on main thread
};
```

---

## vde::SceneGroup

**Header**: `<vde/api/SceneGroup.h>`

Describes a set of scenes active simultaneously for multi-scene rendering.

### Factories

```cpp
// Simple group (all scenes get fullWindow viewport)
auto group = SceneGroup::create("gameplay", {"world", "hud", "minimap"});

// With explicit viewport layout for split-screen
auto group = SceneGroup::createWithViewports("splitscreen", {
    {"player1", ViewportRect::leftHalf()},
    {"player2", ViewportRect::rightHalf()},
});
```

### SceneGroupEntry

```cpp
struct SceneGroupEntry {
    std::string sceneName;
    ViewportRect viewport = ViewportRect::fullWindow();
};
```

---

## vde::ViewportRect

**Header**: `<vde/api/ViewportRect.h>`

Normalized viewport rectangle for split-screen rendering (origin top-left, [0,1] range).

### Fields

| Field | Description |
|-------|-------------|
| `float x, y` | Top-left corner (normalized) |
| `float width, height` | Size (normalized) |

### Static Factories

| Factory | Description |
|---------|-------------|
| `fullWindow()` | `{0, 0, 1, 1}` — entire window |
| `topLeft()` | `{0, 0, 0.5, 0.5}` |
| `topRight()` | `{0.5, 0, 0.5, 0.5}` |
| `bottomLeft()` | `{0, 0.5, 0.5, 0.5}` |
| `bottomRight()` | `{0.5, 0.5, 0.5, 0.5}` |
| `leftHalf()` | `{0, 0, 0.5, 1}` |
| `rightHalf()` | `{0.5, 0, 0.5, 1}` |
| `topHalf()` | `{0, 0, 1, 0.5}` |
| `bottomHalf()` | `{0, 0.5, 1, 0.5}` |

### Methods

| Method | Description |
|--------|-------------|
| `bool contains(float x, float y) const` | Hit-test normalized point |
| `VkViewport toVkViewport(uint32_t w, uint32_t h) const` | Convert to Vulkan viewport |
| `VkRect2D toVkScissor(uint32_t w, uint32_t h) const` | Convert to Vulkan scissor |
| `float getAspectRatio(uint32_t w, uint32_t h) const` | Compute pixel aspect ratio |

---

## vde::AudioEvent

**Header**: `<vde/api/AudioEvent.h>`

Describes an audio action queued from game logic and processed in the Audio phase.

### Types

```cpp
enum class AudioEventType : uint8_t {
    PlaySFX, PlaySFXAt, PlayMusic,
    StopSound, StopAll, PauseSound, ResumeSound, SetVolume
};
```

### Fields

| Field | Description |
|-------|-------------|
| `AudioEventType type` | Event type |
| `shared_ptr<AudioClip> clip` | Audio clip (for Play events) |
| `float volume, pitch` | Volume and pitch multipliers |
| `bool loop` | Loop flag |
| `float x, y, z` | 3D position (for PlaySFXAt) |
| `uint32_t soundId` | Sound ID (for Stop/Pause/Resume) |

### Factory Helpers

```cpp
AudioEvent::playSFX(clip, volume, pitch, loop);
AudioEvent::playSFXAt(clip, x, y, z, volume, pitch);
AudioEvent::playMusic(clip, volume, loop, fadeTime);
AudioEvent::stopSound(soundId, fadeTime);
AudioEvent::stopAll();
```

---

## vde::AudioManager

**Header**: `<vde/api/AudioManager.h>`

Singleton audio system using miniaudio. Supports music, SFX, 3D spatial audio, and volume mixing.

### Core

| Method | Description |
|--------|-------------|
| `static AudioManager& getInstance()` | Get singleton |
| `bool initialize(const AudioSettings&)` | Initialize audio engine |
| `void shutdown()` | Shutdown audio |
| `void update(float dt)` | Per-frame update |
| `bool isInitialized() const` | Check initialization |

### Playback

| Method | Description |
|--------|-------------|
| `uint32_t playSFX(shared_ptr<AudioClip>, volume, pitch, loop)` | Play sound effect |
| `uint32_t playMusic(shared_ptr<AudioClip>, volume, loop, fadeIn)` | Play music |
| `void stopSound(uint32_t id, float fadeOut)` | Stop a sound |
| `void stopAll()` | Stop all sounds |
| `void stopAllMusic()` | Stop all music |
| `void stopAllSFX()` | Stop all SFX |
| `void pauseSound(uint32_t id)` | Pause a sound |
| `void resumeSound(uint32_t id)` | Resume a sound |
| `bool isPlaying(uint32_t id) const` | Check if sound is playing |

### Volume & Mute

| Method | Description |
|--------|-------------|
| `void setMasterVolume(float)` | Set master volume (0-1) |
| `void setMusicVolume(float)` | Set music volume |
| `void setSFXVolume(float)` | Set SFX volume |
| `void setMuted(bool)` | Mute/unmute all |

### 3D Audio

| Method | Description |
|--------|-------------|
| `void setSoundPosition(uint32_t id, float x, float y, float z)` | Set sound position |
| `void setListenerPosition(float x, float y, float z)` | Set listener position |
| `void setListenerOrientation(float fx, fy, fz, ux, uy, uz)` | Set listener direction |

---

## vde::AudioClip

**Header**: `<vde/api/AudioClip.h>`

Audio resource for loading WAV, MP3, OGG, and FLAC files.

| Method | Description |
|--------|-------------|
| `bool loadFromFile(const std::string& path)` | Load audio data |
| `void setStreaming(bool)` | Enable streaming for large files |
| `bool isStreaming() const` | Check streaming state |
| `bool isLoaded() const` | Check if data is loaded |

---

## vde::PhysicsScene

**Header**: `<vde/api/PhysicsScene.h>`

2D physics simulation with fixed-timestep accumulator, AABB collision detection, and impulse-based resolution. Uses pimpl for header isolation.

### Body Management

| Method | Description |
|--------|-------------|
| `PhysicsBodyId createBody(const PhysicsBodyDef&)` | Create a physics body |
| `void destroyBody(PhysicsBodyId)` | Destroy a body |
| `PhysicsBodyState getBodyState(PhysicsBodyId) const` | Get body state |
| `PhysicsBodyDef getBodyDef(PhysicsBodyId) const` | Get body definition |
| `bool hasBody(PhysicsBodyId) const` | Check body existence |

### Forces & Velocity

| Method | Description |
|--------|-------------|
| `void applyForce(PhysicsBodyId, const glm::vec2&)` | Apply force (accumulated) |
| `void applyImpulse(PhysicsBodyId, const glm::vec2&)` | Apply instant impulse |
| `void setLinearVelocity(PhysicsBodyId, const glm::vec2&)` | Set velocity directly |
| `void setBodyPosition(PhysicsBodyId, const glm::vec2&)` | Set position directly |

### Simulation

| Method | Description |
|--------|-------------|
| `void step(float dt)` | Step simulation (fixed-timestep accumulator) |
| `float getInterpolationAlpha() const` | Get rendering interpolation alpha [0,1) |
| `int getLastStepCount() const` | Sub-steps taken in last step() |

### Collision Callbacks

| Method | Description |
|--------|-------------|
| `void setOnCollisionBegin(CollisionCallback)` | Global collision begin |
| `void setOnCollisionEnd(CollisionCallback)` | Global collision end |
| `void setBodyOnCollisionBegin(PhysicsBodyId, CollisionCallback)` | Per-body begin |
| `void setBodyOnCollisionEnd(PhysicsBodyId, CollisionCallback)` | Per-body end |

### Raycast & Spatial Queries

| Method | Description |
|--------|-------------|
| `bool raycast(origin, direction, maxDist, outHit) const` | Cast ray, get closest hit |
| `vector<PhysicsBodyId> queryAABB(min, max) const` | Get bodies in AABB region |

### Queries

| Method | Description |
|--------|-------------|
| `size_t getBodyCount() const` | Total body count |
| `size_t getActiveBodyCount() const` | Active body count |
| `void setGravity(const glm::vec2&)` | Set gravity |
| `glm::vec2 getGravity() const` | Get gravity |

---

## vde::PhysicsEntity

**Header**: `<vde/api/PhysicsEntity.h>`

Mixin class binding a visual entity to a physics body with automatic transform sync and interpolation.

### Methods

| Method | Description |
|--------|-------------|
| `PhysicsBodyId createPhysicsBody(const PhysicsBodyDef&)` | Create physics body in scene |
| `PhysicsBodyId getPhysicsBodyId() const` | Get body ID |
| `PhysicsBodyState getPhysicsState() const` | Get current body state |
| `void applyForce(const glm::vec2&)` | Apply force |
| `void applyImpulse(const glm::vec2&)` | Apply impulse |
| `void setLinearVelocity(const glm::vec2&)` | Set velocity |
| `void syncFromPhysics(float alpha)` | Copy interpolated physics position to entity |
| `void syncToPhysics()` | Copy entity position to physics body |
| `void setAutoSync(bool)` | Enable/disable automatic PostPhysics sync |
| `bool getAutoSync() const` | Check auto-sync state |

### Derived Classes

| Class | Description |
|-------|-------------|
| `PhysicsSpriteEntity` | SpriteEntity + PhysicsEntity (2D sprite driven by physics) |
| `PhysicsMeshEntity` | MeshEntity + PhysicsEntity (3D mesh driven by physics) |

---

## vde::ThreadPool

**Header**: `<vde/api/ThreadPool.h>`

Fixed-size thread pool for parallel task execution. Used by Scheduler.

### Methods

| Method | Description |
|--------|-------------|
| `explicit ThreadPool(size_t count = 0)` | Create pool (0 = inline execution) |
| `std::future<void> submit(std::function<void()>)` | Submit task |
| `void waitAll()` | Block until all tasks complete |
| `size_t getThreadCount() const` | Get worker thread count |
| `vector<thread::id> getWorkerThreadIds() const` | Get worker thread IDs |

---

## Physics Types

**Header**: `<vde/api/PhysicsTypes.h>`

### PhysicsConfig

```cpp
struct PhysicsConfig {
    float fixedTimestep = 1.0f / 60.0f;  // Fixed step (seconds)
    glm::vec2 gravity = {0.0f, -9.81f};  // Gravity vector
    int maxSubSteps = 8;                 // Spiral-of-death cap
    int iterations = 4;                  // Solver iterations
};
```

### PhysicsBodyDef

```cpp
struct PhysicsBodyDef {
    PhysicsBodyType type;    // Static, Dynamic, Kinematic
    PhysicsShape shape;      // Box, Circle, Sphere, Capsule
    glm::vec2 position;
    float rotation;
    glm::vec2 extents;       // Half-extents (box) or {radius, 0} (circle)
    float mass, friction, restitution;
    float linearDamping;     // Decay rate in 1/s (v *= 1/(1+d*dt) per step); negative values are clamped to 0
    bool isSensor;           // Triggers callbacks but no collision response

    // Factory methods
    static PhysicsBodyDef dynamicBox(glm::vec2 pos, glm::vec2 extents, float mass);
    static PhysicsBodyDef dynamicCircle(glm::vec2 pos, float radius, float mass);
    static PhysicsBodyDef staticBox(glm::vec2 pos, glm::vec2 extents);
    static PhysicsBodyDef kinematicBox(glm::vec2 pos, glm::vec2 extents);
};
```

### PhysicsBodyState

```cpp
struct PhysicsBodyState {
    glm::vec2 position;
    float rotation;
    glm::vec2 velocity;
    bool isAwake;
};
```

### CollisionEvent & RaycastHit

```cpp
struct CollisionEvent {
    PhysicsBodyId bodyA, bodyB;
    glm::vec2 contactPoint, normal;
    float depth;
};

struct RaycastHit {
    PhysicsBodyId bodyId;
    glm::vec2 point, normal;
    float distance;
};
```

---

## vde::Transition

**Header**: `<vde/api/Transition.h>`

Base class for screen transition effects. Subclass to create custom transitions.

### Methods (Virtual)

| Method | Description |
|--------|-------------|
| `string getName() const` | Human-readable name (pure virtual) |
| `string getFragmentShaderPath() const` | Path to fragment shader (pure virtual) |
| `string getVertexShaderPath() const` | Path to vertex shader (default: fullscreen triangle) |
| `void update(const TransitionUpdateContext&)` | Per-frame logic hook |
| `void onStart()` | Called when transition begins |
| `void onComplete()` | Called when transition finishes |

### Built-in Transitions

| Class | Description |
|-------|-------------|
| `FadeTransition` | Cross-fade between source and destination |
| `WipeTransition(TransitionDirection)` | Directional edge wipe |
| `CircleRevealTransition` | Expanding circle from center |
| `BlockFallTransition` | Freezes source scene; destination revealed as falling blocks |

### TransitionDirection

```cpp
enum class TransitionDirection { Left, Right, Up, Down, Center };
```

### TransitionUniforms

```cpp
struct TransitionUniforms {
    float progress;    // 0.0 → 1.0
    float direction;   // Encoded TransitionDirection (float cast)
    float param0;      // Effect-specific parameter
    float param1;      // Effect-specific parameter
};
```

---

## vde::TransitionManager

**Header**: `<vde/api/TransitionManager.h>` (engine-internal)

Manages transition lifecycle, offscreen render targets, and compositing. Owned by `Game`; users interact via `Game::transitionToScene()` / `Game::transitionToSceneGroup()`.

### Methods

| Method | Description |
|--------|-------------|
| `void start(unique_ptr<Transition>, float duration, function<void()> onComplete)` | Begin a transition |
| `void update(float deltaTime)` | Advance transition progress |
| `bool isActive() const` | True while transitioning |
| `void cancel()` | Cancel immediately (callback not fired) |
| `float getProgress() const` | Current progress [0, 1] |
| `void recreateRenderTargets(uint32_t w, uint32_t h)` | Resize offscreen targets |
| `void renderComposite(VkCommandBuffer cmd)` | Draw composite to current render pass |

---

## vde::OffscreenRenderTarget

**Header**: `<vde/OffscreenRenderTarget.h>`

RAII wrapper for a Vulkan offscreen render target (color + depth).

### Methods

| Method | Description |
|--------|-------------|
| `void create(VulkanContext*, VkRenderPass renderPass, uint32_t w, uint32_t h)` | Create render target |
| `void recreate(uint32_t w, uint32_t h)` | Resize to new dimensions |
| `void destroy()` | Release Vulkan resources |
| `VkFramebuffer getFramebuffer() const` | Framebuffer handle |
| `VkImageView getColorImageView() const` | Color attachment view (for sampling) |
| `VkSampler getSampler() const` | Texture sampler |
| `bool isValid() const` | True if created successfully |

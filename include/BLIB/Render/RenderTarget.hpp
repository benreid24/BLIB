#ifndef BLIB_RENDER_RENDERTARGET_HPP
#define BLIB_RENDER_RENDERTARGET_HPP

#include <BLIB/Cameras/Camera.hpp>
#include <BLIB/Cameras/OverlayCamera.hpp>
#include <BLIB/Render/Color.hpp>
#include <BLIB/Render/Graph/AssetPool.hpp>
#include <BLIB/Render/Graph/Assets/FramebufferAsset.hpp>
#include <BLIB/Render/Graph/RenderGraph.hpp>
#include <BLIB/Render/Overlays/Overlay.hpp>
#include <BLIB/Render/Resources/SceneRef.hpp>
#include <BLIB/Render/Scenes/Scene.hpp>
#include <BLIB/Render/Vulkan/Image.hpp>
#include <BLIB/Render/Vulkan/PerFrame.hpp>
#include <BLIB/Util/NonCopyable.hpp>
#include <BLIB/Vulkan.hpp>
#include <list>
#include <memory>
#include <mutex>
#include <stack>
#include <utility>
#include <vector>

namespace bl
{
namespace rc
{
class Renderer;

class RenderTarget : private util::NonCopyable {
public:
    /**
     * @brief Destroys the render target
     */
    virtual ~RenderTarget();

    /**
     * @brief Creates a new scene on top the Observer's scene stack and returns it
     *
     * @tparam TScene The type of scene to create
     * @tparam TArgs Argument types to the scene's constructor
     * @param args Arguments to the scene's constructor
     * @return The newly created, now active, scene
     */
    template<typename TScene, typename... TArgs>
    SceneRef pushScene(TArgs&&... args);

    /**
     * @brief Pushes an existing scene onto the Observer's scene stack
     *
     * @param scene The scene to make active
     */
    void pushScene(SceneRef scene);

    /**
     * @brief Removes the top scene from the render target's scene stack and returns it. Does not
     * release the scene back into the scene pool
     *
     * @return The scene that was removed
     */
    SceneRef popSceneNoRelease();

    /**
     * @brief Removes and releases the current active scene to the scene pool
     */
    void popScene();

    /**
     * @brief Removes a specific scene from the scene stack
     *
     * @param scene The scene to remove
     */
    void removeScene(Scene* scene);

    /**
     * @brief Removes all scenes from the render target
     */
    void clearScenes();

    /**
     * @brief Creates a new Overlay for the current scene for this Observer. Replaces the existing
     *        Overlay if one was present
     *
     * @return A pointer to the new Overlay
     */
    Overlay* createSceneOverlay();

    /**
     * @brief Returns the current overlay, creating a new one if necessary
     *
     * @return A pointer to the new Overlay
     */
    Overlay* getOrCreateSceneOverlay();

    /**
     * @brief Returns the current Overlay. Will be nullptr if one has not been created
     */
    Overlay* getCurrentOverlay();

    /**
     * @brief Returns the current scene of the render target. May be nullptr
     */
    Scene* getCurrentScene();

    /**
     * @brief Returns the number of scenes in this render target's scene stack
     */
    std::size_t sceneCount() const;

    /**
     * @brief Returns whether or not this render target has an active scene
     */
    bool hasScene() const;

    /**
     * @brief Replaces the camera to render the current scene with
     *
     * @tparam TCamera The type of camera to install
     * @tparam ...TArgs Argument types to the camera's constructor
     * @param ...args Arguments to the camera's constructor
     * @return A pointer to the new camera
     */
    template<typename TCamera, typename... TArgs>
    TCamera* setCamera(TArgs&&... args);

    /**
     * @brief Sets the camera to an existing camera
     *
     * @param cam The new camera to use
     */
    void setCamera(std::unique_ptr<cam::Camera>&& cam);

    /**
     * @brief Returns the current camera. May be nullptr
     */
    cam::Camera* getCurrentCamera();

    /**
     * @brief Returns the current camera and performs a checked cast to the desired type
     *
     * @tparam TCamera The type of camera that is expected
     * @return A pointer to the current camera. May be nullptr
     */
    template<typename TCamera>
    TCamera* getCurrentCamera();

    /**
     * @brief Sets the clear behavior for the render target
     *
     * @param behavior The new clear behavior to use
     */
    void setClearBehavior(rgi::FramebufferAsset::ClearBehavior behavior);

    /**
     * @brief Sets the color to clear the render target's render region to prior to rendering
     *
     * @param color The color to clear with
     */
    void setClearColor(const Color& color);

    /**
     * @brief Returns a raw pointer to the clear values for the render target
     */
    const VkClearValue* getClearColors() const;

    /**
     * @brief Returns the render graph for the current scene. Can be used to add custom steps
     */
    rg::RenderGraph& getRenderGraph();

    /**
     * @brief Transforms the given coordinate from screen space to world space using the current
     *        viewport and camera
     *
     * @param screenPoint The screen space coordinate to transform
     * @return The corresponding world space coordinate
     */
    glm::vec2 transformToWorldSpace(const glm::vec2& screenPoint) const;

    /**
     * @brief Returns the current mouse position in world space
     */
    glm::vec2 getMousePosInWorldSpace() const;

    /**
     * @brief Transforms the given coordinate from screen space to overlay space using the current
     *        viewport and camera
     *
     * @param screenPoint The screen space coordinate to transform
     * @return The corresponding overlay space coordinate
     */
    glm::vec2 transformToOverlaySpace(const glm::vec2& screenPoint) const;

    /**
     * @brief Returns the current mouse position in overlay space
     */
    glm::vec2 getMousePosInOverlaySpace() const;

    /**
     * @brief Returns the normalized direction for the 3d ray originating from the given viewport local point
     *
     * @param screenPoint The viewport local point to cast from
     * @return The normalized direction vector
     */
    glm::vec3 getRayDirection(const glm::vec2& viewportPoint) const;

    /**
     * @brief Returns the normalized direction for the 3d ray originating from the given screen point
     *
     * @param screenPoint The screen point to cast from
     * @return The normalized direction vector
     */
    glm::vec3 getRayDirectionFromScreen(const glm::vec2& screenPoint) const;

    /**
     * @brief Returns the size of the observers render region in pixels
     */
    glm::u32vec2 getRegionSize() const;

    /**
     * @brief Returns the scissor of the render target
     */
    const VkRect2D& getScissor() const;

    /**
     * @brief Returns the asset pool used by the render graph of this render target
     */
    rg::AssetPool& getAssetPool();

    /**
     * @brief Returns the resource pool for shader resources used by this render target
     */
    sr::ShaderResourceStore& getShaderResources();

    /**
     * @brief Returns the descriptor set cache for the given scene
     *
     * @param scene The scene to get the cache for
     * @return A pointer to the cache, or nullptr if the scene is not present
     */
    ds::DescriptorSetInstanceCache* getDescriptorSetCache(Scene* scene);

    /**
     * @brief Provides direct access to the descriptor set of the given type. Creates it if not
     *        already created. May be slow, cache the result
     *
     * @tparam T The descriptor set type to fetch or create
     * @param scene The scene to get the descriptor set for
     * @return The descriptor set of the given type
     */
    template<typename T>
    T* getDescriptorSet(Scene* scene);

    /**
     * @brief Initializes the pipeline instance for the given pipeline id
     *
     * @param scene The scene to get the descriptor sets from
     * @param pipelineId The id of the pipeline to fetch and create the instance for
     * @param descriptorFamily The descriptor set family to use for the instance
     * @param instance The instance to populate with pipeline and descriptor sets
     */
    void initPipelineInstance(
        Scene*                scene,
        std::uint32_t         pipelineId,
        unsigned int          descriptorFamily,
        vk::PipelineInstance& instance
    );

    /**
     * @brief Returns the current viewport of the render target
     */
    const VkViewport& getViewport() const { return viewport; }

    /**
     * @brief Returns the overlay camera for this render target
     */
    cam::OverlayCamera& getOverlayCamera() { return overlayCamera; }

protected:
    struct SceneInstance {
        SceneRef                                      scene;
        SceneRef                                      overlayRef;
        Overlay*                                      overlay;
        std::optional<ds::DescriptorSetInstanceCache> overlayDescriptorCache;
        rg::RenderGraph                               graph;
        ds::DescriptorSetInstanceCache                descriptorCache;
        std::uint32_t                                 observerIndex;
        std::uint32_t                                 overlayIndex;
        std::unique_ptr<cam::Camera>                  sceneCamera;
        cam::Camera*                                  effectiveCamera;

        SceneInstance(engine::Engine& e, Renderer& r, RenderTarget* owner, rg::AssetPool& pool, SceneRef s);
        void cleanup();
    };

    const bool                     isRenderTexture;
    engine::Engine&                engine;
    Renderer&                      renderer;
    rg::AssetPool                  graphAssets;
    ds::DescriptorSetFactoryCache& descriptorFactories;
    sr::ShaderResourceStore        shaderResources;
    bool                           resourcesFreed;
    VkViewport                     viewport;
    VkRect2D                       scissor;
    std::list<SceneInstance>       scenes;
    VkClearValue                   clearColors[2];
    cam::OverlayCamera             overlayCamera;
    rgi::FramebufferAsset*         renderingTo;

    RenderTarget(engine::Engine& engine, Renderer& renderer, rg::AssetFactory& factory, bool isRenderTexture);
    void copyDataFromSources();
    void updateDescriptorsAndQueueTransfers();
    void syncSceneObjects();
    void update(float dt);
    void resetAssets();

    void renderScene(VkCommandBuffer commandBuffer);

    void init();
    void cleanup();
    void onSceneAdd();
    void onSceneChange();

    friend class Renderer;
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

inline std::size_t RenderTarget::sceneCount() const { return scenes.size(); }

inline bool RenderTarget::hasScene() const { return !scenes.empty(); }

inline Scene* RenderTarget::getCurrentScene() { return !scenes.empty() ? scenes.back().scene.get() : nullptr; }

template<typename TCamera, typename... TArgs>
TCamera* RenderTarget::setCamera(TArgs&&... args) {
    if (hasScene()) {
        if (dynamic_cast<Overlay*>(scenes.back().scene.get())) {
            BL_LOG_WARN << "Setting a custom camera for an Overlay scene will most likely have unexpected results";
        }

        TCamera* cam = new TCamera(std::forward<TArgs>(args)...);
        scenes.back().scene->setDefaultNearAndFarPlanes(*cam);
        scenes.back().sceneCamera.reset(cam);
        scenes.back().effectiveCamera = cam;
        return cam;
    }

    BL_LOG_ERROR << "Tried to set camera for render target with no current scene";
    return nullptr;
}

template<typename TCamera>
TCamera* RenderTarget::getCurrentCamera() {
    if (hasScene()) {
        TCamera* camera = dynamic_cast<TCamera*>(scenes.back().effectiveCamera);
        if (!camera) { BL_LOG_WARN << "Could not convert current camera to type: " << typeid(TCamera).name(); }
        return camera;
    }

    BL_LOG_WARN << "Tried to retrieve current camera without a scene";
    return nullptr;
}

inline cam::Camera* RenderTarget::getCurrentCamera() {
    if (hasScene()) { return scenes.back().effectiveCamera; }

    BL_LOG_WARN << "Tried to retrieve current camera without a scene";
    return nullptr;
}

inline rg::RenderGraph& RenderTarget::getRenderGraph() { return scenes.back().graph; }

inline const VkClearValue* RenderTarget::getClearColors() const { return clearColors; }

inline glm::u32vec2 RenderTarget::getRegionSize() const { return {scissor.extent.width, scissor.extent.height}; }

inline const VkRect2D& RenderTarget::getScissor() const { return scissor; }

inline rg::AssetPool& RenderTarget::getAssetPool() { return graphAssets; }

inline sr::ShaderResourceStore& RenderTarget::getShaderResources() { return shaderResources; }

template<typename T>
T* RenderTarget::getDescriptorSet(Scene* scene) {
    auto* descriptorSets = getDescriptorSetCache(scene);
    if (!descriptorSets) {
        BL_LOG_ERROR << "Failed to get descriptor set cache for scene. RenderTarget does not render it";
        return nullptr;
    }

    T* set = descriptorSets->getDescriptorSet<T>();
    if (set) { return set; }

    ds::DescriptorSetFactory* factory = descriptorFactories.getFactoryThatMakes<T>();
    if (!factory) { throw std::runtime_error("Failed to find descriptor set"); }

    return static_cast<T*>(descriptorSets->getDescriptorSet(factory));
}

} // namespace rc
} // namespace bl

#endif

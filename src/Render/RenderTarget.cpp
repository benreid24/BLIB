#include <BLIB/Render/RenderTarget.hpp>

#include <BLIB/Cameras/2D/Camera2D.hpp>
#include <BLIB/Cameras/3D/Camera3D.hpp>
#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Render/Graph/AssetTags.hpp>
#include <BLIB/Render/Graph/Assets/DepthBuffer.hpp>
#include <BLIB/Render/Graph/Assets/SceneAsset.hpp>
#include <BLIB/Render/Graph/Tasks/RenderOverlayTask.hpp>
#include <BLIB/Render/Renderer.hpp>
#include <BLIB/Render/Scenes/Scene2D.hpp>
#include <BLIB/Render/ShaderResources/CameraBufferShaderResource.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace bl
{
namespace rc
{
RenderTarget::SceneInstance::SceneInstance(
    engine::Engine& e,
    Renderer&       r,
    RenderTarget*   owner,
    rg::AssetPool&  pool,
    SceneRef        s
)
: scene(s)
, overlay(nullptr)
, graph(e, r, pool, owner, s.get())
, descriptorCache(
      ds::InitContext{
          e,
          r,
          *owner,
          *s.get(),
          r.getGlobalShaderResources(),
          owner->getShaderResources(),
          s->getShaderResources()
      }
  )
, observerIndex(0)
, overlayIndex(0) {}

void RenderTarget::SceneInstance::cleanup() {
    if (scene) { scene->unregisterObserver(observerIndex); }
    if (overlay) { overlay->unregisterObserver(observerIndex); }
}

RenderTarget::RenderTarget(engine::Engine& e, Renderer& r, rg::AssetFactory& f, bool rt)
: isRenderTexture(rt)
, engine(e)
, renderer(r)
, graphAssets(f, this)
, descriptorFactories(renderer.descriptorFactoryCache())
, shaderResources(e, *this)
, resourcesFreed(false)
, renderingTo(nullptr) {
    viewport.minDepth = 0.f;
    viewport.maxDepth = 1.f;

    clearColors[0].color        = {{0.f, 0.f, 0.f, 1.f}};
    clearColors[1].depthStencil = {1.f, 0};
}

void RenderTarget::init() {
    graphAssets.putAsset<rgi::DepthBuffer>();
    shaderResources.getShaderResourceWithKey(sri::CameraBufferKey, *this);
}

RenderTarget::~RenderTarget() {
    if (renderer.vulkanState().isInitialized()) { cleanup(); }
}

void RenderTarget::cleanup() {
    if (!resourcesFreed) {
        clearScenes();
        graphAssets.cleanup();
        shaderResources.cleanup();
        resourcesFreed = true;
    }
}

void RenderTarget::update(float dt) {
    if (!scenes.empty()) {
        if (scenes.back().effectiveCamera) { scenes.back().effectiveCamera->update(dt); }
        scenes.back().graph.update(dt);
        overlayCamera.update(dt);
    }
}

void RenderTarget::pushScene(SceneRef s) {
    scenes.emplace_back(engine, renderer, this, graphAssets, s);
    onSceneAdd();
}

Overlay* RenderTarget::createSceneOverlay() {
    if (scenes.empty()) {
        BL_LOG_ERROR << "Tried to create Overlay with no current scene";
        throw std::runtime_error("Tried to create Overlay with no current scene");
    }

    scenes.back().overlayRef   = renderer.scenePool().allocateScene<Overlay>();
    scenes.back().overlay      = static_cast<Overlay*>(scenes.back().overlayRef.get());
    scenes.back().overlayIndex = scenes.back().overlay->registerObserver(this);
    scenes.back().overlayDescriptorCache.emplace(
        ds::InitContext{
            engine,
            engine.renderer(),
            *this,
            *scenes.back().overlay,
            renderer.getGlobalShaderResources(),
            getShaderResources(),
            scenes.back().overlay->getShaderResources()
        }
    );
    graphAssets.replaceAsset<rgi::SceneAsset>(scenes.back().overlay, rg::AssetTags::OverlayInput);
    scenes.back().graph.removeTasks<rgi::RenderOverlayTask>();
    scenes.back().graph.putTask<rgi::RenderOverlayTask>(&scenes.back().overlayIndex);

    return scenes.back().overlay;
}

Overlay* RenderTarget::getOrCreateSceneOverlay() {
    if (scenes.empty()) {
        BL_LOG_ERROR << "Tried to create Overlay with no current scene";
        throw std::runtime_error("Tried to create Overlay with no current scene");
    }

    // if the current scene is an overlay then return that
    Overlay* overlay = dynamic_cast<Overlay*>(scenes.back().scene.get());
    if (overlay) { return overlay; }

    return scenes.back().overlay ? scenes.back().overlay : createSceneOverlay();
}

Overlay* RenderTarget::getCurrentOverlay() {
    if (scenes.empty()) { return nullptr; }

    Overlay* overlay = dynamic_cast<Overlay*>(scenes.back().scene.get());
    if (overlay) { return overlay; }

    return scenes.back().overlay;
}

SceneRef RenderTarget::popSceneNoRelease() {
    SceneRef s = scenes.back().scene;
    scenes.back().cleanup();
    scenes.pop_back();
    onSceneChange();
    return s;
}

void RenderTarget::popScene() {
    scenes.back().cleanup();
    scenes.pop_back();
    onSceneChange();
}

void RenderTarget::removeScene(Scene* scene) {
    if (!scenes.empty() && scenes.back().scene == scene) { popScene(); }
    else {
        std::erase_if(scenes, [scene](SceneInstance& s) {
            if (s.scene.get() == scene) {
                s.cleanup();
                return true;
            }
            else { return false; }
        });
    }
}

void RenderTarget::clearScenes() {
    vkDeviceWaitIdle(renderer.vulkanState().getDevice());
    for (auto& s : scenes) { s.cleanup(); }
    scenes.clear();
}

void RenderTarget::onSceneAdd() {
    scenes.back().observerIndex = scenes.back().scene->registerObserver(this);
    if (dynamic_cast<Overlay*>(scenes.back().scene.get())) { scenes.back().effectiveCamera = &overlayCamera; }
    onSceneChange();
}

void RenderTarget::onSceneChange() {
    if (hasScene()) {
        graphAssets.replaceAsset<rgi::SceneAsset>(scenes.back().scene.get(), rg::AssetTags::SceneInput);
        scenes.back().graph.populate(*scenes.back().scene);
        graphAssets.releaseUnused();
    }
}

void RenderTarget::updateDescriptorsAndQueueTransfers() {
    if (hasScene()) {
        auto& currentScene = scenes.back();

        if (!currentScene.effectiveCamera) {
            if (!dynamic_cast<Overlay*>(currentScene.scene.get())) {
                BL_LOG_WARN << "Scene being rendered before having a camera set. Creating default camera";
            }
            currentScene.sceneCamera = currentScene.scene->createDefaultCamera();
            currentScene.scene->setDefaultNearAndFarPlanes(*currentScene.sceneCamera);
            currentScene.effectiveCamera = currentScene.sceneCamera.get();
        }

        if (currentScene.graph.needsRepopulation()) {
            currentScene.graph.populate(*currentScene.scene);
            if (currentScene.overlay) {
                currentScene.graph.putTask<rgi::RenderOverlayTask>(&currentScene.overlayIndex);
            }
        }

        shaderResources.performTransfers();
        currentScene.descriptorCache.updateDescriptors();
        if (currentScene.overlay) { currentScene.overlayDescriptorCache.value().updateDescriptors(); }
    }
}

void RenderTarget::copyDataFromSources() {
    shaderResources.updateFromSources();
    if (hasScene()) {
        auto& currentScene = scenes.back();
        currentScene.scene->syncShaderResources();
        if (currentScene.overlay) { currentScene.overlay->syncShaderResources(); }
    }
}

void RenderTarget::syncSceneObjects() {
    if (hasScene()) {
        scenes.back().scene->syncObjects();
        if (scenes.back().overlay) { scenes.back().overlay->syncObjects(); }
    }
}

void RenderTarget::setClearColor(const Color& color) {
    clearColors[0].color = {{color.r(), color.g(), color.b(), color.a()}};
}

void RenderTarget::setClearBehavior(rgi::FramebufferAsset::ClearBehavior behavior) {
    renderingTo->setClearBehavior(behavior);
}

glm::vec2 RenderTarget::transformToWorldSpace(const glm::vec2& sp) const {
    const glm::vec2 ndc(
        (sp.x - viewport.x) / viewport.width * 2.f - 1.f,
        (sp.y - viewport.y) / viewport.height * 2.f - 1.f
    );
    glm::mat4 tform(1.f);
    if (hasScene() && scenes.back().effectiveCamera) {
        tform = scenes.back().effectiveCamera->getProjectionMatrix(viewport)
              * scenes.back().effectiveCamera->getViewMatrix();
    }
    tform                  = glm::inverse(tform);
    const glm::vec4 result = tform * glm::vec4(ndc, 0.f, 1.f);
    return {result.x, result.y};
}

glm::vec2 RenderTarget::getMousePosInWorldSpace() const {
    const auto mpos = sf::Mouse::getPosition(renderer.getWindow().getSfWindow());
    return transformToWorldSpace({mpos.x, mpos.y});
}

glm::vec2 RenderTarget::transformToOverlaySpace(const glm::vec2& sp) const {
    const glm::vec2 ndc(
        (sp.x - viewport.x) / viewport.width * 2.f - 1.f,
        (sp.y - viewport.y) / viewport.height * 2.f - 1.f
    );
    cam::OverlayCamera& cam   = const_cast<cam::OverlayCamera&>(overlayCamera);
    glm::mat4           tform = cam.getProjectionMatrix(viewport) * cam.getViewMatrix();
    tform                     = glm::inverse(tform);
    const glm::vec4 result    = tform * glm::vec4(ndc, 0.f, 1.f);
    return {result.x, result.y};
}

glm::vec2 RenderTarget::getMousePosInOverlaySpace() const {
    const auto mpos = sf::Mouse::getPosition(renderer.getWindow().getSfWindow());
    return transformToOverlaySpace({mpos.x, mpos.y});
}

glm::vec3 RenderTarget::getRayDirection(const glm::vec2& vpPos) const {
    if (!hasScene() || !scenes.back().effectiveCamera) {
        BL_LOG_WARN << "Tried to get ray direction with no current scene or camera";
        return cfg::Constants::ForwardDirection;
    }

    cam::Camera3D* cam = dynamic_cast<cam::Camera3D*>(scenes.back().effectiveCamera);
    if (!cam) {
        BL_LOG_WARN << "Tried to get ray direction with a non-3D camera";
        return cfg::Constants::ForwardDirection;
    }

    return cam->getRayDirection(vpPos, {viewport.width, viewport.height});
}

glm::vec3 RenderTarget::getRayDirectionFromScreen(const glm::vec2& screenPos) const {
    const glm::vec2 vpLocal = {screenPos.x - viewport.x, screenPos.y - viewport.y};
    return getRayDirection(vpLocal);
}

void RenderTarget::setCamera(std::unique_ptr<cam::Camera>&& cam) {
    if (hasScene()) {
        scenes.back().sceneCamera     = std::move(cam);
        scenes.back().effectiveCamera = scenes.back().sceneCamera.get();
        scenes.back().scene->setDefaultNearAndFarPlanes(*scenes.back().sceneCamera);
    }
    else { BL_LOG_ERROR << "Tried to set camera for render target with no current scene"; }
}

void RenderTarget::renderScene(VkCommandBuffer commandBuffer) {
    if (hasScene()) {
        auto& currentScene = scenes.back();
#ifdef BLIB_DEBUG
        if (!currentScene.effectiveCamera) {
            BL_LOG_ERROR << "Scene pushed to RenderTarget without calling setCamera()";
        }
#endif

        currentScene.graph.execute(commandBuffer, currentScene.observerIndex, isRenderTexture);
        currentScene.descriptorCache.postSceneRender();
        if (currentScene.overlayDescriptorCache) { currentScene.overlayDescriptorCache->postSceneRender(); }
    }
}

void RenderTarget::resetAssets() { graphAssets.startFrame(); }

ds::DescriptorSetInstanceCache* RenderTarget::getDescriptorSetCache(Scene* scene) {
    for (auto& s : scenes) {
        if (s.scene.get() == scene) { return &s.descriptorCache; }
        if (s.overlay && s.overlay == scene && s.overlayDescriptorCache.has_value()) {
            return &s.overlayDescriptorCache.value();
        }
    }
    return nullptr;
}

void RenderTarget::initPipelineInstance(
    Scene*                scene,
    std::uint32_t         pid,
    unsigned int          descriptorFamily,
    vk::PipelineInstance& instance
) {
    vk::Pipeline*                   pipeline       = &renderer.pipelineCache().getPipeline(pid);
    ds::DescriptorSetInstanceCache* descriptorSets = getDescriptorSetCache(scene);
    if (!pipeline) {
        BL_LOG_ERROR << "Failed to get pipeline with id: " << pid;
        return;
    }
    if (!descriptorSets) {
        BL_LOG_ERROR << "Failed to get descriptor set cache for scene. RenderTarget does not render it";
        return;
    }
    instance.init(pipeline, descriptorFamily, *descriptorSets);
}

} // namespace rc
} // namespace bl

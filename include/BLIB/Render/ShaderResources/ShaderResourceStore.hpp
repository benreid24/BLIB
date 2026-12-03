#ifndef BLIB_RENDER_SHADERRESOURCES_SHADERRESOURCESTORE_HPP
#define BLIB_RENDER_SHADERRESOURCES_SHADERRESOURCESTORE_HPP

#include <BLIB/Logging.hpp>
#include <BLIB/Render/Scenes/Key.hpp>
#include <BLIB/Render/ShaderResources/Key.hpp>
#include <BLIB/Render/ShaderResources/ShaderResource.hpp>
#include <memory>
#include <string>
#include <type_traits>
#include <typeindex>
#include <unordered_map>

namespace bl
{
namespace engine
{
class Engine;
}

namespace rc
{
class Renderer;
class RenderTarget;

namespace sr
{
/**
 * @brief Cache for shader inputs for descriptor sets. Shader inputs are instantiated
 *        once and shared across descriptor sets
 *
 * @ingroup Renderer
 */
class ShaderResourceStore {
public:
    /**
     * @brief Creates a new shader input store
     *
     * @param engine The game engine instance
     * @param owner The render target that is the owner of this resource store
     */
    ShaderResourceStore(engine::Engine& engine, RenderTarget& owner);

    /**
     * @brief Release resources
     */
    ~ShaderResourceStore();

    /**
     * @brief Gets or creates the requested shader input using the type as the id
     *
     * @tparam TInput The type of shader input to fetch or create
     * @tparam args Argument types to the shader input constructor
     * @param args Arguments to the shader input constructor
     * @return A pointer to the shader input to use
     */
    template<typename TInput, typename... TArgs>
    TInput* getShaderResource(TArgs&&... args);

    /**
     * @brief Gets or creates the requested shader input using an explicit id
     *
     * @tparam TInput The type of shader input to fetch or create
     * @tparam args Argument types to the shader input constructor
     * @param id The id of the shader input to fetch or create
     * @param args Arguments to the shader input constructor
     * @return A pointer to the shader input to use
     */
    template<typename TInput, typename... TArgs>
    TInput* getShaderResourceWithId(const std::string& id, TArgs&&... args);

    /**
     * @brief Gets or creates the requested shader input using a scene key
     *
     * @tparam TInput The type of shader input to fetch or create
     * @tparam ...TArgs The argument types to the shader input constructor
     * @param key The key of the shader input to fetch or create
     * @param ...args The arguments to the shader input constructor
     * @return  A pointer to the shader input to use
     */
    template<typename TInput, typename... TArgs>
    TInput* getShaderResourceWithKey(const Key<TInput>& key, TArgs&&... args);

    /**
     * @brief Syncs modified descriptor values in the contained storage modules
     */
    void performTransfers();

    /**
     * @brief Copies descriptor data from source (such as ECS components) into local buffers
     */
    void updateFromSources();

private:
    engine::Engine&                                                  engine;
    RenderTarget&                                                    owner;
    std::unordered_map<std::string, std::unique_ptr<ShaderResource>> cache;

    void initInput(ShaderResource& input);

    void cleanup();

    friend class bl::rc::Renderer;
    friend class bl::rc::RenderTarget;
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

template<typename TInput, typename... TArgs>
TInput* ShaderResourceStore::getShaderResource(TArgs&&... args) {
    return getShaderResourceWithId<TInput>(typeid(TInput).name(), std::forward<TArgs>(args)...);
}

template<typename TInput, typename... TArgs>
TInput* ShaderResourceStore::getShaderResourceWithId(const std::string& id, TArgs&&... args) {
    static_assert(std::is_base_of<ShaderResource, TInput>::value, "TInput must be derived from ShaderResource");

    auto it = cache.find(id);
    if (it == cache.end()) {
        if constexpr (std::is_constructible_v<TInput, TArgs...>) {
            it = cache.try_emplace(id, std::make_unique<TInput>(std::forward<TArgs>(args)...)).first;
            initInput(*it->second);
        }
        else {
            BL_LOG_ERROR << "Failed to create shader input with id '" << id << "': no matching constructor";
            return nullptr;
        }
    }
    return static_cast<TInput*>(it->second.get());
}

template<typename TInput, typename... TArgs>
TInput* ShaderResourceStore::getShaderResourceWithKey(const Key<TInput>& key, TArgs&&... args) {
    return getShaderResourceWithId<TInput>(std::string(key.id), std::forward<TArgs>(args)...);
}

} // namespace sr
} // namespace rc
} // namespace bl

#endif

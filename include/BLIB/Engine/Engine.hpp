#ifndef BLIB_ENGINE_ENGINE_HPP
#define BLIB_ENGINE_ENGINE_HPP

#include <BLIB/Assets/Repository.hpp>
#include <BLIB/Containers/RefPool.hpp>
#include <BLIB/Debug/Debug.hpp>
#include <BLIB/ECS/Registry.hpp>
#include <BLIB/Engine/Events.hpp>
#include <BLIB/Engine/Events/Worlds.hpp>
#include <BLIB/Engine/Flags.hpp>
#include <BLIB/Engine/Phase.hpp>
#include <BLIB/Engine/Player.hpp>
#include <BLIB/Engine/Schedulers.hpp>
#include <BLIB/Engine/Settings.hpp>
#include <BLIB/Engine/State.hpp>
#include <BLIB/Engine/Systems.hpp>
#include <BLIB/Engine/World.hpp>
#include <BLIB/Engine/Worlds/BasicWorld.hpp>
#include <BLIB/Input.hpp>
#include <BLIB/Particles/ParticleSystem.hpp>
#include <BLIB/Render/Events/WindowResize.hpp>
#include <BLIB/Render/Renderer.hpp>
#include <BLIB/Scripts/Manager.hpp>
#include <BLIB/Signals/Channel.hpp>
#include <BLIB/Signals/Emitter.hpp>
#include <BLIB/Util/NonCopyable.hpp>
#include <BLIB/Util/ThreadPool.hpp>
#include <array>
#include <stack>

namespace bl
{
/// The core game engine and related classes
namespace engine
{
/// Private implementation details
namespace priv
{
struct SetupHelper;
}

/**
 * @brief Core engine class that owns engine resources and the main game loop
 *
 * @ingroup Engine
 *
 */
class Engine : private util::NonCopyable {
public:
    /// Type signature of factory methods to create engine states
    using StateFactory = std::function<State::Ptr()>;

    /**
     * @brief Creates the game engine from the given settings
     *
     * @param settings Settings for the engine to use
     */
    Engine(const Settings& settings);

    /**
     * @brief Destroy the Engine object
     */
    ~Engine();

    /**
     * @brief Returns a reference to the engine wide entity registry
     */
    ecs::Registry& ecs();

    /**
     * @brief Returns the systems registry of the engine
     */
    Systems& systems();

    /**
     * @brief Returns the engine asset repository
     */
    as::Repository& assets();

    /**
     * @brief Returns a reference to the engine's script Manager
     */
    script::Manager& scriptManager();

    /**
     * @brief Returns the rendering system of the engine
     *
     * @return render::Renderer& The rendering system
     */
    rc::Renderer& renderer();

    /**
     * @brief Returns the user input system of the engine
     *
     * @return input::InputSystem& The user input system
     */
    input::InputSystem& inputSystem();

    /**
     * @brief Returns the engine thread pool
     */
    util::ThreadPool& engineLoopThreadpool();

    /**
     * @brief Returns the thread pool for fast background tasks
     */
    util::ThreadPool& fastTaskThreadpool();

    /**
     * @brief Returns the threadpool to be used for long running background tasks
     */
    util::ThreadPool& slowTaskThreadpool();

    /**
     * @brief Returns the engine task schedulers
     */
    Schedulers& taskSchedulers();

    /**
     * @brief Returns the engine particle system
     */
    pcl::ParticleSystem& particleSystem();

    /**
     * @brief Returns the settings the engine is using
     */
    const Settings& settings() const;

    /**
     * @brief Returns the flags that can be set to control Engine behavior
     */
    Flags& flags();

    /**
     * @brief Returns the current phase of the engine lifecycle
     */
    Phase getPhase() const;

    /**
     * @brief Returns the engine debug system
     */
    debug::Debug& debug();

    /**
     * @brief Runs the main game loop starting in the given initial state. This is the main
     *        application loop and runs for the duration of the program. All setup should be
     *        performed prior to calling this. The EngineWindow is created in here
     *
     * @param initialState The starting engine state
     * @return bool True if the engine exited cleanly, false if exiting due to error
     */
    bool run(State::Ptr initialState);

    /**
     * @brief Same as run but creates the initial state after engine initialization. Useful if the
     *        state constructor relies on the engine being loaded
     *
     * @param stateCreator The factory to create the initial state
     * @return True if the engine exited cleanly, false if exiting due to error
     */
    bool run(StateFactory&& stateCreator);

    /**
     * @brief Sets the next state for the following engine update loop. May be called at any
     *        time, the next state will not be transitioned to until the start of main loop. If
     *        the PopState flag is set, that will be evaluated before the new state is pushed
     *
     * @param next Next state to enter on the following main loop run
     */
    void pushState(State::Ptr next);

    /**
     * @brief Sets the next state for the following engine update loop. May be called at any
     *        time, the next state will not be transitioned to until the start of main loop. This
     *        replaces the current state so that it will not be returned to when the next state is
     *        popped. Equivalent to setting PopState flag and pushing state together
     *
     * @param next Next state to enter on the following main loop run
     */
    void replaceState(State::Ptr next);

    /**
     * @brief Convenience method to set the PopState flag
     */
    void popState();

    /**
     * @brief Sets the scaling factor for simulated time. Essentially multiples real elapsed time by
     *        the given scaling factor. Real elapsed time is multiplied by the factor when the clock
     *        is queried, which may result in additional (or fewer) ticks in order to keep the time
     *        step consistent
     *
     * @param scaleFactor Factor to multiple elapsed time by to determine simulated time
     */
    void setTimeScale(float scaleFactor);

    /**
     * @brief Returns the scaling factor used when determining simulation time from real time
     */
    float getTimeScale() const;

    /**
     * @brief Resets the time scale to 1 so that simulation time matches real time
     */
    void resetTimeScale();

    /**
     * @brief Returns the mask for the currently running state
     */
    StateMask::V getCurrentStateMask() const;

    /**
     * @brief Fetches the given player
     *
     * @tparam T The type of player class that is expected
     * @param i The index of the player to fetch
     * @return The player at the given index
     */
    template<typename T = Player>
    T& getPlayer(unsigned int i = 0);

    /**
     * @brief Adds a new player and returns it
     */
    Player& addPlayer();

    /**
     * @brief Adds a new player and returns it
     *
     * @tparam T The derived player class to use
     * @tparam TArgs Argument types to the player constructor
     * @param args Arguments to the player constructor
     */
    template<typename T, typename... TArgs>
    T& addPlayer(TArgs&&... args);

    /**
     * @brief Removes the given player, or the last player if the given index is negative
     *
     * @param i The index of the player to remove or -1 to remove the last player
     */
    void removePlayer(int i = -1);

    /**
     * @brief Returns the number of players currently active in the engine
     */
    unsigned int playerCount() const { return players.size(); }

    /**
     * @brief Creates a new engine World
     *
     * @tparam TWorld The type of world to create
     * @tparam ...TArgs Argument types to the worlds constructor
     * @param ...args Arguments to the worlds constructor
     * @return A ref to the newly created world
     */
    template<typename TWorld, typename... TArgs>
    ctr::Ref<World, TWorld> createWorld(TArgs&&... args);

    /**
     * @brief Fetch the world at the given index
     *
     * @tparam TWorld The world type to cast to
     * @param index The index of the world to fetch
     * @return The world at the given index
     */
    template<typename TWorld = World>
    ctr::Ref<World, TWorld> getWorld(unsigned int index);

    /**
     * @brief Fetch the world at the given index
     *
     * @tparam TWorld The world type to cast to
     * @param index The index of the world to fetch
     * @return The world at the given index, or nullptr if the type did not match
     */
    template<typename TWorld = World>
    ctr::Ref<World, TWorld> getWorldChecked(unsigned int index);

    /**
     * @brief Returns the signal channel for engine and window events. Also accessible via pointer
     *        from the table using the engine instance as the key, and is also registered with the
     *        key SignalChannelKey from BLIB/Engine/Events.hpp
     */
    sig::Channel& getSignalChannel();

    /**
     * @brief Returns the active engine instance if one exists
     */
    static Engine* getInstance();

private:
    Settings                                      engineSettings;
    Flags                                         engineFlags;
    Phase                                         phase;
    std::stack<State::Ptr>                        states;
    std::vector<std::unique_ptr<Player>>          players;
    ctr::RefPool<World>                           worldPool;
    std::array<ctr::Ref<World>, World::MaxWorlds> worlds;
    State::Ptr                                    newState;
    float                                         timeScale;
    bool                                          isSetup;
    StateMask::V                                  extraState;

    Systems                     ecsSystems;
    script::Manager             engineScriptManager;
    as::Repository              assetRepository;
    ecs::Registry               entityRegistry;
    std::optional<rc::Renderer> rendererInstance;
    input::InputSystem          input;
    util::ThreadPool            workers;
    util::ThreadPool            fastTaskWorkers;
    util::ThreadPool            longTaskWorkers;
    Schedulers                  schedulers;
    debug::Debug                debugSystem;

    sig::Channel signalChannel;
    sig::Emitter<
        event::Paused,
        event::PlayerAdded,
        event::PlayerRemoved,
        event::Resumed,
        event::Shutdown,
        event::Startup,
        event::StateChange,
        rc::event::WindowResized,
        event::WorldCreated,
        event::WorldDestroyed,
        sf::Event>
        eventEmitter;

    std::optional<std::thread> renderingThread;
    std::mutex                 renderingMutex;
    std::condition_variable    renderingCv;
    std::atomic_bool           renderThreadShouldRun;
    void                       renderThreadBody();

    bool awaitFocus();
    void handleResize(const sf::Event::Resized& resize, bool saveAndSend);
    void preStateChange();
    void postStateChange(State::Ptr& prev);

    bool setup();
    void finalSetup();
    bool loop();

    friend struct priv::SetupHelper;
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

inline ecs::Registry& Engine::ecs() { return entityRegistry; }

inline as::Repository& Engine::assets() { return assetRepository; }

inline Systems& Engine::systems() { return ecsSystems; }

inline script::Manager& Engine::scriptManager() { return engineScriptManager; }

inline rc::Renderer& Engine::renderer() { return rendererInstance.value(); }

inline input::InputSystem& Engine::inputSystem() { return input; }

inline const Settings& Engine::settings() const { return engineSettings; }

inline Flags& Engine::flags() { return engineFlags; }

inline Phase Engine::getPhase() const { return phase; }

inline util::ThreadPool& Engine::engineLoopThreadpool() { return workers; }

inline util::ThreadPool& Engine::fastTaskThreadpool() { return fastTaskWorkers; }

inline util::ThreadPool& Engine::slowTaskThreadpool() { return longTaskWorkers; }

inline Schedulers& Engine::taskSchedulers() { return schedulers; }

inline debug::Debug& Engine::debug() { return debugSystem; }

inline StateMask::V Engine::getCurrentStateMask() const {
    const auto stateState = !states.empty() ? states.top()->systemsMask() : StateMask::None;
    return stateState | extraState;
}

template<typename T>
T& Engine::getPlayer(unsigned int i) {
    static_assert(std::is_base_of_v<Player, T>, "T must derive from Player");

    if constexpr (std::is_same_v<Player, T>) {
        if (players.empty() && i == 0) {
            BL_LOG_INFO << "No player exists, creating default";
            addPlayer();
        }
    }

#ifdef BLIB_DEBUG
    T* p = dynamic_cast<T*>(players[i].get());
    if (!p) { BL_LOG_ERROR << "Bad player cast"; }
#else
    T* p = static_cast<T*>(players[i].get());
#endif

    return *p;
}

template<typename T, typename... TArgs>
T& Engine::addPlayer(TArgs&&... args) {
    static_assert(std::is_base_of_v<Player, T>, "T must derive from Player");
    static_assert(
        std::is_constructible_v<T, Engine&, rc::Observer*, input::Actor*, TArgs...>,
        "T must be constructible with T(Engine&, rc::Observer*, input::Actor*, TArgs...)"
    );

    auto& observer = rendererInstance->addObserver();
    auto& actor    = input.addActor();
    T*    np       = new T(*this, &observer, &actor, args...);
    auto& player   = players.emplace_back(np);
    eventEmitter.emit<event::PlayerAdded>({*player});
    return *np;
}

template<typename TWorld, typename... TArgs>
ctr::Ref<World, TWorld> Engine::createWorld(TArgs&&... args) {
    static_assert(std::is_base_of_v<World, TWorld>, "TWorld must derive from World");
    static_assert(
        std::is_constructible_v<TWorld, Engine&, TArgs...>,
        "TWorld constructor must take Engine& as first parameter"
    );

    auto ref = worldPool.emplaceDerived<TWorld, TArgs...>(*this, std::forward<TArgs>(args)...);
    for (unsigned int i = 0; i < worlds.size(); ++i) {
        if (!worlds[i].isValid()) {
            worlds[i]  = ref;
            ref->index = i;
            eventEmitter.emit<event::WorldCreated>({*ref});
            return ref;
        }
    }

    throw std::runtime_error("A maximum of 8 worlds may exist concurrently");
}

template<typename TWorld>
ctr::Ref<World, TWorld> Engine::getWorld(unsigned int index) {
    static_assert(std::is_base_of_v<World, TWorld>, "TWorld must derive from World");
    return ctr::Ref<World, TWorld>(worlds[index]);
}

template<typename TWorld>
ctr::Ref<World, TWorld> Engine::getWorldChecked(unsigned int index) {
    static_assert(std::is_base_of_v<World, TWorld>, "TWorld must derive from World");

    World* w = worlds[index].get();
    if (dynamic_cast<TWorld*>(w) == nullptr) { return {}; }
    return ctr::Ref<World, TWorld>(worlds[index]);
}

inline sig::Channel& Engine::getSignalChannel() { return signalChannel; }

template<typename TWorld, typename... TArgs>
ctr::Ref<World, TWorld> Player::enterWorld(TArgs&&... args) {
    auto world = owner.createWorld<TWorld>(std::forward<TArgs>(args)...);
    enterWorld(world);
    return world;
}

template<typename TWorld, typename... TArgs>
ctr::Ref<World, TWorld> Player::changeWorlds(TArgs&&... args) {
    auto world = owner.createWorld<TWorld>(std::forward<TArgs>(args)...);
    changeWorlds(world);
    return world;
}

template<typename TScene>
BasicWorld<TScene>::BasicWorld(Engine& owner)
: World(owner, owner.renderer().scenePool().allocateScene<TScene>()) {}

} // namespace engine
} // namespace bl

#endif

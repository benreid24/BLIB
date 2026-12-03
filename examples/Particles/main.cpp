#include <BLIB/Cameras/2D/Camera2D.hpp>
#include <BLIB/Engine.hpp>
#include <BLIB/Objects.hpp>
#include <BLIB/Particles.hpp>
#include <BLIB/Render.hpp>
#include <BLIB/Util/Visitor.hpp>

#include "Constants.hpp"
#include "Particle.hpp"
#include "ShaderPayload.hpp"

#include "Plugins/SimpleBlackHoleSink.hpp"
#include "Plugins/SimpleGravityAffector.hpp"
#include "Plugins/SimpleMovableUpdater.hpp"
#include "Plugins/SimplePointEmitter.hpp"
#include "Plugins/SimpleVelocityAffector.hpp"
#include "Plugins/SimpleWrapAffector.hpp"

// We are using the default renderer. All we need to do is specialize this class and specify our
// render settings (pipeline, transparency, shaders, etc)
namespace bl
{
namespace pcl
{
template<>
struct RenderConfigMap<Particle> {
    static constexpr std::uint32_t MaterialPipelineId   = ParticlePipelineId;
    static constexpr bool          ContainsTransparency = false;

    static constexpr bool CreateRenderPipeline = true; // set to true to create pipeline for us

    // Below settings only used when pipeline is created

    using GlobalShaderPayload = ShaderPayload;
    using DescriptorSets      = bl::pcl::RenderConfigDescriptorList<
        bl::rc::dsi::Scene2DFactory,
        // This descriptor set can be used most of the time
        bl::pcl::DescriptorSetFactory<Particle, GpuParticle>>;

    static constexpr bool                EnableDepthTesting = true;
    static constexpr VkPrimitiveTopology Topology           = VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
    static constexpr const char*         VertexShader       = "Resources/Shaders/particle.vert.spv";
    static constexpr const char*         FragmentShader     = "Resources/Shaders/particle.frag.spv";
};
} // namespace pcl
} // namespace bl

class InputHandler : public bl::sig::Listener<sf::Event> {
public:
    InputHandler()
    : eng(nullptr)
    , particles(nullptr) {}

    void init(
        bl::engine::Engine&                 engine,
        bl::engine::World&                  world,
        bl::pcl::ParticleManager<Particle>& manager,
        bl::rc::Scene*                      s
    ) {
        particles = &manager;
        eng       = &engine;
        worldPtr  = &world;
        scene     = s;
        globals   = &manager.getRenderer().getGlobals();
    }

    virtual void process(const sf::Event& event) override {
        event.visit(
            bl::util::Visitor{
                [this](const sf::Event::MouseButtonPressed& bp) {
                    const glm::vec2 pos(bp.position.x, bp.position.y);

                    if (bp.button == sf::Mouse::Button::Left) {
                        particles->addEmitter<SimplePointEmitter>(pos, *worldPtr, scene);
                    }
                    else if (bp.button == sf::Mouse::Button::Right) {
                        particles->addAffector<SimpleGravityAffector>(pos, *worldPtr, scene);
                    }
                    else if (bp.button == sf::Mouse::Button::Middle) {
                        particles->addSink<SimpleBlackHoleSink>(pos, *worldPtr, scene);
                    }
                },
                [this](const sf::Event::MouseWheelScrolled& ms) {
                    const float factor = ms.delta > 0.f ? 1.05f : 0.95f;
                    eng->setTimeScale(eng->getTimeScale() * factor);
                },
                [this](const sf::Event::KeyPressed& kp) {
                    if (kp.code == sf::Keyboard::Key::C) { globals->shuffle(); }
                    else if (kp.code == sf::Keyboard::Key::R) { globals->colorMultiplier = glm::vec4(1.f); }
                },
                [](const auto&) {}
            }
        );
    }

    virtual ~InputHandler() = default;

private:
    bl::engine::Engine*                 eng;
    bl::engine::World*                  worldPtr;
    bl::pcl::ParticleManager<Particle>* particles;
    bl::rc::Scene*                      scene;
    ShaderPayload*                      globals;
};

class DemoState : public bl::engine::State {
public:
    DemoState(bl::engine::Engine&)
    : State(bl::engine::StateMask::All) {}

    virtual const char* name() const override { return "DemoState"; }

    virtual void activate(bl::engine::Engine& engine) override {
        auto  world    = engine.getPlayer().enterWorld<bl::engine::BasicWorld<bl::rc::scene::Scene2D>>();
        auto& observer = engine.renderer().getObserver(0);
        auto  scene    = world->scene();
        observer.setCamera<bl::cam::Camera2D>(sf::FloatRect({Bounds.x, Bounds.y}, {Bounds.z, Bounds.w}));
        observer.setClearColor({0.05f, 0.05f, 0.05f, 1.f});

        auto& simpleManager = engine.particleSystem().getUniqueSystem<Particle>(*world);

        simpleManager.addUpdater<SimpleMovableUpdater>();
        simpleManager.addEmitter<SimplePointEmitter>(glm::vec2{400.f, 300.f}, *world, scene);
        simpleManager.addAffector<SimpleVelocityAffector>();
        simpleManager.addAffector<SimpleWrapAffector>();

        spawner.init(engine, *world, simpleManager, scene);
        spawner.subscribe(engine.getSignalChannel());
        simpleManager.addToScene(scene);
    }

    virtual void deactivate(bl::engine::Engine& engine) override {
        spawner.unsubscribe();
        engine.particleSystem().removeUniqueSystem<Particle>();
        engine.getPlayer().leaveWorld();
    }

    virtual void update(bl::engine::Engine&, float, float) override {
        // nothing
    }

private:
    InputHandler spawner;
};

int main() {
    bl::cam::OverlayCamera::setOverlayCoordinateSpace(800.f, 600.f);

    const bl::engine::Settings engineSettings = bl::engine::Settings().withRenderer(
        bl::rc::CreationSettings().withWindowSettings(
            bl::rc::WindowSettings()
                .withVideoMode(sf::VideoMode({800, 600}, 32))
                .withStyle(sf::Style::Close | sf::Style::Titlebar | sf::Style::Resize)
                .withTitle("Particle System Demo")
                .withLetterBoxOnResize(true)
        )
    );
    bl::engine::Engine engine(engineSettings);

    engine.run(std::make_shared<DemoState>(engine));

    return 0;
}

#include <BLIB/Cameras.hpp>
#include <BLIB/Engine.hpp>
#include <BLIB/Game.hpp>
#include <BLIB/Objects.hpp>

#include <BLIB/Components/RenderComponentBuffer.hpp>

namespace controls
{
enum Type : unsigned int {
    Movement  = 0,
    Up        = 1,
    Down      = 2,
    Speed     = 3,
    Direction = 4,
    COUNT     = 5
};

using Ctrl = bl::input::InputControlConfig;
using Cfg  = bl::input::Control::Config;

const bl::input::InputConfiguration Config{
    .controls = {
        Ctrl{
            Movement,
            bl::input::Control::Type::Movement,
            Cfg{.movement =
                    {.type = bl::input::MovementControl::Type::Triggers,
                     .triggers =
                         {
                             .up    = {.type = bl::input::Trigger::Type::Key, .key = sf::Keyboard::Key::W},
                             .right = {.type = bl::input::Trigger::Type::Key, .key = sf::Keyboard::Key::D},
                             .down  = {.type = bl::input::Trigger::Type::Key, .key = sf::Keyboard::Key::S},
                             .left  = {.type = bl::input::Trigger::Type::Key, .key = sf::Keyboard::Key::A},
                         }}},
            {}
        },
        Ctrl{
            Up,
            bl::input::Control::Type::SingleTrigger,
            {.trigger = {.type = bl::input::Trigger::Type::Key, .key = sf::Keyboard::Key::Space}},
            {}
        },
        Ctrl{
            Down,
            bl::input::Control::Type::SingleTrigger,
            {.trigger = {.type = bl::input::Trigger::Type::Key, .key = sf::Keyboard::Key::LControl}},
            {}
        },
        Ctrl{
            Speed,
            bl::input::Control::Type::SingleTrigger,
            {.trigger = {.type = bl::input::Trigger::Type::Key, .key = sf::Keyboard::Key::LShift}},
            {}
        },
        Ctrl{
            Direction,
            bl::input::Control::Type::Directional,
            {.directional = {.type = bl::input::DirectionalControl::Type::Mouse}},
            {}
        },
    }
};

const bl::cam::c3d::FreeController::ControlScheme CameraControls{
    .movement      = Movement,
    .up            = Up,
    .down          = Down,
    .speed         = Speed,
    .speedFactor   = 3.f,
    .direction     = Direction,
    .rotationSpeed = 1.5f
};

} // namespace controls

namespace
{
void colorVertex(bl::rc::prim::Vertex3D& v) {
    v.color = glm::vec4{v.pos.x / 300.f + 0.5f, v.pos.y / 30.f, v.pos.z / 300.f + 0.5f, 1.f};
}

glm::vec3 randomPos() {
    return glm::vec3{
        bl::rand::Random::get<float>(-100.f, 100.f),
        bl::rand::Random::get<float>(10.f, 50.f),
        bl::rand::Random::get<float>(-100.f, 100.f)
    };
}

class CharacterController : public bl::input::Listener {
public:
    static constexpr float RotationSensitivity = 45.f;

    CharacterController() = default;

    virtual ~CharacterController() = default;

    void init(bl::engine::Engine& e, bl::com::Camera3D* cam, bl::com::Locomotion3DController* c) {
        engine    = &e;
        camera    = cam;
        character = c;
    }

    void makeActive() { engine->getPlayer().getInputActor().addListener(*this); }

    void makeInactive() { engine->getPlayer().getInputActor().removeListener(*this); }

    bool processControl(
        const bl::input::Actor& actor,
        unsigned int            activatedControl,
        bl::input::DispatchType eventType,
        bool                    eventTriggered
    ) override {
        if (activatedControl == controls::Movement) {
            moved         = true;
            const float f = fast ? 2.f : 1.f;
            switch (eventType) {
            case bl::input::DispatchType::MovementForward:
                character->moveForward(f);
                break;
            case bl::input::DispatchType::MovementBackward:
                character->moveForward(-f);
                break;
            case bl::input::DispatchType::MovementRight:
                character->moveRight(f);
                break;
            case bl::input::DispatchType::MovementLeft:
                character->moveRight(-f);
                break;
            }
        }
        else if (activatedControl == controls::Up) {
            if (eventType == bl::input::DispatchType::TriggerActivated && eventTriggered) { character->jump(); }
        }
        else if (activatedControl == controls::Direction) {
            const glm::vec2 dir = actor.readControl(activatedControl);
            character->rotateYaw(-dir.x * RotationSensitivity);
            character->rotatePitch(dir.y * RotationSensitivity);
        }
        else if (activatedControl == controls::Speed) { fast = eventType == bl::input::DispatchType::TriggerActivated; }

        return true;
    }

    void tick() {
        if (!moved) { character->stop(); }
        moved = false;
    }

private:
    bl::engine::Engine*              engine;
    bl::com::Locomotion3DController* character;
    bl::com::Camera3D*               camera;
    bool                             fast  = false;
    bool                             moved = false;
};

} // namespace

class DemoState
: public bl::engine::State
, bl::sig::Listener<sf::Event> {
public:
    DemoState()
    : State(bl::engine::StateMask::Running)
    , world(nullptr)
    , camOnSphere(false)
    , characterActive(false)
    , virtualCharacterActive(false)
    , crosshair(bl::obj::o2d::Icon::Type::Plus, {32.f, 32.f}) {}

    virtual ~DemoState() = default;

    virtual const char* name() const override { return "DemoState"; }

    virtual void activate(bl::engine::Engine& engine) override {
        auto& player       = engine.getPlayer();
        auto  physicsWorld = player.enterWorld<bl::engine::World3D>();
        world              = physicsWorld.get();
        auto scene         = physicsWorld->scene();
        inputSystem        = &engine.inputSystem();

        camera = player.getRenderObserver().setCamera<bl::cam::Camera3D>(
            glm::vec3{0.f, 35.f, -50.f},
            glm::vec3{0.f, 1.f, 0.f}
        );
        auto& controller = *camera->pushController<bl::cam::c3d::FreeController>(10.f, 15.f);
        controller.setControlScheme(controls::CameraControls);
        controller.subscribeToInput(player);

        auto* overlay = player.getRenderObserver().getOrCreateSceneOverlay();
        crosshair.create(*world);
        crosshair.addToScene(overlay, bl::rc::UpdateSpeed::Static);
        crosshair.setFillColor({0.2f, 0.2f, 0.2f, 0.85f});
        crosshair.getTransform().setPosition(0.5f, 0.5f);
        crosshair.getOverlayScaler().scaleToWidthPercent(0.02f);

        bl::rand::Perlin<float> perlin(1234);
        terrain.createFromNoise2d(*physicsWorld, perlin, 300.f, 300.f, 30.f, 1.f, 6, 0.5f, 0.01f);
        terrain.addToScene(scene, bl::rc::UpdateSpeed::Static);
        terrain.createPhysicsBody(JPH::EMotionType::Static, bl::com::Physics3D::ObjectLayer::Terrain);
        terrain.createNavmesh(
            bl::com::Navmesh::BuildParams{.borderSize = 2.f},
            bl::com::Navmesh::PostprocessingFlags{}
        );
        for (auto& v : terrain.component().gpuBuffer.vertices()) { colorVertex(v); }

        sphere.create(*physicsWorld, 1.f, 3);
        sphere.addToScene(scene, bl::rc::UpdateSpeed::Dynamic);
        sphere.getTransform().setPosition({0.f, 50.f, 0.f});
        sphere.createPhysicsBody(JPH::EMotionType::Dynamic, bl::com::Physics3D::ObjectLayer::Dynamic);
        sphere.attachCamera(glm::vec3(0.f, 0.f, -1.2f));

        cone.create(*physicsWorld, 3.f, 1.f, 300);
        cone.getTransform().setPosition({-10.f, 50.f, 0.f});
        cone.getTransform().getOrientationForChange().setEulerAngles(70.f, 45.f, 15.f);
        cone.addToScene(scene, bl::rc::UpdateSpeed::Dynamic);
        cone.createPhysicsBody(JPH::EMotionType::Dynamic, bl::com::Physics3D::ObjectLayer::Dynamic);

        cube.create(*physicsWorld, 2.f);
        cube.getTransform().setPosition({10.f, 50.f, 0.f});
        cube.getTransform().getOrientationForChange().setEulerAngles(45.f, 45.f, 45.f);
        cube.addToScene(scene, bl::rc::UpdateSpeed::Dynamic);
        cube.createPhysicsBody(JPH::EMotionType::Dynamic, bl::com::Physics3D::ObjectLayer::Dynamic);

        cylinder.create(*physicsWorld, 2.f, 1.f, 300);
        cylinder.getTransform().setPosition({10.f, 50.f, 20.f});
        cylinder.addToScene(scene, bl::rc::UpdateSpeed::Dynamic);
        cylinder.createPhysicsBody(JPH::EMotionType::Dynamic, bl::com::Physics3D::ObjectLayer::Dynamic);

        character.create(*physicsWorld, 1.8f, 1.2f, 300);
        character.getTransform().setPosition({-10.f, 50.f, 20.f});
        character.setColor({0.f, 0.f, 1.f, 1.f});
        character.addToScene(scene, bl::rc::UpdateSpeed::Dynamic);
        character.createPhysicsCharacterRigid(bl::com::Character3DRigid::Settings{});
        character.createLocomotionController(bl::com::Locomotion3DController::Settings{.jumpHeight = 12.f});
        character.attachCamera(glm::vec3(0.f, 1.6f, -1.2f));
        characterController.init(engine, character.getCamera(), character.getLocomotionController());

        virtualCharacter.create(*physicsWorld, 1.8f, 1.2f, 300);
        virtualCharacter.getTransform().setPosition({-10.f, 50.f, 40.f});
        virtualCharacter.setColor({1.f, 0.1f, 1.f, 1.f});
        virtualCharacter.addToScene(scene, bl::rc::UpdateSpeed::Dynamic);
        virtualCharacter.createPhysicsCharacterVirtual(bl::com::Character3DVirtual::Settings{});
        virtualCharacter.createLocomotionController(bl::com::Locomotion3DController::Settings{.jumpHeight = 12.f});
        virtualCharacter.attachCamera(glm::vec3(0.f, 1.6f, -1.2f));
        virtualCharacterController
            .init(engine, virtualCharacter.getCamera(), virtualCharacter.getLocomotionController());

        aiCharacter.create(*physicsWorld, 1.8f, 1.2f, 300);
        aiCharacter.getTransform().setPosition({-10.f, 50.f, 60.f});
        aiCharacter.setColor({1.f, 0.1f, 0.1f, 1.f});
        aiCharacter.addToScene(scene, bl::rc::UpdateSpeed::Dynamic);
        aiCharacter.createPhysicsCharacterVirtual(bl::com::Character3DVirtual::Settings{});
        aiCharacter.createLocomotionController(bl::com::Locomotion3DController::Settings{.jumpHeight = 12.f});
        aiCharacter.createNavmeshAgent(bl::com::NavmeshAgent::Settings{});

        model.create(*physicsWorld, "Resources/Models/bruce/shark.glb");
        model.getTransform().setPosition({0.f, 50.f, -20.f});
        model.addToScene(scene, bl::rc::UpdateSpeed::Dynamic);
        model.createPhysicsBody(JPH::EMotionType::Dynamic, bl::com::Physics3D::ObjectLayer::Dynamic);
        model.getSkeleton().playAnimation(0);

        instancedCube.create(*physicsWorld, 1.f);
        instancedCube.getTransform().setPosition(randomPos());
        instancedCube.createInstanceGroup(11);
        instancedCube.createPhysicsBody(JPH::EMotionType::Dynamic, bl::com::Physics3D::ObjectLayer::Dynamic);
        instancedCube
            .addToScene(scene, bl::rc::UpdateSpeed::Dynamic, bl::rc::cfg::DescriptorFamily3D::InstancedBindful);

        // TODO - can we call this automatically inside the class? circular problem where cannot add before component
        //        buffers are created but component buffers cannot point to drawable before scene add (i think?)
        // TODO - instance index logic fails when instance count is 1
        instancedCube.automaticallySyncInstanceCount();

        clickIndicator.create(*physicsWorld, 0.2f, 3);
        clickIndicator.setColor({1.f, 0.f, 0.f, 1.f});
        clickIndicator.addToScene(scene, bl::rc::UpdateSpeed::Dynamic);
        clickIndicator.setHidden(true);

        engine.inputSystem().captureMouse();
        subscribe(engine.getSignalChannel());
    }

    virtual void deactivate(bl::engine::Engine& engine) override {
        unsubscribe();
        engine.getPlayer().leaveWorld();
    }

    virtual void update(bl::engine::Engine&, float, float) override {
        characterController.tick();
        virtualCharacterController.tick();
    }

    virtual void process(const sf::Event& event) override {
        const sf::Event::KeyPressed* keyEvent = event.getIf<sf::Event::KeyPressed>();
        if (keyEvent) {
            switch (keyEvent->code) {
            case sf::Keyboard::Key::Escape:
                release();
                break;
            case sf::Keyboard::Key::C:
                if (!camOnSphere) {
                    camOnSphere = true;
                    sphere.makeCameraActive();
                }
                else {
                    camOnSphere = false;
                    sphere.makeCameraInactive();
                    camera->getOrientationForChange().setRoll(0.f);
                }
                break;
            case sf::Keyboard::Key::V:
                if (characterActive) {
                    characterActive = false;
                    character.makeCameraInactive();
                    characterController.makeInactive();
                }
                else {
                    characterActive = true;
                    character.makeCameraActive();
                    characterController.makeActive();
                }
                break;
            case sf::Keyboard::Key::B:
                if (virtualCharacterActive) {
                    virtualCharacterActive = false;
                    virtualCharacter.makeCameraInactive();
                    virtualCharacterController.makeInactive();
                }
                else {
                    virtualCharacterActive = true;
                    virtualCharacter.makeCameraActive();
                    virtualCharacterController.makeActive();
                }
                break;
            }
        }

        const sf::Event::FocusGained* focusEvent = event.getIf<sf::Event::FocusGained>();
        if (focusEvent) { capture(); }

        const sf::Event::MouseButtonPressed* mouseEvent = event.getIf<sf::Event::MouseButtonPressed>();
        if (mouseEvent && mouseEvent->button == sf::Mouse::Button::Left) { capture(); }

        const sf::Event::MouseButtonPressed* mouseClickEvent = event.getIf<sf::Event::MouseButtonPressed>();
        if (mouseClickEvent) {
            if (!characterActive && !virtualCharacterActive) {
                // normally we need to be viewport local, but here we always have fullscreen so it's fine
                // Can use the helpers on Player or Observer to use screen coords safely
                const glm::vec3 dir =
                    camera->getRayDirection(glm::vec2(mouseClickEvent->position.x, mouseClickEvent->position.y));
                const auto cast = world->rayCast(camera->getPosition(), dir, 1000.f);
                if (cast) {
                    clickIndicator.setHidden(false);
                    clickIndicator.getTransform().setPosition(cast->hitPosition);

                    if (aiCharacter.getNavmeshAgent()->findPath(cast->hitPosition)) {
                        BL_LOG_INFO << "Found path to " << cast->hitPosition;
                    }
                    else { BL_LOG_WARN << "Could not find path to " << cast->hitPosition; }
                }
                else { clickIndicator.setHidden(true); }
            }
        }
    }

private:
    bl::engine::World3D*                world;
    bl::input::InputSystem*             inputSystem;
    bl::cam::Camera3D*                  camera;
    bl::input::ListenerBoundary         listenerBoundary;
    bl::obj::o3d::HeightmapTerrainBasic terrain;
    bl::obj::o3d::Sphere                sphere;
    bl::obj::o3d::Cone                  cone;
    bl::obj::o3d::Cube                  cube;
    bl::obj::o3d::Cylinder              cylinder;
    bl::obj::o3d::Cylinder              character;
    bl::obj::o3d::Cylinder              virtualCharacter;
    bl::obj::o3d::Cylinder              aiCharacter;
    bl::obj::o3d::Sphere                clickIndicator;
    bl::obj::o2d::Icon                  crosshair;
    bl::obj::o3d::Cube                  instancedCube;
    bl::obj::o3d::InstancedObject3D     instancedCubes[10];
    CharacterController                 characterController;
    CharacterController                 virtualCharacterController;
    bl::obj::o3d::ModelSkeletal         model;
    bool                                camOnSphere;
    bool                                characterActive;
    bool                                virtualCharacterActive;

    void capture() {
        inputSystem->getActor().removeListener(listenerBoundary);
        inputSystem->captureMouse();
    }

    void release() {
        inputSystem->getActor().addListener(listenerBoundary);
        inputSystem->releaseMouse();
    }
};

class Physics3DExample : public bl::game::Game {
private:
    bool performEarlyStartup(int, char**) override {
        // noop
        return true;
    }

    bl::engine::Settings createStartupParameters() override {
        return bl::engine::Settings()
            .withAppName("BLIB Physics3D Demo")
            .withRenderer(
                bl::rc::CreationSettings().withWindowSettings(
                    bl::rc::WindowSettings()
                        .withVideoMode(sf::VideoMode({1920, 1080}, 32))
                        .withStyle(sf::Style::Close | sf::Style::Titlebar | sf::Style::Resize)
                        .withTitle("Physics3D Demo")
                )
            );
    }

    bool completeStartup(bl::engine::Engine& engine) override {
        engine.inputSystem().configure(controls::Config);

        return true;
    }

    bl::engine::State::Ptr createInitialEngineState() override { return std::make_shared<DemoState>(); }

    void startShutdown() override {
        // noop
    }

    void completeShutdown() override {
        // noop
    }
} globalGameInstance; // this just needs to exist

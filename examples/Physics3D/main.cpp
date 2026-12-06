#include <BLIB/Cameras.hpp>
#include <BLIB/Engine.hpp>
#include <BLIB/Game.hpp>
#include <BLIB/Objects.hpp>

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

class CharacterController : public bl::input::Listener {
public:
    static constexpr float RotationSpeed = 45.f;

    CharacterController() = default;

    virtual ~CharacterController() = default;

    void init(bl::engine::Engine& e, bl::com::Camera3D* cam, bl::com::Character3DInterface* c) {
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
            if (eventType == bl::input::DispatchType::TriggerActivated && eventTriggered) {
                if (character->isOnGround()) { character->impulseUp(2.f); }
            }
        }
        else if (activatedControl == controls::Direction) {
            const glm::vec2 dir = actor.readControl(activatedControl);
            appliedRotation.y   = -dir.x * RotationSpeed;
            appliedRotation.x   = dir.y * RotationSpeed;
        }
        else if (activatedControl == controls::Speed) { fast = eventType == bl::input::DispatchType::TriggerActivated; }

        return true;
    }

    void tick() {
        if (appliedRotation.x != 0.f) {
            character->getLocalOrientation().applyPitch(appliedRotation.x);
            appliedRotation.x = 0.f;
        }
        if (appliedRotation.y != 0.f) {
            character->rotateYaw(appliedRotation.y);
            appliedRotation.y = 0.f;
        }

        if (!moved) { character->zeroLinearVelocity(); }
        moved = false;
    }

private:
    bl::engine::Engine*            engine;
    bl::com::Character3DInterface* character;
    bl::com::Camera3D*             camera;
    bool                           fast            = false;
    glm::vec2                      appliedRotation = {};
    bool                           moved           = false;
};

} // namespace

class DemoState
: public bl::engine::State
, bl::sig::Listener<sf::Event> {
public:
    DemoState()
    : State(bl::engine::StateMask::All)
    , camOnSphere(false)
    , characterActive(false)
    , virtualCharacterActive(false) {}

    virtual ~DemoState() = default;

    virtual const char* name() const override { return "DemoState"; }

    virtual void activate(bl::engine::Engine& engine) override {
        auto& player       = engine.getPlayer();
        auto  physicsWorld = player.enterWorld<bl::engine::World3D>();
        auto  scene        = physicsWorld->scene();
        inputSystem        = &engine.inputSystem();

        camera = player.getRenderObserver().setCamera<bl::cam::Camera3D>(
            glm::vec3{0.f, 35.f, -50.f},
            glm::vec3{0.f, 1.f, 0.f}
        );
        auto& controller = *camera->pushController<bl::cam::c3d::FreeController>(10.f, 15.f);
        controller.setControlScheme(controls::CameraControls);
        controller.subscribeToInput(player);

        bl::rand::Perlin<float> perlin(1234);
        terrain.createFromNoise2d(*physicsWorld, perlin, 300.f, 300.f, 30.f, 1.f, 6, 0.5f, 0.01f);
        terrain.addToScene(scene, bl::rc::UpdateSpeed::Static);
        terrain.createPhysicsBody(JPH::EMotionType::Static, bl::com::Physics3D::ObjectLayer::Terrain);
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
        character.addToScene(scene, bl::rc::UpdateSpeed::Dynamic);
        character.createPhysicsCharacterRigid(bl::com::Character3DRigid::Settings{});
        character.attachCamera(glm::vec3(0.f, 1.6f, -1.2f));
        characterController.init(engine, character.getCamera(), character.getPhysicsRigidCharacter());

        virtualCharacter.create(*physicsWorld, 1.8f, 1.2f, 300);
        virtualCharacter.getTransform().setPosition({-10.f, 50.f, 40.f});
        virtualCharacter.addToScene(scene, bl::rc::UpdateSpeed::Dynamic);
        virtualCharacter.createPhysicsCharacterVirtual(bl::com::Character3DVirtual::Settings{});
        virtualCharacter.attachCamera(glm::vec3(0.f, 1.6f, -1.2f));
        virtualCharacterController
            .init(engine, virtualCharacter.getCamera(), virtualCharacter.getPhysicsVirtualCharacter());

        model.create(*physicsWorld, "Resources/Models/bruce/shark.glb");
        model.getTransform().setPosition({0.f, 50.f, -20.f});
        model.addToScene(scene, bl::rc::UpdateSpeed::Dynamic);
        model.createPhysicsBody(JPH::EMotionType::Dynamic, bl::com::Physics3D::ObjectLayer::Dynamic);
        model.getSkeleton().playAnimation(0);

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
    }

private:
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

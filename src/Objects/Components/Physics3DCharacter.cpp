#include <BLIB/Objects/Components/Physics3DCharacter.hpp>

#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Engine/Worlds/World3D.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
Physics3DCharacter::Physics3DCharacter()
: character(nullptr)
, locomotion(nullptr) {}

void Physics3DCharacter::createPhysicsCharacterRigid(
    const com::Character3DRigid::Settings& settings,
    bool                                   add,
    JPH::Ref<JPH::PhysicsMaterial>         material
) {
    createPhysicsCharacterRigid(settings, createPhysicsShape(material), add);
}

void Physics3DCharacter::createPhysicsCharacterRigid(
    const com::Character3DRigid::Settings& settings,
    JPH::Ref<JPH::Shape>                   shape,
    bool                                   add
) {
    if (character) {
        BL_LOG_WARN
            << "Physics character already created for entity "
            << entity()
            << ". Ignoring request to create a new physics character";
        return;
    }

    engine::World*   world   = engine().getWorld(entity().getWorldIndex()).get();
    engine::World3D* world3d = dynamic_cast<engine::World3D*>(world);
    if (!world3d) {
        BL_LOG_ERROR
            << "Failed to create physics character for entity "
            << entity()
            << " because the world is not a 3D world";
        return;
    }

    com::Character3DRigid::Settings createSettings = settings;
    createSettings.shape                           = shape;
    character = engine().ecs().emplaceComponent<com::Character3DRigid>(entity(), entity(), *world3d, createSettings);
    if (add) { character->addToSimulation(); }
}

void Physics3DCharacter::createPhysicsCharacterVirtual(
    const com::Character3DVirtual::Settings& settings,
    bool                                     add,
    JPH::Ref<JPH::PhysicsMaterial>           material
) {
    createPhysicsCharacterVirtual(settings, createPhysicsShape(material), add);
}

void Physics3DCharacter::createPhysicsCharacterVirtual(
    const com::Character3DVirtual::Settings& settings,
    JPH::Ref<JPH::Shape>                     shape,
    bool                                     add
) {
    if (character) {
        BL_LOG_WARN
            << "Physics character already created for entity "
            << entity()
            << ". Ignoring request to create a new physics character";
        return;
    }

    engine::World*   world   = engine().getWorld(entity().getWorldIndex()).get();
    engine::World3D* world3d = dynamic_cast<engine::World3D*>(world);
    if (!world3d) {
        BL_LOG_ERROR
            << "Failed to create physics character for entity "
            << entity()
            << " because the world is not a 3D world";
        return;
    }

    com::Character3DVirtual::Settings createSettings = settings;
    createSettings.shape                             = shape;
    character = engine().ecs().emplaceComponent<com::Character3DVirtual>(entity(), entity(), *world3d, createSettings);
    if (add) { character->addToSimulation(); }
}

void Physics3DCharacter::createLocomotionController(const com::Locomotion3DController::Settings& settings) {
    if (!character) {
        BL_LOG_ERROR
            << "Attempted to create locomotion controller for entity "
            << entity()
            << " but it has no physics character";
        return;
    }
    locomotion = engine().ecs().emplaceComponent<com::Locomotion3DController>(entity(), *character, settings);
}

bool Physics3DCharacter::hasPhysicsCharacter() const { return character != nullptr; }

bool Physics3DCharacter::hasLocomotionController() const { return locomotion != nullptr; }

com::Character3DInterface* Physics3DCharacter::getPhysicsCharacter() {
    if (!character) {
        BL_LOG_ERROR << "Attempted to get physics character for entity " << entity() << " but it has not been created";
    }
    return character;
}

com::Character3DRigid* Physics3DCharacter::getPhysicsRigidCharacter() {
    return static_cast<com::Character3DRigid*>(getPhysicsCharacter());
}

com::Character3DVirtual* Physics3DCharacter::getPhysicsVirtualCharacter() {
    return static_cast<com::Character3DVirtual*>(getPhysicsCharacter());
}

com::Locomotion3DController* Physics3DCharacter::getLocomotionController() { return locomotion; }

} // namespace bcom
} // namespace obj
} // namespace bl

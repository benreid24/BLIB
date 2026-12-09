#ifndef BLIB_OBJECTS_COMPONENTS_PHYSICS3DCHARACTER_HPP
#define BLIB_OBJECTS_COMPONENTS_PHYSICS3DCHARACTER_HPP

#include <BLIB/Components/Character3DRigid.hpp>
#include <BLIB/Components/Character3DVirtual.hpp>
#include <BLIB/Components/Locomotion3DController.hpp>
#include <BLIB/ECS/EntityBacked.hpp>
#include <BLIB/Objects/Components/Shape3D.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
/**
 * @brief Base class for objects that may be controllable characters in the 3d physics simulation
 *
 * @ingroup Objects
 */
class Physics3DCharacter
: protected virtual ecs::EntityBacked
, protected virtual Shape3D {
public:
    /**
     * @brief Does nothing
     */
    Physics3DCharacter();

    /**
     * @brief Does nothing
     */
    virtual ~Physics3DCharacter() = default;

    /**
     * @brief Creates a 3d physics character for this object. Mutually exclusive with Physics3D
     *
     * @param settings The character settings to create with
     * @param addToSimulation True to immediately add to the simulation, false to manually add later
     * @param material The physics material to use for the character
     */
    void createPhysicsCharacterRigid(
        const com::Character3DRigid::Settings& settings,
        bool                                   addToSimulation = true,
        JPH::Ref<JPH::PhysicsMaterial>         material        = {}
    );

    /**
     * @brief Creates a 3d physics character for this object. Mutually exclusive with Physics3D
     *
     * @param settings The character settings to create with
     * @param shape The shape to use for the character
     * @param addToSimulation True to immediately add to the simulation, false to manually add later
     */
    void createPhysicsCharacterRigid(
        const com::Character3DRigid::Settings& settings,
        JPH::Ref<JPH::Shape>                   shape,
        bool                                   addToSimulation = true
    );

    /**
     * @brief Creates a virtual 3d physics character for this object. Mutually exclusive with Physics3D
     *
     * @param settings The character settings to create with
     * @param addToSimulation True to immediately add to the simulation, false to manually add later
     * @param material The physics material to use for the character
     */
    void createPhysicsCharacterVirtual(
        const com::Character3DVirtual::Settings& settings,
        bool                                     addToSimulation = true,
        JPH::Ref<JPH::PhysicsMaterial>           material        = {}
    );

    /**
     * @brief Creates a virtual 3d physics character for this object. Mutually exclusive with Physics3D
     *
     * @param settings The character settings to create with
     * @param shape The shape to use for the character
     * @param addToSimulation True to immediately add to the simulation, false to manually add later
     */
    void createPhysicsCharacterVirtual(
        const com::Character3DVirtual::Settings& settings,
        JPH::Ref<JPH::Shape>                     shape,
        bool                                     addToSimulation = true
    );

    /**
     * @brief Creates a locomotion controller on the entity. Must be called after creating the character
     *
     * @param settings The locomotion settings to use
     */
    void createLocomotionController(
        const com::Locomotion3DController::Settings& settings = com::Locomotion3DController::Settings()
    );

    /**
     * @brief Returns whether this object has a physics character
     */
    bool hasPhysicsCharacter() const;

    /**
     * @brief Returns whether this object has a locomotion controller
     */
    bool hasLocomotionController() const;

    /**
     * @brief Returns a handle to the physics character of this object
     */
    com::Character3DInterface* getPhysicsCharacter();

    /**
     * @brief Returns a handle to the rigid physics character
     */
    com::Character3DRigid* getPhysicsRigidCharacter();

    /**
     * @brief Returns a handle to the virtual physics character
     */
    com::Character3DVirtual* getPhysicsVirtualCharacter();

    /**
     * @brief Returns a handle to the locomotion controller of this object
     */
    com::Locomotion3DController* getLocomotionController();

private:
    com::Character3DInterface*   character;
    com::Locomotion3DController* locomotion;
};

} // namespace bcom
} // namespace obj
} // namespace bl

#endif

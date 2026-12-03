#ifndef BILB_OBJECTS_2D_SLIDESHOW_HPP
#define BILB_OBJECTS_2D_SLIDESHOW_HPP

#include <BLIB/Components/Slideshow.hpp>
#include <BLIB/Objects/2D/DrawableObject2D.hpp>
#include <BLIB/Objects/Components/Animation2DPlayer.hpp>
#include <BLIB/Objects/Components/OverlayScalable.hpp>
#include <BLIB/Objects/Components/Transform2D.hpp>

namespace bl
{
namespace obj
{
namespace o2d
{
/**
 * @brief Specific type of 2d animation where the texture coordinates change over time
 *
 * @ingroup Objects
 */
class Slideshow
: public DrawableObject2D<com::Slideshow>
, public bcom::Animation2DPlayer {
public:
    /**
     * @brief Does nothing
     */
    Slideshow();

    /**
     * @brief Creates the slideshow with its own player
     *
     * @param world The world to create the object in
     * @param animation The animation to use
     * @param play True to play immediately, false to start paused
     * @param forceLoop True to always loop, false defer to animation setting
     */
    Slideshow(
        engine::World&                           world,
        as::TypedRef<asi::Animation2DSetPayload> animation,
        bool                                     play      = false,
        bool                                     forceLoop = false
    );

    /**
     * @brief Creates the slideshow sharing animation state with the given slideshow
     *
     * @param world The world to create the object in
     * @param player The other slideshow to share animation state with
     */
    Slideshow(engine::World& world, const Slideshow& player);

    /**
     * @brief Creates the slideshow with its own player on an existing entity
     *
     * @param world The world to create the object in
     * @param existingEntity The entity to add the sprite components to
     * @param animation The animation to use
     * @param play True to play immediately, false to start paused
     * @param forceLoop True to always loop, false defer to animation setting
     */
    Slideshow(
        engine::World&                           world,
        ecs::Entity                              existingEntity,
        as::TypedRef<asi::Animation2DSetPayload> animation,
        bool                                     play      = false,
        bool                                     forceLoop = false
    );

    /**
     * @brief Creates the slideshow sharing animation state with the given slideshow on an existing
     *        entity
     *
     * @param world The world to create the object in
     * @param existingEntity The entity to add the sprite components to
     * @param player The other slideshow to share animation state with
     */
    Slideshow(engine::World& world, ecs::Entity existingEntity, const Slideshow& player);

    /**
     * @brief Creates the slideshow with its own player
     *
     * @param world The world to create the object in
     * @param animation The animation to use
     * @param play True to play immediately, false to start paused
     * @param forceLoop True to always loop, false defer to animation setting
     */
    void createWithUniquePlayer(
        engine::World&                           world,
        as::TypedRef<asi::Animation2DSetPayload> animation,
        bool                                     play      = false,
        bool                                     forceLoop = false
    );

    /**
     * @brief Creates the slideshow with its own player
     *
     * @param world The world to create the object in
     * @param existingEntity The entity to add the sprite components to
     * @param animation The animation to use
     * @param play True to play immediately, false to start paused
     * @param forceLoop True to always loop, false defer to animation setting
     */
    void createWithUniquePlayer(
        engine::World&                           world,
        ecs::Entity                              existingEntity,
        as::TypedRef<asi::Animation2DSetPayload> animation,
        bool                                     play      = false,
        bool                                     forceLoop = false
    );

    /**
     * @brief Creates the slideshow sharing animation state with the given slideshow
     *
     * @param world The world to create the object in
     * @param player The other slideshow to share animation state with
     */
    void createWithSharedPlayer(engine::World& world, const Slideshow& player);

    /**
     * @brief Creates the slideshow sharing animation state with the given slideshow
     *
     * @param world The world to create the object in
     * @param existingEntity The entity to add the sprite components to
     * @param player The other slideshow to share animation state with
     */
    void createWithSharedPlayer(engine::World& world, ecs::Entity existingEntity, const Slideshow& player);

    /**
     * @brief Helper method to set the scale so that the entity is a certain size
     *
     * @param size The size to scale to
     */
    virtual void scaleToSize(const glm::vec2& size) override;

protected:
    /**
     * @brief Called when the local size is queried
     */
    virtual void ensureLocalSizeUpdated() override;
};

} // namespace o2d
} // namespace obj
} // namespace bl

#endif

#ifndef BLIB_OBJECTS_2D_SPRITE_HPP
#define BLIB_OBJECTS_2D_SPRITE_HPP

#include <BLIB/Components/Sprite.hpp>
#include <BLIB/Objects/2D/DrawableObject2D.hpp>
#include <BLIB/Objects/Components/OverlayScalable.hpp>
#include <BLIB/Objects/Components/Textured.hpp>
#include <BLIB/Objects/Components/Transform2D.hpp>

namespace bl
{
namespace engine
{
class Engine;
}

namespace obj
{
namespace o2d
{
/**
 * @brief SFML-like sprite class to render images in scenes or overlays. Wraps the ECS interface
 *
 * @ingroup Objects
 */
class Sprite
: public DrawableObject2D<com::Sprite>
, public bcom::Textured {
public:
    /**
     * @brief Creates an uninitialized sprite
     */
    Sprite() = default;

    /**
     * @brief Creates the ECS backing for the sprite
     *
     * @param world The world to create the object in
     * @param texture The texture for the sprite
     * @param region The region to render from the texture
     */
    Sprite(engine::World& world, rc::res::TextureRef texture, const sf::FloatRect& region = {});

    /**
     * @brief Creates the ECS backing for the sprite on an existing entity
     *
     * @param world The world to create the object in
     * @param existingEntity The entity to add the sprite components to
     * @param texture The texture for the sprite
     * @param region The region to render from the texture
     */
    Sprite(
        engine::World&       world,
        ecs::Entity          existingEntity,
        rc::res::TextureRef  texture,
        const sf::FloatRect& region = {}
    );

    /**
     * @brief Creates the ECS backing for the sprite
     *
     * @param world The world to create the object in
     * @param texture The texture for the sprite
     * @param region The region to render from the texture
     */
    void create(engine::World& world, rc::res::TextureRef texture, const sf::FloatRect& region = {});

    /**
     * @brief Creates the ECS backing for the sprite on an existing entity
     *
     * @param world The world to create the object in
     * @param existingEntity The entity to add the sprite components to
     * @param texture The texture for the sprite
     * @param region The region to render from the texture
     */
    void create(
        engine::World&       world,
        ecs::Entity          existingEntity,
        rc::res::TextureRef  texture,
        const sf::FloatRect& region = {}
    );

    /**
     * @brief Sets the texture for this sprite. Use on already created sprites
     *
     * @param texture The texture to use
     * @param resetVertices Whether to reset vertex positions and texture coords
     */
    void setTexture(rc::res::TextureRef texture, bool resetVertices = false);

    /**
     * @brief Sets the texture for this sprite. Use on already created sprites
     *
     * @param texture The texture to use
     * @param region The region to render from the texture
     */
    void setTexture(rc::res::TextureRef texture, const sf::FloatRect region);

    /**
     * @brief Updates the texture coordinates to render with
     *
     * @param region The source region from the texture
     */
    void setTextureSource(const sf::FloatRect& region);

    /**
     * @brief Convenience method that calls setColor on the underlying component
     *
     * @param color The color to multiply the texture by
     */
    void setColor(const rc::Color& color);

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

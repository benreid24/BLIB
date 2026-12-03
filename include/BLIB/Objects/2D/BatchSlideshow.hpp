#ifndef BLIB_OBJECTS_2D_BATCHSLIDESHOW_HPP
#define BLIB_OBJECTS_2D_BATCHSLIDESHOW_HPP

#include <BLIB/Components/Animation2DPlayer.hpp>
#include <BLIB/Objects/2D/BatchedSlideshows.hpp>

namespace bl
{
namespace obj
{
namespace o2d
{
/**
 * @brief A single slideshow that is part of a batch of slideshows
 *
 * @ingroup Objects
 */
class BatchSlideshow {
public:
    /**
     * @brief Does nothing
     */
    BatchSlideshow();

    /**
     * @brief Creates the batched slideshow
     *
     * @param engine The game engine instance
     * @param batch The batch to be a part of
     * @param playerEntity The ECS entity with the Animation2DPlayer component to use
     */
    BatchSlideshow(engine::Engine& engine, BatchedSlideshows& batch, ecs::Entity playerEntity);

    /**
     * @brief Cleans up
     */
    ~BatchSlideshow();

    /**
     * @brief Creates the batched slideshow
     *
     * @param engine The game engine instance
     * @param batch The batch to be a part of
     * @param playerEntity The ECS entity with the Animation2DPlayer component to use
     */
    void create(engine::Engine& engine, BatchedSlideshows& batch, ecs::Entity playerEntity);

    /**
     * @brief Changes the player of an already created batch slideshow
     *
     * @param playerEntity The ECS entity with the Animation2DPlayer component to use
     */
    void setPlayer(ecs::Entity playerEntity);

    /**
     * @brief Returns the player entity for this animation
     */
    com::Animation2DPlayer& getPlayer();

    /**
     * @brief Helper method to scale the sprite to the given size in batch coordinates
     *
     * @param size The size to scale to
     */
    void scaleToSize(const glm::vec2& size);

    /**
     * @brief Returns the local transform of the sprite. Determines the positions of the vertices
     *        within the batch
     */
    const com::Transform2D& getLocalTransform() const { return transform; }

    /**
     * @brief Returns the local transform of the sprite. Determines the positions of the vertices
     *        within the batch. This override assumes the transform is modified and marks dirty
     */
    com::Transform2D& getLocalTransform();

    /**
     * @brief Removes the sprite from the batch
     */
    void remove();

    /**
     * @brief Returns whether or not the sprite has been created
     */
    bool isCreated() const;

    /**
     * @brief Disables auto-commit of the geometry when parameters change
     *
     * @param disable True to disable, false to auto commit. Default is false
     */
    void disableAutoCommit(bool disable);

    /**
     * @brief Manually commit the geometry to the batch. Only required if auto-commit is off
     */
    void commit();

private:
    engine::Engine*                                                    engine;
    BatchedSlideshows*                                                 owner;
    ecs::Entity                                                        playerEntity;
    com::Transform2D                                                   transform;
    rc::buf::BatchIndexBufferT<rc::prim::SlideshowVertex>::AllocHandle alloc;
    bool                                                               dirty;
    bool                                                               autoCommit;
    engine::Systems::TaskHandle                                        updateHandle;

    com::Animation2DPlayer* validatePlayer(ecs::Entity ent);
    void                    addPlayerDep();
    void                    removePlayerDep();

    void markDirty();
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

inline com::Animation2DPlayer& BatchSlideshow::getPlayer() {
    return *engine->ecs().getComponent<com::Animation2DPlayer>(playerEntity);
}

} // namespace o2d
} // namespace obj
} // namespace bl

#endif

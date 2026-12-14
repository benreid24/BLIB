#ifndef BLIB_OBJECTS_2D_SHAPES_ICONBASE_HPP
#define BLIB_OBJECTS_2D_SHAPES_ICONBASE_HPP

#include <BLIB/Objects/2D/Shapes/SingleShape.hpp>
#include <type_traits>

namespace bl
{
namespace obj
{
namespace o2d
{
namespace s2d
{
template<typename B>
class IconBase : public B {
    static_assert(std::is_base_of_v<Shape, B>, "B must derive from Shape");

public:
    /**
     * @brief The various icons that can be rendered
     */
    enum struct Type {
        /// A basic arrow that points up
        Arrow,

        /// A basic folder icon
        Folder,

        /// A plus icon. Origin is in the center
        Plus
    };

    /**
     * @brief Creates the icon
     *
     * @param type The type of icon to render
     * @param size The size of the icon
     */
    IconBase(Type type, const glm::vec2& size);

    /**
     * @brief Destroys the icon
     */
    virtual ~IconBase() = default;

    /**
     * @brief Sets the local size of the icon in world units. This is the size prior to the
     *        transform. The vertices of the icon are updated
     *
     * @param size The local size of the icon in world units
     */
    void setSize(const glm::vec2& size);

    /**
     * @brief Sets the weight of the icon. Meaning depends on icon type
     *
     * @param weight The weight of the icon
     */
    void setWeight(float weight);

    /**
     * @brief Returns the local size of the icon
     */
    const glm::vec2& getSize() const;

protected:
    Type  iconType;
    float weight;

private:
    glm::vec2 size;

    virtual unsigned int getVertexCount() const override;
    virtual void         populateVertex(unsigned int index, rc::prim::Vertex& vertex) override;
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

template<typename B>
IconBase<B>::IconBase(Type type, const glm::vec2& size)
: B()
, iconType(type)
, weight(0.1f)
, size(size) {}

template<typename B>
void IconBase<B>::setSize(const glm::vec2& s) {
    size = s;
    B::notifyDirty();
}

template<typename B>
void IconBase<B>::setWeight(float w) {
    weight = w;
    B::notifyDirty();
}

template<typename B>
const glm::vec2& IconBase<B>::getSize() const {
    return size;
}

template<typename B>
unsigned int IconBase<B>::getVertexCount() const {
    switch (iconType) {
    case Type::Arrow:
        return 7;
    case Type::Folder:
        return 6;
    case Type::Plus:
        return 12;
    default:
        BL_LOG_ERROR << "Unknown icon type: " << iconType;
        return 0;
    }
}

template<typename B>
void IconBase<B>::populateVertex(unsigned int index, rc::prim::Vertex& vertex) {
    constexpr float ArrowHeadHeight = 0.6f;
    constexpr float ArrowBodyWidth  = 0.3f;

    constexpr float FolderIndentX    = 0.4f;
    constexpr float FolderIndentY    = 0.07f;
    constexpr float FolderSlopeWidth = 0.16f;

    switch (iconType) {
    case Type::Arrow:
        switch (index) {
        case 0:
            vertex.pos.x = 0.f;
            vertex.pos.y = size.y * ArrowHeadHeight;
            break;
        case 1:
            vertex.pos.x = size.x * 0.5f;
            vertex.pos.y = 0.f;
            break;
        case 2:
            vertex.pos.x = size.x;
            vertex.pos.y = size.y * ArrowHeadHeight;
            break;
        case 3:
            vertex.pos.x = size.x * (0.5f + ArrowBodyWidth * 0.5f);
            vertex.pos.y = size.y * ArrowHeadHeight;
            break;
        case 4:
            vertex.pos.x = size.x * (0.5f + ArrowBodyWidth * 0.5f);
            vertex.pos.y = size.y;
            break;
        case 5:
            vertex.pos.x = size.x * (0.5f - ArrowBodyWidth * 0.5f);
            vertex.pos.y = size.y;
            break;
        case 6:
            vertex.pos.x = size.x * (0.5f - ArrowBodyWidth * 0.5f);
            vertex.pos.y = size.y * ArrowHeadHeight;
            break;
        }
        break;

    case Type::Folder:
        switch (index) {
        case 0:
            vertex.pos.x = 0.f;
            vertex.pos.y = 0.f;
            break;
        case 1:
            vertex.pos.x = size.x * FolderIndentX;
            vertex.pos.y = 0.f;
            break;
        case 2:
            vertex.pos.x = size.x * FolderIndentX + size.x * FolderSlopeWidth;
            vertex.pos.y = size.y * FolderIndentY;
            break;
        case 3:
            vertex.pos.x = size.x;
            vertex.pos.y = size.y * FolderIndentY;
            break;
        case 4:
            vertex.pos.x = size.x;
            vertex.pos.y = size.y;
            break;
        case 5:
            vertex.pos.x = 0.f;
            vertex.pos.y = size.y;
            break;
        }
        break;

    case Type::Plus: {
        const glm::vec2 halfSize = size * 0.5f;
        const glm::vec2 barSize  = size * weight;
        const glm::vec2 halfBar  = barSize * 0.5f;
        switch (index) {
        case 0:
            vertex.pos.x = -halfBar.x;
            vertex.pos.y = -halfSize.y;
            break;
        case 1:
            vertex.pos.x = halfBar.x;
            vertex.pos.y = -halfSize.y;
            break;
        case 2:
            vertex.pos.x = halfBar.x;
            vertex.pos.y = -halfBar.y;
            break;
        case 3:
            vertex.pos.x = halfSize.x;
            vertex.pos.y = -halfBar.y;
            break;
        case 4:
            vertex.pos.x = halfSize.x;
            vertex.pos.y = halfBar.y;
            break;
        case 5:
            vertex.pos.x = halfBar.x;
            vertex.pos.y = halfBar.y;
            break;
        case 6:
            vertex.pos.x = halfBar.x;
            vertex.pos.y = halfSize.y;
            break;
        case 7:
            vertex.pos.x = -halfBar.x;
            vertex.pos.y = halfSize.y;
            break;
        case 8:
            vertex.pos.x = -halfBar.x;
            vertex.pos.y = halfBar.y;
            break;
        case 9:
            vertex.pos.x = -halfSize.x;
            vertex.pos.y = halfBar.y;
            break;
        case 10:
            vertex.pos.x = -halfSize.x;
            vertex.pos.y = -halfBar.y;
            break;
        case 11:
            vertex.pos.x = -halfBar.x;
            vertex.pos.y = -halfBar.y;
            break;
        default:
            break;
        }
    }
    }
}

} // namespace s2d
} // namespace o2d
} // namespace obj
} // namespace bl

#endif

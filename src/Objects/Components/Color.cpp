#include <BLIB/Objects/Components/Color.hpp>

#include <BLIB/Engine/Engine.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
void Color::addColor(const rc::Color& c) {
    if (!color) { color = engine().ecs().emplaceComponent<com::Color>(entity(), c); }
    else { color->setColor(c); }
}

} // namespace bcom
} // namespace obj
} // namespace bl

#ifndef BLIB_INPUT_MOUSESTATE_HPP
#define BLIB_INPUT_MOUSESTATE_HPP

namespace bl
{
namespace input
{
/**
 * @brief Represents the possible states of the mouse
 *
 * @ingroup Input
 */
enum struct MouseState {
    Default,
    CapturedVisible,
    CapturedHidden
};

} // namespace input
} // namespace bl

#endif

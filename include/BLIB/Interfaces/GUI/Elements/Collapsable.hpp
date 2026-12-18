#ifndef BLIB_INTERFACES_GUI_ELEMENTS_COLLAPSABLE_HPP
#define BLIB_INTERFACES_GUI_ELEMENTS_COLLAPSABLE_HPP

#include <BLIB/Interfaces/GUI/Elements/Box.hpp>
#include <BLIB/Interfaces/GUI/Elements/Label.hpp>

namespace bl
{
namespace gui
{
/**
 * @brief Utility component comprised of a header container and a content container. Content gets added or removed when
 *        the header is clicked
 *
 * @ingroup GUI
 */
class Collapsable : public Box {
public:
    typedef std::shared_ptr<Collapsable> Ptr;

    /**
     * @brief Creates a new collapsable element
     *
     * @param isOpen Whether the content should be open by default
     */
    static Ptr create(bool isOpen = true);

    /**
     * @brief Destroys the collapsable element
     */
    virtual ~Collapsable() = default;

    /**
     * @brief Returns the header container
     */
    Box& getHeader() { return *header; }

    /**
     * @brief Returns the content container
     */
    Box& getContent() { return *content; }

    /**
     * @brief Returns whether the content is currently open
     */
    bool isOpened() const { return isOpen; }

    /**
     * @brief Sets whether the content is open or closed
     *
     * @param opened True to open the content, false to close it
     */
    void setOpened(bool opened);

    /**
     * @brief Returns the signal that is fired when the content is opened
     */
    Signal& getOpenSignal() { return openSignal; }

    /**
     * @brief Returns the signal that is fired when the content is closed
     */
    Signal& getCloseSignal() { return closeSignal; }

private:
    Signal     openSignal;
    Signal     closeSignal;
    Box::Ptr   header;
    Box::Ptr   content;
    Label::Ptr toggleLabel;
    bool       isOpen;

    Collapsable(bool isOpen = false);
};

} // namespace gui
} // namespace bl

#endif

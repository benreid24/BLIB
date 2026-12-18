#include <BLIB/Interfaces/GUI/Elements/Collapsable.hpp>

#include <BLIB/Interfaces/GUI/Elements/Button.hpp>
#include <BLIB/Interfaces/GUI/Packers/LinePacker.hpp>

namespace bl
{
namespace gui
{
namespace
{
const char* getToggleSymbol(bool isOpen) { return isOpen ? "-" : "^"; }
} // namespace

Collapsable::Ptr Collapsable::create(bool isOpen) { return Ptr(new Collapsable(isOpen)); }

Collapsable::Collapsable(bool startOpen)
: Box(LinePacker::create(LinePacker::Vertical))
, isOpen(startOpen) {
    Box::Ptr headerOuter = Box::create(LinePacker::create(LinePacker::Horizontal));
    headerOuter->overrideHighlightBehavior(rdr::Component::HighlightState::HighlightedByMouse);
    headerOuter->getSignal(Event::LeftClicked).willAlwaysCall([this](const Event&, Element*) { setOpened(!isOpen); });

    header = Box::create(LinePacker::create(LinePacker::Horizontal));
    header->overrideHighlightBehavior(rdr::Component::HighlightState::HighlightedByMouse);
    header->getSignal(Event::LeftClicked).willAlwaysCall([this](const Event&, Element*) { setOpened(!isOpen); });
    headerOuter->pack(header, true, true);

    Box::Ptr headerRight = Box::create(LinePacker::create(LinePacker::Horizontal));
    toggleLabel          = Label::create(getToggleSymbol(isOpen));
    const auto req       = toggleLabel->getRequisition();
    toggleLabel->setRequisition({req.x * 1.f, req.y * 1.2f});
    Button::Ptr toggle = Button::create(toggleLabel);
    toggle->getSignal(Event::LeftClicked).willAlwaysCall([this](const Event&, Element*) { setOpened(!isOpen); });
    headerRight->pack(toggle, false, true);
    headerOuter->pack(headerRight, false, true);
    pack(headerOuter, true, false);

    content = Box::create(LinePacker::create(LinePacker::Vertical));
    if (startOpen) { pack(content, true, true); }
}

void Collapsable::setOpened(bool opened) {
    if (opened == isOpen) { return; }
    isOpen = opened;

    toggleLabel->setText(getToggleSymbol(isOpen));
    if (isOpen) {
        pack(content, true, true);
        openSignal(Event(Event::Unknown), this);
    }
    else {
        content->remove();
        closeSignal(Event(Event::Unknown), this);
    }
}

} // namespace gui
} // namespace bl

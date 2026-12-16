#ifndef BLIB_DEBUG_QUICKDISPLAY_HPP
#define BLIB_DEBUG_QUICKDISPLAY_HPP

#include <BLIB/Render/Color.hpp>
#include <string>

namespace bl
{
namespace debug
{
class Plugin;

class QuickDisplay {
public:
    class Line {
    public:
        void setText(const std::string& text);

        void setColor(const rc::Color& color);

    private:
        // TODO
    };

    class Section {
    public:
        void requestLines(unsigned int count);

        Line& getLine(unsigned int index);

        void removeLine(unsigned int index);

        void setTitle(const std::string& title);

    private:
        Plugin* owner;
        // TODO
    };

    Section& getSection(Plugin& requester);

    void removeSection(Plugin& requester);

private:
};

} // namespace debug
} // namespace bl

#endif

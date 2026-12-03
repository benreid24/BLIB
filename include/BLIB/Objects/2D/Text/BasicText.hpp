#ifndef BLIB_OBJECTS_2D_TEXT_BASICTEXT_HPP
#define BLIB_OBJECTS_2D_TEXT_BASICTEXT_HPP

#include <BLIB/Assets/Builtin/FontPayload.hpp>
#include <BLIB/Assets/TypedRef.hpp>
#include <BLIB/Components/Mesh.hpp>
#include <BLIB/Objects/DrawableObject.hpp>
#include <BLIB/Render/Primitives/Vertex.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/String.hpp>
#include <glm/glm.hpp>
#include <string>

namespace bl
{
namespace obj
{
namespace o2d
{
class Text;

namespace txt
{
/**
 * @brief Drawable for a single section of text. Similar to sf::Text. Do not use directly, use Text
 *        class to create and manage BasicText segments
 *
 * @ingroup Objects
 */
class BasicText {
public:
    /**
     * @brief Creates a basic text object with sane defaults
     *
     * @param owner The owning Text object
     */
    BasicText(bl::obj::o2d::Text& owner);

    /**
     * @brief Sets the content of this text
     *
     * @param content The content to render
     */
    void setString(const sf::String& content);

    /**
     * @brief Returns the string that will be rendered
     */
    const sf::String& getString() const;

    /**
     * @brief Returns the string that will be rendered, including newlines added for wrapping
     */
    const sf::String& getWordWrappedString() const;

    /**
     * @brief Sets the style of the text. See sf::Text::Style
     *
     * @param style A combination of sf::Text::Style flags
     */
    void setStyle(std::uint32_t style);

    /**
     * @brief Returns the style of the rendered text
     */
    std::uint32_t getStyle() const;

    /**
     * @brief Sets the color of the text
     *
     * @param color The color of the rendered text
     */
    void setFillColor(const rc::Color& color);

    /**
     * @brief Returns the color of the text
     */
    const rc::Color& getFillColor() const;

    /**
     * @brief Sets the color of the outline around the text
     *
     * @param color The color of the outline if the thickness is greater than 0
     */
    void setOutlineColor(const rc::Color& color);

    /**
     * @brief Returns the color of the text outline
     */
    const rc::Color& getOutlineColor() const;

    /**
     * @brief Sets the character size of the text
     *
     * @param size Point size of the rendered text
     */
    void setCharacterSize(unsigned int size);

    /**
     * @brief Returns the character size of the text
     */
    unsigned int getCharacterSize() const;

    /**
     * @brief Set the outline thickness in pixels
     *
     * @param thickness The outline thickness in pixels
     */
    void setOutlineThickness(unsigned int thickness);

    /**
     * @brief Returns the outline thickness of the text in pixels
     */
    unsigned int getOutlineThickness() const;

    /**
     * @brief Returns the width of glyphs when using the given font
     *
     * @param font The font to get the glyph width for
     * @return The glyph width in local units
     */
    float computeGlyphWidth(as::TypedRef<asi::FontPayload> font) const;

    /**
     * @brief Returns the letter spacing when using the given font
     *
     * @param font The font to get the letter spacing for
     * @return The letter spacing in local units
     */
    float computeLetterSpacing(as::TypedRef<asi::FontPayload> font) const;

    /**
     * @brief Returns the width of whitespace when using the given font
     *
     * @param font The font to get the whitespace width for
     * @return The whitespace width in local units
     */
    float computeWhitespaceWidth(as::TypedRef<asi::FontPayload> font) const;

    /**
     * @brief Returns the line spacing when using the given font
     *
     * @param font The font to get the line spacing for
     * @return The line spacing in local units
     */
    float computeLineSpacing(as::TypedRef<asi::FontPayload> font) const;

    /**
     * @brief Returns the glyph for the given character using the settings from this text
     *
     * @param font The font to use
     * @param code The character to get the glyph for
     * @return The glyph of the given character
     */
    const sf::Glyph& getGlyph(as::TypedRef<asi::FontPayload> font, std::uint32_t code) const;

private:
    bl::obj::o2d::Text& owner;
    sf::String          content;
    sf::String          wordWrappedContent;
    std::uint32_t       style;
    rc::Color           fillColor;
    rc::Color           outlineColor;
    unsigned int        fontSize;
    unsigned int        outlineThickness;
    float               letterSpacingFactor;
    float               lineSpacingFactor;
    float               cachedLineHeight;

    glm::vec2     cachedPos;
    sf::FloatRect cachedBounds;

    std::uint32_t refreshVertices(
        as::TypedRef<asi::FontPayload> font,
        rc::prim::Vertex*              vertices,
        glm::vec2&                     cornerPos
    );
    glm::vec2 advanceCharacterPos(
        as::TypedRef<asi::FontPayload> font,
        glm::vec2                      pos,
        std::uint32_t                  curChar,
        std::uint32_t                  prevChar
    ) const;
    const sf::FloatRect& getBounds() const;
    glm::vec2            findCharacterPos(as::TypedRef<asi::FontPayload> font, unsigned int index) const;

    friend class bl::obj::o2d::Text;
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

inline const sf::String& BasicText::getString() const { return content; }

inline const sf::String& BasicText::getWordWrappedString() const { return wordWrappedContent; }

inline std::uint32_t BasicText::getStyle() const { return style; }

inline const rc::Color& BasicText::getFillColor() const { return fillColor; }

inline const rc::Color& BasicText::getOutlineColor() const { return outlineColor; }

inline unsigned int BasicText::getCharacterSize() const { return fontSize; }

inline unsigned int BasicText::getOutlineThickness() const { return outlineThickness; }

inline const sf::FloatRect& BasicText::getBounds() const { return cachedBounds; }

inline float BasicText::computeGlyphWidth(as::TypedRef<asi::FontPayload> font) const {
    return font->getGlyph(L' ', fontSize, (style & sf::Text::Bold) != 0).advance;
}

inline float BasicText::computeLetterSpacing(as::TypedRef<asi::FontPayload> font) const {
    return (computeGlyphWidth(font) / 3.f) * (letterSpacingFactor - 1.f);
}

inline float BasicText::computeWhitespaceWidth(as::TypedRef<asi::FontPayload> font) const {
    return computeGlyphWidth(font) + computeLetterSpacing(font);
}

inline float BasicText::computeLineSpacing(as::TypedRef<asi::FontPayload> font) const {
    return font->getLineSpacing(fontSize) * lineSpacingFactor;
}

} // namespace txt
} // namespace o2d
} // namespace obj
} // namespace bl

#endif

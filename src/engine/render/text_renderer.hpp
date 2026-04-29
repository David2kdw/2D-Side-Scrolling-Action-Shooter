//code referenced from https://learnopengl.com/In-Practice/Text-Rendering
#pragma once

#include <map>
#include <string>
#include <glm/glm.hpp>
#include "engine/common/common.hpp"

#include <ft2build.h>
#include FT_FREETYPE_H

struct Character {
    unsigned int TextureID;  // ID handle of the glyph texture
    glm::ivec2   Size;       // Size of glyph
    glm::ivec2   Bearing;    // Offset from baseline to left/top of glyph
    unsigned int Advance;    // Offset to advance to next glyph
};

class TextRenderer
{
public:
    std::map<char, Character> Characters; 
    unsigned int TextShader;
    TextRenderer();

    ~TextRenderer();

    void load(std::string font, unsigned int fontSize);

    void renderText(std::string text, float x, float y, float size, glm::vec3 color);
    static float measureLoadedTextWidth(const std::string& text, float size);
private:
    static std::map<char, Character> loaded_characters_;

    unsigned int VAO, VBO;
};

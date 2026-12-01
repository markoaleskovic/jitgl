#pragma once
#include <map>
#include <string>
#include <string_view>
#include <vector>

// 1-based line -> message, in the form the text editor expects.
using ErrorMarkerMap = std::map<int, std::string>;

// A '#type' section of shader.glsl. lineOrigins[i] is the 1-based line in
// shader.glsl that line i + 1 of `text` came from.
struct ShaderSection {
    std::string text;
    std::vector<int> lineOrigins;
};

struct ShaderSections {
    ShaderSection vertex;
    ShaderSection fragment;
};

// Splits shader.glsl on its '#type vertex' / '#type fragment' directives.
ShaderSections ParseShaderSections(std::string_view shaderSource);

// Appends to an existing message on the same line instead of replacing it.
void AddErrorMarker(ErrorMarkerMap* markers, int line, const std::string& message);

// Extracts the errors clang reported against `userSourceName` (the name given
// to user code by a #line directive). An error inside a header is attributed
// to the first note that points back at user code.
ErrorMarkerMap ParseClangErrors(std::string_view log, std::string_view userSourceName);

// Adds the errors in a GLSL driver log to `markers`, mapped back to
// shader.glsl. Errors without a usable line go on the section's first line.
void AddGlslErrors(std::string_view log,
                   const ShaderSection& section,
                   std::string_view label,
                   ErrorMarkerMap* markers);

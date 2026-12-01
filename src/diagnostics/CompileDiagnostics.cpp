#include "diagnostics/CompileDiagnostics.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <optional>

namespace {
    std::string_view Trim(std::string_view text) {
        while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
            text.remove_prefix(1);
        }
        while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
            text.remove_suffix(1);
        }
        return text;
    }

    template <typename Fn>
    void ForEachLine(std::string_view text, Fn&& fn) {
        std::size_t cursor = 0;
        while (cursor <= text.size()) {
            const std::size_t lineEnd = text.find('\n', cursor);
            if (lineEnd == std::string_view::npos) {
                fn(text.substr(cursor));
                return;
            }
            fn(text.substr(cursor, lineEnd - cursor));
            cursor = lineEnd + 1;
        }
    }

    // Reads a positive integer off the front of `text` and consumes it.
    std::optional<int> ConsumeInt(std::string_view* text) {
        int value = 0;
        const auto [end, error] = std::from_chars(text->data(), text->data() + text->size(), value);
        if (error != std::errc{} || value <= 0) {
            return std::nullopt;
        }
        text->remove_prefix(static_cast<std::size_t>(end - text->data()));
        return value;
    }

    // Line of a "name:LINE:" or "name:LINE:COL:" diagnostic prefix.
    std::optional<int> UserLine(std::string_view line, std::string_view userSourceName) {
        if (!line.starts_with(userSourceName)) {
            return std::nullopt;
        }
        line.remove_prefix(userSourceName.size());
        if (!line.starts_with(':')) {
            return std::nullopt;
        }
        line.remove_prefix(1);
        const auto number = ConsumeInt(&line);
        return (number && line.starts_with(':')) ? number : std::nullopt;
    }

    // Line number from the driver dialects in common use:
    //   Mesa:      "0:LINE(COL): error: ..."
    //   NVIDIA:    "0(LINE) : error C9999: ..."
    //   AMD/Intel: "ERROR: 0:LINE: ..."
    std::optional<int> GlslLine(std::string_view line) {
        if (line.starts_with("ERROR:")) {
            line = Trim(line.substr(6));
        }
        if (line.size() < 2 || line[0] != '0' || (line[1] != ':' && line[1] != '(')) {
            return std::nullopt;
        }
        line.remove_prefix(2);
        return ConsumeInt(&line);
    }

    bool MentionsError(std::string_view line) {
        // Only the severity matters, so a warning that quotes "error" is skipped.
        std::string lower;
        lower.reserve(line.size());
        for (const char ch : line) {
            lower.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
        }
        const std::size_t error = lower.find("error");
        return error != std::string::npos && error < lower.find("warning");
    }
}

ShaderSections ParseShaderSections(std::string_view shaderSource) {
    ShaderSections sections;
    ShaderSection* current = nullptr;
    int lineNumber = 0;

    ForEachLine(shaderSource, [&](std::string_view line) {
        ++lineNumber;
        if (const std::string_view trimmed = Trim(line); trimmed.starts_with("#type")) {
            if (trimmed.find("vertex") != std::string_view::npos) {
                current = &sections.vertex;
            } else if (trimmed.find("fragment") != std::string_view::npos) {
                current = &sections.fragment;
            } else {
                current = nullptr;
            }
            return;
        }
        if (current != nullptr) {
            current->text.append(line);
            current->text.push_back('\n');
            current->lineOrigins.push_back(lineNumber);
        }
    });
    return sections;
}

void AddErrorMarker(ErrorMarkerMap* markers, int line, const std::string& message) {
    auto [it, inserted] = markers->try_emplace(line, message);
    if (!inserted) {
        it->second += "\n" + message;
    }
}

ErrorMarkerMap ParseClangErrors(std::string_view log, std::string_view userSourceName) {
    constexpr std::string_view kError = "error: ";

    ErrorMarkerMap markers;
    // Set while the latest error was outside user code and not yet attributed.
    std::string headerError;

    ForEachLine(log, [&](std::string_view line) {
        const std::size_t error = line.find(kError);
        const std::size_t note = line.find("note: ");
        const std::size_t warning = line.find("warning: ");
        const auto userLine = UserLine(line, userSourceName);

        if (error != std::string_view::npos && error < note && error < warning) {
            const std::string message(Trim(line.substr(error + kError.size())));
            headerError.clear();
            if (userLine) {
                AddErrorMarker(&markers, *userLine, message);
            } else {
                headerError = message;
            }
        } else if (warning != std::string_view::npos && warning < note) {
            // Notes that follow belong to the warning.
            headerError.clear();
        } else if (note != std::string_view::npos && userLine && !headerError.empty()) {
            AddErrorMarker(&markers, *userLine, headerError);
            headerError.clear();
        }
    });
    return markers;
}

void AddGlslErrors(std::string_view log,
                   const ShaderSection& section,
                   std::string_view label,
                   ErrorMarkerMap* markers) {
    const std::string prefix = "[" + std::string(label) + "] ";
    const int firstLine = section.lineOrigins.empty() ? 1 : section.lineOrigins.front();
    bool addedAny = false;

    ForEachLine(log, [&](std::string_view rawLine) {
        const std::string_view line = Trim(rawLine);
        const auto sectionLine = GlslLine(line);
        if (!sectionLine || !MentionsError(line)) {
            return;
        }
        int origin = firstLine;
        if (!section.lineOrigins.empty()) {
            // Errors at end-of-input can be reported one past the last line.
            const std::size_t index = std::min(static_cast<std::size_t>(*sectionLine),
                                               section.lineOrigins.size()) - 1;
            origin = section.lineOrigins[index];
        }
        AddErrorMarker(markers, origin, prefix + std::string(line));
        addedAny = true;
    });

    if (!addedAny) {
        const std::string_view message = Trim(log);
        AddErrorMarker(markers, firstLine,
                       prefix + (message.empty() ? "Shader failed to compile." : std::string(message)));
    }
}

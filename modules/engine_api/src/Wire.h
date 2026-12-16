#pragma once

// What more than one of the wire's four files needs.
//
// Minimal JSON writing, and reading flat text back off the wire. The engine has
// no serialisation of its own and should not grow any: how results are encoded
// is the shell's business, which is what this whole module is.
//
// The bar for living here is **two callers in two different files**. A helper
// only one of them uses stays in that file, in its own anonymous namespace,
// where it can be read beside the call that wants it - which is why this is a
// short header and not a second engine.
//
// Header-only and `inline` throughout: every one of these is a few lines, and a
// `Wire.cpp` holding ten of them would be a translation unit that exists to
// hold a translation unit.

#include "jazz/core/Scale.h"
#include "jazz/core/VoicingAnalyzer.h"

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace jazz::api::wire
{

/*  Named one at a time rather than with `using namespace jazz::core`, which a
    header has no business doing to every file that includes it. */
using jazz::core::Accidental;
using jazz::core::FindingSeverity;
using jazz::core::Scale;
using jazz::core::VoicingType;

/** The voicing shape a key off the wire names, if it names one.

    Here rather than in `VoicingApi.cpp` because chord practice and the drills
    both take a shape from the page and neither may have its own spelling of
    `"twohanded"` - two copies of this is how one shell starts drilling a
    different shape from the one the player picked.

    `std::nullopt` means **any shape**, which is what chord practice sends when
    it is reading a chart rather than drilling. The two callers want opposite
    things from that: `analyseVoicing` passes it straight to the analyser, and a
    drill treats it as an error, because a drill that does not name a shape has
    no honest verdict to give (`Drill.h` says why).

    **This pair is a round trip, not a menu.** `spread` is in it because a
    drill set sends the shape of every task it holds and the page sends that
    same shape back, so the mapping has to be total over the shapes a task can
    carry - but chord practice's picker offers five, and `spread` is not one of
    them. `EngineApiTests.cpp` pins both halves through the public wire: every
    key `drillSets()` writes is one `drillAttempt` accepts, and so is each of
    the five the picker really sends.
*/
inline std::optional<VoicingType> practiseTypeFor (const char* key)
{
    const std::string name = key != nullptr ? key : "";

    if (name == "shell")      return VoicingType::shell;
    if (name == "root")       return VoicingType::rootPosition;
    if (name == "rootless")   return VoicingType::rootlessLeftHand;
    if (name == "twohanded")  return VoicingType::twoHandedRootless;
    if (name == "solo")       return VoicingType::solo;
    if (name == "spread")     return VoicingType::spread;

    return std::nullopt;  // "any": read the chart, do not drill a shape
}

/** The key `practiseTypeFor` reads, written back out.

    A drill set sends the shape of every task it holds, so the page has to be
    able to send the same shape back on the attempt - and a page holding its
    own table of five strings is the drift the engine's catalogues exist to
    prevent.
*/
inline std::string practiseTypeKey (VoicingType type)
{
    switch (type)
    {
        case VoicingType::shell:             return "shell";
        case VoicingType::rootPosition:      return "root";
        case VoicingType::rootlessLeftHand:  return "rootless";
        case VoicingType::twoHandedRootless: return "twohanded";
        case VoicingType::solo:              return "solo";
        case VoicingType::spread:            return "spread";

        case VoicingType::unknown:
        case VoicingType::singleNote:        break;
    }

    return "any";
}

inline std::string quoted (const std::string& text)
{
    std::string out = "\"";

    for (auto c : text)
    {
        switch (c)
        {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (static_cast<unsigned char> (c) < 0x20)
                    out += ' ';
                else
                    out += c;
        }
    }

    return out + "\"";
}

template <typename Item, typename Fn>
std::string jsonArray (const std::vector<Item>& items, Fn&& toJson)
{
    std::string out = "[";

    for (std::size_t i = 0; i < items.size(); ++i)
    {
        if (i > 0)
            out += ",";

        out += toJson (items[i]);
    }

    return out + "]";
}

inline std::string jsonError (const std::string& message)
{
    return "{\"ok\":false,\"error\":" + quoted (message) + "}";
}

/** Was a static buffer when these returned `const char*` for C. The
    answers are std::string now, so this is the identity - kept only so
    every entry point below reads exactly as it did before the move.
*/
inline std::string hold (std::string&& json)
{
    return std::move (json);
}

inline std::vector<int> parseNoteList (const std::string& csv)
{
    std::vector<int> notes;
    std::string current;

    /*  A note that will not read is dropped, not thrown over.

        `readHit` wraps its own three conversions and then calls this one
        *outside* that try, so a hit whose notes were rubbish threw straight
        through `compHit` and out of the shell. Both shells now catch as
        well, but the reader should not be the thing that needs catching.

        Dropping is the same answer `coverageOf` gives a chord symbol it
        cannot name: the caller gets a shorter list, which every analyser
        here already handles, because an empty one is an ordinary case. */
    const auto flush = [&notes, &current]
    {
        if (! current.empty())
        {
            try
            {
                notes.push_back (std::stoi (current));
            }
            catch (...)
            {
                // Not a note. The list is shorter by one.
            }

            current.clear();
        }
    };

    for (auto c : csv)
    {
        if (c == ',' || c == ' ')
            flush();
        else
            current += c;
    }

    flush();
    return notes;
}

/** A number the engine may not have. Null rather than zero: nothing played
    is not nought out of a hundred, and a page drawing a nought would say
    exactly the thing the engine was careful not to. */
inline std::string orNull (const std::optional<int>& value)
{
    return value.has_value() ? std::to_string (*value) : std::string ("null");
}

/** The harmony a take was played over, as the two masks a practice row
    stores.

    On the take rather than worked out by a shell, because which quality
    "Am7b5" is is theory and CLAUDE.md puts theory in the engine. A page
    parsing chord symbols for itself is a second chord reader, and it would
    be wrong about the first symbol somebody spells unusually.
*/
inline std::string coverageJson (unsigned int qualities, unsigned int roots)
{
    return ",\"qualities\":" + std::to_string (qualities)
         + ",\"roots\":" + std::to_string (roots);
}

inline std::string severityName (FindingSeverity severity)
{
    switch (severity)
    {
        case FindingSeverity::problem:    return "problem";
        case FindingSeverity::suggestion: return "suggestion";
        case FindingSeverity::good:       break;
    }

    return "good";
}

/** Splits on one character, keeping empty fields - an empty field is a value
    in this grammar, not a gap. */
inline std::vector<std::string> splitOn (const std::string& text, char separator)
{
    std::vector<std::string> fields { "" };

    for (auto c : text)
    {
        if (c == separator)
            fields.push_back ("");
        else
            fields.back() += c;
    }

    return fields;
}

/** A whole number inside a stated range, or nothing at all.

    Refuses rather than clamps, and refuses trailing rubbish as well as an
    out-of-range value. A tick of 900 is not a tick this reader should round
    down to 23 - it is a message that did not mean what it says, and comping
    something plausible out of it is how a shell's bug becomes a mystery about
    the band. Clamping belongs where a value is *computed*; this is where one
    is *received*.
*/
inline std::optional<int> numberIn (const std::string& text, int low, int high)
{
    if (text.empty())
        return {};

    try
    {
        std::size_t read = 0;
        const auto value = std::stoi (text, &read);

        if (read != text.size() || value < low || value > high)
            return {};

        return value;
    }
    catch (...)
    {
        return {};
    }
}

/** A scale's title, taken from the scale's **own** first note.

    `Scale::name` spells its tonic from the accidental it is handed, which is
    one answer, while `noteNames` derives the scale's letters, which is another
    - and they can differ. That is not hypothetical: it is the shape of the bug
    fixed one change ago ("F# Blues Scale - Gb A B C Db E", a title and its
    notes disagreeing on one line), arriving from the other side now that every
    scale with a letter pattern derives its own spelling.

    Building the title out of the first note settles it **by construction**
    rather than by handing the same hint to two places and hoping. @p preferred
    still reaches `noteNames`, where it steers the scales that have no letters
    of their own.

    Here rather than in either caller because both the drills and the bar
    dialog want it, which is this header's stated bar.
*/
inline std::string scaleTitle (const Scale& scale,
                               std::optional<Accidental> preferred = std::nullopt)
{
    const auto names = scale.noteNames (preferred);

    if (scale.definition == nullptr || names.empty())
        return scale.name (preferred.value_or (Accidental::flats));

    return names.front() + " " + scale.definition->name;
}

/** A reach off the wire, made usable.

    Zero or less means "the hand the engine assumes", which is what a shell
    with no setting for it sends and what an older one effectively sent.

    Anything else is **clamped rather than refused**, which is the opposite of
    what `numberIn` does to a tick and right for the opposite reason: a tick of
    900 is a message that did not mean what it says, while a reach is a
    preference with no wrong answer, and a player who typed two semitones has
    mistyped rather than broken anything.

    The floor is deliberately **below any real hand** - a fourth - rather than
    at the smallest plausible one. Clamping *upwards* is the dangerous
    direction: it would hand somebody tasks their hand cannot do, which is the
    exact failure `canBePlayed` exists to prevent. A floor of 5 keeps the
    honest "this set is out of reach for you" answer reachable; an earlier
    floor of 7 had quietly made it impossible to get, because 7 is also where
    the rootless ii-V-I becomes playable.

    Here rather than in `DrillApi.cpp`, where it was written, because chord
    practice's reading takes a reach too now: two callers in two different files
    is this header's stated bar, and a hand is one thing whichever frame is
    asking. Two copies of this clamp is how a declared tenth comes to mean one
    thing in a drill and another over a chart.
*/
inline int reachFrom (int reachSemitones)
{
    if (reachSemitones <= 0)
        return jazz::core::oneHandByDefault;

    return std::max (5, std::min (24, reachSemitones));
}

} // namespace jazz::api::wire

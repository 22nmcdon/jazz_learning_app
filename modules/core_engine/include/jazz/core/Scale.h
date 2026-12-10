#pragma once

#include "jazz/core/Pitch.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace jazz::core
{

/** The parent collection a scale belongs to. Grouping modes by parent lets the
    UI offer "other modes of this scale" without hard-coding relationships.
*/
enum class ScaleFamily
{
    major,
    melodicMinor,
    harmonicMinor,
    symmetric,
    pentatonic,
    bebop
};

/** A scale shape, independent of the key it is played in. */
struct ScaleDefinition
{
    std::string name;            ///< "Lydian Dominant"
    ScaleFamily family {};
    std::vector<int> intervals;  ///< semitones above the tonic, starting at 0

    /** Which letter names each degree, counting from the tonic's own letter.
        Empty for a scale that fits seven letters, which derives them instead.

        **Content, and it carries a source**, on the terms `VoicingCatalogue.h`
        sets: a scale with more or fewer notes than letters has no arithmetic
        that settles its spelling, because minimising accidentals ties. So the
        nine that need one say which letter each degree takes and why, and the
        catalogue is where the reasoning sits.

        A pattern rather than a list of names, so one entry covers all twelve
        keys: `spelled()` works out the accidental from the letter and the
        pitch. **A repeated number is a repeated letter**, which is what an
        eight-note scale needs - bebop dominant's `0 1 2 3 4 5 6 6` is the
        Mixolydian letters with the seventh used twice, Bb and then B.
    */
    std::vector<int> letters;
};

/** A scale definition rooted on a specific pitch: "Bb Lydian Dominant". */
struct Scale
{
    const ScaleDefinition* definition {};
    PitchClass tonic {};

    std::string name (Accidental accidental = Accidental::flats) const;

    /** Bitmask of the pitch classes in this scale, bit 0 = C. */
    std::uint16_t pitchClassMask() const;

    /** The scale's pitches as absolute pitch classes, tonic first. */
    std::vector<PitchClass> pitchClasses() const;

    /** The scale spelled the way a musician would write it, tonic first.

        A seven-note scale uses each letter once, so G Lydian Dominant reads
        G A B C# D E F rather than G A B Db D E F. Scales that do not map onto
        seven letters - pentatonics, whole tone, diminished, bebop - fall back
        to plain sharp or flat names.

        @param preferred  which way to spell that **fallback**. Nothing keeps
                 the per-tonic guess this has always made.

        **A seven-note scale ignores it, and that asymmetry is the point.** Its
        letters are already determined by the arithmetic above, so there is
        nothing left to prefer: asking A harmonic minor for flats would have to
        answer `A B C D E F Ab` for a scale whose seventh is G#, which is not a
        spelling anybody wants. A preference steers the guess and never
        overrules a derivation. A test pins both halves.

        This exists because a caller that asked `name()` for sharps used to get
        its notes in flats - "F# Blues Scale - Gb A B C Db E", the title and the
        notes disagreeing on one line, because the two decided separately.
    */
    std::vector<std::string> noteNames (std::optional<Accidental> preferred = std::nullopt) const;

    /** How this scale writes @p pitchClass, in or out of the scale.

        The question every display site actually has, answered in one place
        rather than by each caller reaching for `pitchClassName` and picking an
        accidental for itself.

        @param insteadOf  the note that was wanted where @p pitchClass was
                 played, when there is one.

        Three steps:

        1. **In the scale** - its own letter, from `noteNames()`. So the 6th of
           F# Locrian natural 2 is `G#`, not the `Ab` a bare pitch-class name
           gives it against a scale that calls it G#.
        2. **Out of it, a semitone from @p insteadOf** - that degree's letter,
           raised or lowered. Expected `F` and played a semitone above it is
           `F#`, because the note is being named against the thing it was played
           instead of.
        3. **Otherwise** - a plain name, spelled the way the fallback would.

        **Step 2 is relative rather than absolute on purpose.** A blanket "spell
        a chromatic note sharp" gives #1 #2 #4 #5 #6 over a major scale where
        the convention is b2 b3 #4 b6 b7 - right once in five. Naming the note
        against the degree it displaced gets the common cases right without a
        table of conventions nobody can check.
    */
    std::string spell (PitchClass pitchClass,
                       std::optional<PitchClass> insteadOf = std::nullopt) const;

    bool contains (PitchClass pitchClass) const;
};

/** A named vocabulary to solo out of: which families of scale are in play.

    The catalogue holds 29 shapes and a player working on one thing does not
    want all of them. A style is how that choice is offered - "the modes",
    "bebop" - and it is curated here rather than in a UI, because which scales
    belong together is theory and the shells hold none.

    Styles are built out of `ScaleFamily` rather than listing scales by name, so
    a shape added to the catalogue joins the style it belongs to by itself and
    cannot be forgotten.
*/
struct ScaleStyle
{
    std::string key;       ///< stable across versions; what a shell stores
    std::string name;      ///< "The modes"
    std::string summary;   ///< one line, for the menu
    std::vector<ScaleFamily> families;  ///< empty means every family

    bool includes (ScaleFamily family) const;
};

/** Every style, in the order a menu should offer them: the plainest first. */
const std::vector<ScaleStyle>& scaleStyles();

/** Looks a style up by key. Null for an unknown one - which a caller should
    read as "no style", not as an error: a stored key from an older version
    should widen the choice, never empty it. */
const ScaleStyle* findScaleStyle (std::string_view key);

/** Every scale shape the engine knows about. */
const std::vector<ScaleDefinition>& scaleCatalogue();

/** Looks a definition up by name, or nullptr if it is not in the catalogue. */
const ScaleDefinition* findScaleDefinition (std::string_view name);

/** The other modes of the same parent scale, for the "related scales" list. */
std::vector<Scale> modesOf (const Scale& scale);

} // namespace jazz::core

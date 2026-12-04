#pragma once

#include "jazz/core/Pitch.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace jazz::core
{

/** The basic triad/seventh family a chord belongs to. Extensions and alterations
    are carried separately so a symbol like "C7alt" is one quality plus colours.
*/
enum class ChordQuality
{
    major,          ///< C, Cmaj7, C6
    minor,          ///< Cm, Cm7, Cm6
    dominant,       ///< C7, C13, C7alt
    halfDiminished, ///< Cm7b5
    diminished,     ///< Cdim, Cdim7
    augmented,      ///< C+, Caug7
    suspended,      ///< Csus4, C7sus4, Csus2
    minorMajor      ///< CmMaj7
};

/** The stable key for a quality, as it crosses the wire and is stored.

    Separate from the display name on purpose: what a player reads may be
    reworded, and a saved voicing keyed on the wording would stop matching the
    chord it was saved for the first time somebody improved a label.
*/
std::string qualityKey (ChordQuality quality);

/** What a player reads - "Minor seventh family", not "minor". */
std::string qualityName (ChordQuality quality);

/** Every quality, so a shell validating a stored key does not hold its own
    list of eight. Same reason `compStyles()` sends the feels alongside.
*/
const std::vector<ChordQuality>& allChordQualities();

/** Which seventh (if any) the symbol carries. */
enum class SeventhType
{
    none,
    minor,      ///< b7, 10 semitones
    major,      ///< maj7, 11 semitones
    diminished  ///< bb7, 9 semitones (fully diminished chords)
};

/** A colour tone named explicitly by the symbol. */
enum class Extension
{
    flatNine,
    nine,
    sharpNine,
    eleven,
    sharpEleven,
    flatThirteen,
    thirteen,
    six,
    flatFive,
    sharpFive
};

/** Semitones above the root, folded into one octave. */
int semitonesAboveRoot (Extension extension) noexcept;

/** "b9", "#11", ... as written on a lead sheet. */
std::string extensionLabel (Extension extension);

/** The role a note plays within a chord, used to decide how badly it is missed. */
enum class ChordToneRole
{
    root,
    third,      ///< or the 4th/2nd of a suspended chord
    fifth,
    seventh,
    sixth,
    extension
};

struct ChordTone
{
    int semitones {};          ///< above the root, 0..11
    ChordToneRole role {};
    std::string label;         ///< "R", "b3", "#11", ...
    bool essential {};         ///< defines the chord's identity, as opposed to colour
};

/** A parsed chord symbol: everything the engine needs to reason about one chord.

    ChordSymbol is pure data with no JUCE or UI dependency, so the same instance
    is shared by the chart view, the scale suggester and the voicing analyser.
*/
class ChordSymbol
{
public:
    ChordSymbol() = default;

    /** Parses a lead-sheet symbol such as "Dm7", "F#m7b5", "Bb13#11", "C7alt",
        "Ebmaj7#5" or "Am7/D". Returns nullopt when the text is not a chord.
    */
    static std::optional<ChordSymbol> parse (std::string_view text);

    PitchClass root() const noexcept                   { return rootPitchClass; }
    const std::optional<PitchClass>& bass() const noexcept { return bassPitchClass; }
    ChordQuality quality() const noexcept              { return chordQuality; }
    SeventhType seventh() const noexcept               { return seventhType; }
    const std::vector<Extension>& extensions() const noexcept { return namedExtensions; }

    /** The symbol as it was written, e.g. "Bb13#11". */
    const std::string& text() const noexcept           { return sourceText; }

    /** True when the chord's third is a minor third (affects interval spelling). */
    bool hasMinorThird() const noexcept;

    /** True when the symbol names a **natural** 11th - not a `#11`.

        The one question a surprising amount of the engine turns on, which is
        why it is here rather than copied into each caller. On an `Fm11` the
        11th sits a tone above the 3rd and takes over its function, and on a
        dominant 11th the two actively clash a minor 9th apart - which is why
        `C11` is played as `C9sus4` by almost everybody, and why the maj7 a
        whole step below the root is the voicing a player reaches for.

        So, with `thirdSemitones()`, this decides: whether a drill may let the
        3rd go, whether a missing 3rd is a fault or the point, whether the
        voicing search may offer a shape without one, and whether sounding both
        is worth remarking on. Four readers, one sentence.

        A `#11` does **not** count. It colours the chord rather than standing in
        for the 3rd, and it is a tritone from the root rather than a semitone
        from the 3rd.
    */
    bool namesANaturalEleventh() const;

    /** True when this chord's natural 11th takes the **major** 3rd's place.

        The rule rather than the fact, which is why it is a second accessor and
        not a caller's job to compose: four readers need it and three parts is
        two too many to repeat. A dominant 11th is the case - `C11` is played as
        `C9sus4`, the 3rd and the 11th a minor 9th apart - so the engine stops
        demanding the 3rd, stops calling it missing, and lets the voicing search
        offer a shape without one.

        Three conditions, and the third is the one that is easy to miss:

        - the symbol **names a natural 11th**;
        - the 3rd is **major**, by `thirdSemitones()`. A minor 11th's 3rd is a
          whole tone from its 11th, which is mild rather than a clash, so
          dropping it there is a matter of taste and stays behind the player's
          looseness setting. `thirdSemitones()` also answers 5 for a suspended
          chord, which excludes sus chords for free - they have no 3rd to
          replace;
        - the chord has a **seventh**. `add11` parses to the same extension as
          `11`, and `Cadd11` is a major triad with an 11th *added* - the 3rd is
          exactly what was asked for. Without this an `add` chord would have its
          own 3rd excused, which is the symbol's content going missing.
    */
    bool eleventhStandsInForTheThird() const;

    /** Every tone the symbol implies, ordered root upwards. */
    std::vector<ChordTone> chordTones() const;

    /** Tones whose absence changes what chord is heard: root, third, seventh,
        altered fifths and any named alteration. A rootless voicing is judged
        against this list minus the root - see VoicingAnalyzer.
    */
    std::vector<ChordTone> essentialTones() const;

    /** The 3rd and 7th (or 6th), which carry the harmony in a jazz voicing. */
    std::vector<ChordTone> guideTones() const;

    /** Bitmask of pitch classes in the chord, bit 0 = C. */
    std::uint16_t pitchClassMask() const;

    bool containsPitchClass (PitchClass pitchClass) const;

    /** Re-renders the symbol from the parsed data rather than echoing the input,
        so generated chords (reharmonisations) print consistently. Uses the
        chord's own accidental preference, which is flats unless set otherwise.
    */
    std::string toString() const;

    /** Re-renders with a specific accidental, ignoring the chord's preference. */
    std::string toString (Accidental accidental) const;

    /** How this chord spells itself: how it was written, when it was parsed. */
    Accidental accidental() const noexcept             { return preferredAccidental; }

    /** Returns a copy that spells itself with @p accidental. Chromatic chords
        that rise into the next chord read better sharp (C#dim7 between Cmaj7
        and Dm7); everything else in jazz is conventionally flat.
    */
    ChordSymbol withAccidental (Accidental accidental) const;

    /** Returns a copy transposed by @p semitones. */
    ChordSymbol transposed (int semitones) const;

    /** Returns a copy sounding over @p bass, e.g. Cmaj7 over E, or a D triad
        over a C pedal. Passing the chord's own root clears the slash.
    */
    ChordSymbol overBass (PitchClass bass) const;

    /** Semitones from the root to the chord's third (or the 4th/2nd of a
        suspended chord), for rules that need the third specifically.
    */
    int thirdSemitones() const;

    /** Builds a symbol directly, for reharmonisation output. */
    static ChordSymbol build (PitchClass root,
                              ChordQuality quality,
                              SeventhType seventh,
                              std::vector<Extension> extensions = {});

    bool operator== (const ChordSymbol& other) const;
    bool operator!= (const ChordSymbol& other) const { return ! (*this == other); }

private:
    void addExtension (Extension extension);
    bool hasExtension (Extension extension) const;

    PitchClass rootPitchClass {};
    std::optional<PitchClass> bassPitchClass;
    ChordQuality chordQuality { ChordQuality::major };
    SeventhType seventhType { SeventhType::none };
    std::vector<Extension> namedExtensions;
    bool suspendedSecond {};   ///< sus2 rather than sus4
    Accidental preferredAccidental { Accidental::flats };
    std::string sourceText;
};

} // namespace jazz::core

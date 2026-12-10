#include "jazz/core/Scale.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace jazz::core
{

std::string Scale::name (Accidental accidental) const
{
    if (definition == nullptr)
        return {};

    return pitchClassName (tonic, accidental) + " " + definition->name;
}

std::uint16_t Scale::pitchClassMask() const
{
    if (definition == nullptr)
        return 0;

    std::uint16_t mask = 0;

    for (auto interval : definition->intervals)
        mask |= static_cast<std::uint16_t> (1u << toPitchClass (tonic + interval));

    return mask;
}

std::vector<PitchClass> Scale::pitchClasses() const
{
    std::vector<PitchClass> pitches;

    if (definition == nullptr)
        return pitches;

    for (auto interval : definition->intervals)
        pitches.push_back (toPitchClass (tonic + interval));

    return pitches;
}

namespace
{
    /** Pitch class of each natural letter, C through B. */
    constexpr int naturalPitchClasses[] { 0, 2, 4, 5, 7, 9, 11 };
    constexpr char letterNames[] { 'C', 'D', 'E', 'F', 'G', 'A', 'B' };

    std::string accidentalSuffix (int offset)
    {
        switch (offset)
        {
            case -2: return "bb";
            case -1: return "b";
            case 0:  return "";
            case 1:  return "#";
            case 2:  return "x";
            default: return "?";
        }
    }

    /*  A letter and a pitch make a name: the letter, plus however far the pitch
        sits from that letter's natural. Empty when the gap is wider than a
        double accidental, which no one writes.

        **The one place a note name is built**, so a letter chosen for a degree
        and a letter re-used to spell a chromatic note against that degree
        cannot disagree about what the letter means.
    */
    std::string spelled (int letter, PitchClass pitchClass)
    {
        // Signed distance from the letter's natural pitch, in -6..5.
        const auto offset = ((pitchClass - naturalPitchClasses[letter] + 18) % 12) - 6;

        if (offset < -2 || offset > 2)
            return {};

        return std::string (1, letterNames[letter]) + accidentalSuffix (offset);
    }

    /** The letter per degree starting from a given letter, or nullopt if any of
        them would need an accidental beyond a double sharp or double flat.

        @param pattern  which letter each degree takes, from the definition.
                 Empty means one letter per degree in order, which is what a
                 seven-note scale does and what this used to assume.
    */
    std::optional<std::vector<int>> lettersFrom (const std::vector<PitchClass>& pitches,
                                                 const std::vector<int>& pattern,
                                                 int tonicLetter,
                                                 int& accidentalCount)
    {
        std::vector<int> letters;
        accidentalCount = 0;

        for (std::size_t degree = 0; degree < pitches.size(); ++degree)
        {
            const auto step = pattern.empty() ? static_cast<int> (degree) : pattern[degree];
            const auto letter = (tonicLetter + step) % 7;
            const auto offset = ((pitches[degree] - naturalPitchClasses[letter] + 18) % 12) - 6;

            if (offset < -2 || offset > 2)
                return std::nullopt;

            accidentalCount += std::abs (offset);
            letters.push_back (letter);
        }

        return letters;
    }

    /*  Which accidental a tonic is usually written with. Also the tie-break
        below, and what names a scale this file cannot letter at all.
    */
    Accidental fallbackFor (PitchClass tonic)
    {
        return (tonic == 6 || tonic == 1 || tonic == 3 || tonic == 8 || tonic == 10)
                   ? Accidental::flats
                   : Accidental::sharps;
    }

    /*  Which letter names each degree.

        A seven-note scale derives them: try every letter the tonic could take
        and keep the spelling with the fewest accidentals, which is the one a
        musician would write. A scale that does not fit seven letters brings a
        **pattern** from the catalogue and the same search places it, so one
        function still decides every letter in this engine - which is what lets
        `spell` name a chromatic note against a pentatonic's own `Eb` rather
        than against a `D#` nothing else would have written.

        **A function of the definition and the tonic, and of nothing else.**
        Not of who is asking: a caller's accidental preference does not reach
        here, so `noteNames` and `spell` cannot choose different letters for the
        same scale. Ties break toward `fallbackFor`, the convention this file
        already kept, rather than toward whoever asked - B flat blues costs five
        accidentals from either B or A, and this is why it comes back
        `Bb Db Eb Fb F Ab` instead of `A# C# D# E E# G#`.

        **Letters rather than names**, because `spell` needs the letter a degree
        was given in order to write a chromatic note against it. Returning
        strings would mean taking them apart again, which is a second copy of
        the rule in all but name.
    */
    std::optional<std::vector<int>> bestLetters (const ScaleDefinition* definition,
                                                 const std::vector<PitchClass>& pitches,
                                                 PitchClass tonic)
    {
        if (definition == nullptr)
            return std::nullopt;

        const auto& pattern = definition->letters;

        //  A pattern has to name every degree; without one, the scale has to
        //  fit seven letters. Neither is true of a definition built by hand
        //  outside the catalogue, and that is what the fallback is for.
        if (pattern.empty() ? pitches.size() != 7 : pattern.size() != pitches.size())
            return std::nullopt;

        const auto wantFlat = fallbackFor (tonic) == Accidental::flats;

        std::optional<std::vector<int>> best;
        auto bestCount = std::numeric_limits<int>::max();
        auto bestTonicOffset = 0;

        for (auto letter = 0; letter < 7; ++letter)
        {
            const auto tonicOffset = ((tonic - naturalPitchClasses[letter] + 18) % 12) - 6;

            if (tonicOffset < -1 || tonicOffset > 1)
                continue;  // no one spells a tonic with a double accidental

            auto count = 0;
            auto letters = lettersFrom (pitches, pattern, letter, count);

            if (! letters.has_value())
                continue;

            /*  **Two guards, and only on a pattern** - a derived seven-note
                scale is left exactly as it was.

                A pattern that needs a **double accidental** is dropped. Not
                because a double sharp is illegal: a derived scale writes them
                honestly, B Ionian #5 really is `B C# D# E Fx G# A#`. It is
                that a pattern reaching one means the key has outrun it.
                Measured, this separates the diminished scales' good keys from
                their bad - `Ab Bbb Cb C D Eb F Gb` and `C# D E E# Fx G# A# B`
                go, while the textbook `C Db Eb E F# G A Bb` stays.

                And the **tonic must be spelled as plainly as that pitch
                allows** - no accidental on a white key, one on a black. Without
                this the first guard made things worse rather than better: B
                bebop major lost its `Fx` candidate and kept
                `Cb Db Eb Fb Gb G Ab Bb` instead, a correct spelling of a scale
                nobody would title that way. With both, it drops to plain names
                and reads `B C# D# E F# G G# A#`, which is what anybody plays.
                This still allows either side of a black key, so F# blues keeps
                `F# A B C C# E` rather than being forced to Gb.
            */
            if (! pattern.empty())
            {
                const auto natural = std::find (std::begin (naturalPitchClasses),
                                                std::end (naturalPitchClasses), tonic)
                                         != std::end (naturalPitchClasses);

                if (std::abs (tonicOffset) != (natural ? 0 : 1))
                    continue;

                auto doubled = false;

                for (std::size_t degree = 0; degree < pitches.size(); ++degree)
                {
                    const auto chosen = (*letters)[degree];
                    const auto offset = ((pitches[degree] - naturalPitchClasses[chosen]
                                          + 18) % 12) - 6;

                    if (offset < -1 || offset > 1)
                        doubled = true;
                }

                if (doubled)
                    continue;
            }

            /*  Fewest accidentals first; then the tonic itself. **A tie is
                settled on the tonic because the tonic is the scale's name** -
                B bebop major costs seven accidentals spelled from either B or
                C, and without this it came back `Cb Db Eb Fb Gb G Ab Bb`,
                which is a correct spelling of a scale nobody would title that
                way. A plain tonic beats an altered one, and between two
                altered tonics the one this key is usually written with wins.
            */
            const auto nearer = std::abs (tonicOffset) < std::abs (bestTonicOffset);
            const auto level = std::abs (tonicOffset) == std::abs (bestTonicOffset);
            const auto wanted = wantFlat ? tonicOffset < 0 : tonicOffset > 0;
            const auto heldWanted = wantFlat ? bestTonicOffset < 0 : bestTonicOffset > 0;

            const auto cheaper = count < bestCount;
            const auto tied = count == bestCount && (nearer || (level && wanted && ! heldWanted));

            if (best.has_value() && ! cheaper && ! tied)
                continue;

            bestCount = count;
            bestTonicOffset = tonicOffset;
            best = std::move (letters);
        }

        return best;
    }
}

std::vector<std::string> Scale::noteNames (std::optional<Accidental> preferred) const
{
    if (definition == nullptr)
        return {};

    const auto pitches = pitchClasses();
    std::vector<std::string> names;

    if (const auto letters = bestLetters (definition, pitches, tonic))
    {
        for (std::size_t degree = 0; degree < pitches.size(); ++degree)
            names.push_back (spelled ((*letters)[degree], pitches[degree]));

        return names;
    }

    const auto accidental = preferred.value_or (fallbackFor (tonic));

    for (auto pitchClass : pitches)
        names.push_back (pitchClassName (pitchClass, accidental));

    return names;
}

std::string Scale::spell (PitchClass pitchClass, std::optional<PitchClass> insteadOf) const
{
    if (definition == nullptr)
        return {};

    const auto wanted = toPitchClass (pitchClass);
    const auto pitches = pitchClasses();
    const auto letters = bestLetters (definition, pitches, tonic);

    const auto degreeOf = [&pitches] (PitchClass note) -> std::optional<std::size_t>
    {
        for (std::size_t degree = 0; degree < pitches.size(); ++degree)
            if (pitches[degree] == note)
                return degree;

        return std::nullopt;
    };

    //  1. In the scale: whatever this scale already calls it.
    if (const auto degree = degreeOf (wanted))
        return letters ? spelled ((*letters)[*degree], wanted)
                       : pitchClassName (wanted, fallbackFor (tonic));

    //  2. A semitone from the note it was played instead of, so it is named
    //     against the degree it displaced: wanted F, played a semitone up, F#.
    if (letters && insteadOf.has_value())
    {
        const auto target = toPitchClass (*insteadOf);
        const auto step = (wanted - target + 12) % 12;

        if (step == 1 || step == 11)
            if (const auto degree = degreeOf (target))
                if (auto name = spelled ((*letters)[*degree], wanted); ! name.empty())
                    return name;
    }

    //  3. Neither: a plain name, spelled the way the fallback would.
    return pitchClassName (wanted, fallbackFor (tonic));
}

bool Scale::contains (PitchClass pitchClass) const
{
    return (pitchClassMask() & (1u << toPitchClass (pitchClass))) != 0;
}

const std::vector<ScaleDefinition>& scaleCatalogue()
{
    static const std::vector<ScaleDefinition> catalogue
    {
        // Modes of the major scale.
        { "Ionian",             ScaleFamily::major, { 0, 2, 4, 5, 7, 9, 11 } },
        { "Dorian",             ScaleFamily::major, { 0, 2, 3, 5, 7, 9, 10 } },
        { "Phrygian",           ScaleFamily::major, { 0, 1, 3, 5, 7, 8, 10 } },
        { "Lydian",             ScaleFamily::major, { 0, 2, 4, 6, 7, 9, 11 } },
        { "Mixolydian",         ScaleFamily::major, { 0, 2, 4, 5, 7, 9, 10 } },
        { "Aeolian",            ScaleFamily::major, { 0, 2, 3, 5, 7, 8, 10 } },
        { "Locrian",            ScaleFamily::major, { 0, 1, 3, 5, 6, 8, 10 } },

        // Modes of melodic minor.
        { "Melodic Minor",      ScaleFamily::melodicMinor, { 0, 2, 3, 5, 7, 9, 11 } },
        { "Dorian b2",          ScaleFamily::melodicMinor, { 0, 1, 3, 5, 7, 9, 10 } },
        { "Lydian Augmented",   ScaleFamily::melodicMinor, { 0, 2, 4, 6, 8, 9, 11 } },
        { "Lydian Dominant",    ScaleFamily::melodicMinor, { 0, 2, 4, 6, 7, 9, 10 } },
        { "Mixolydian b6",      ScaleFamily::melodicMinor, { 0, 2, 4, 5, 7, 8, 10 } },
        { "Locrian natural 2",  ScaleFamily::melodicMinor, { 0, 2, 3, 5, 6, 8, 10 } },
        { "Altered",            ScaleFamily::melodicMinor, { 0, 1, 3, 4, 6, 8, 10 } },

        // Modes of harmonic minor.
        { "Harmonic Minor",     ScaleFamily::harmonicMinor, { 0, 2, 3, 5, 7, 8, 11 } },
        { "Locrian natural 6",  ScaleFamily::harmonicMinor, { 0, 1, 3, 5, 6, 9, 10 } },
        { "Ionian #5",          ScaleFamily::harmonicMinor, { 0, 2, 4, 5, 8, 9, 11 } },
        { "Dorian #4",          ScaleFamily::harmonicMinor, { 0, 2, 3, 6, 7, 9, 10 } },
        { "Phrygian Dominant",  ScaleFamily::harmonicMinor, { 0, 1, 4, 5, 7, 8, 10 } },
        { "Lydian #2",          ScaleFamily::harmonicMinor, { 0, 3, 4, 6, 7, 9, 11 } },

        // Symmetric scales.
        /*  **No pattern, and this is the scale that shows why one cannot
            always be written.** A whole-tone scale is six notes over seven
            letters, so one letter goes unused - and *which* one depends on the
            key, because the scale has no parent to inherit degree names from.
            Fixing it at "skip the seventh" was measured worse in eight keys of
            twelve: E came back `Fb Gb Ab Bb C D` and A came back
            `A B C# D# E# Fx`. Naming every note plainly is right in all twelve
            (`A B C# D# F G`), so that is what it keeps doing.  */
        { "Whole Tone",         ScaleFamily::symmetric, { 0, 2, 4, 6, 8, 10 } },
        /*  Eight notes into seven letters, so one repeats. The sixth does:
            C D Eb F Gb Ab A B, which keeps the lower tetrachord reading as a
            minor scale and puts the repeat where the scale turns.  */
        { "Diminished (Whole-Half)", ScaleFamily::symmetric, { 0, 2, 3, 5, 6, 8, 9, 11 },
                                { 0, 1, 2, 3, 4, 5, 5, 6 } },
        /*  The altered-dominant spelling, which is how this one is always
            written because it is what it is used for: b9, #9, 3, #11, 5, 13,
            b7 over the root - C Db Eb E F# G A Bb. The third repeats, giving
            Eb and E as the #9 and the 3.  */
        { "Diminished (Half-Whole)", ScaleFamily::symmetric, { 0, 1, 3, 4, 6, 7, 9, 10 },
                                { 0, 1, 2, 2, 3, 4, 5, 6 } },

        // Pentatonics and blues.
        /*  **Derived rather than chosen**: it is the major scale without its
            fourth and seventh, so it keeps that scale's letters and skips
            those two - C D E G A. No convention is being settled here.  */
        { "Major Pentatonic",   ScaleFamily::pentatonic, { 0, 2, 4, 7, 9 },
                                { 0, 1, 2, 4, 5 } },
        /*  The same, one parent over: the natural minor without its second
            and sixth - C Eb F G Bb. Minimising accidentals alone would tie
            here (C D# F G A# costs the same two), which is exactly why the
            parent decides it rather than the arithmetic.  */
        { "Minor Pentatonic",   ScaleFamily::pentatonic, { 0, 3, 5, 7, 10 },
                                { 0, 2, 3, 4, 6 } },
        /*  The minor pentatonic plus the blue note, **spelled as a flattened
            fifth** - C Eb F Gb G Bb. Settled that way by the project owner:
            it is the spelling the method books use and it keeps the fifth as
            the degree being altered, in a scale already written with flats.
            The sharp-four reading is also in print and was declined.

            The cost is visible in remote keys: Bb blues comes back
            Bb Db Eb Fb F Ab, because the flattened fifth of Bb is Fb. That is
            the pattern being consistent rather than wrong.  */
        { "Blues Scale",        ScaleFamily::pentatonic, { 0, 3, 5, 6, 7, 10 },
                                { 0, 2, 3, 4, 4, 6 } },

        // Bebop scales: eight-note scales with a chromatic passing tone.
        /*  Mixolydian with the natural seventh added, so the seventh is the
            letter that repeats: C D E F G A Bb B. Uncontested - the added note
            is a passing tone between the b7 and the octave, and every
            codification of the bebop scales writes it this way.  */
        { "Bebop Dominant",     ScaleFamily::bebop, { 0, 2, 4, 5, 7, 9, 10, 11 },
                                { 0, 1, 2, 3, 4, 5, 6, 6 } },
        /*  **A raised fifth, not a flattened sixth** - C D E F G G# A B, the
            fifth repeating. Settled that way by the project owner: the note is
            a passing tone climbing from the fifth to the sixth, which is how
            it is played and how Barry Harris teaches the sixth-diminished
            scale it comes from.

            This is the one entry here where both spellings are genuinely in
            print, so it is pinned by a test under its own name - a later
            reader changes it deliberately or not at all.  */
        { "Bebop Major",        ScaleFamily::bebop, { 0, 2, 4, 5, 7, 8, 9, 11 },
                                { 0, 1, 2, 3, 4, 4, 5, 6 } },
        /*  Dorian with the natural third added, so the third repeats:
            C D Eb E F G A Bb. The same pattern reads D E F F# G A B C from D,
            the repeat landing on F instead of E - which is the check that this
            is a letter pattern and not a list of names.  */
        { "Bebop Dorian",       ScaleFamily::bebop, { 0, 2, 3, 4, 5, 7, 9, 10 },
                                { 0, 1, 2, 2, 3, 4, 5, 6 } },
    };

    return catalogue;
}

//==============================================================================
bool ScaleStyle::includes (ScaleFamily family) const
{
    // No families named means the whole catalogue, which is what "Everything"
    // is - rather than a list that has to be kept in step with the catalogue.
    return families.empty()
        || std::find (families.begin(), families.end(), family) != families.end();
}

const std::vector<ScaleStyle>& scaleStyles()
{
    /* Ordered the way a player meets them rather than the way the catalogue is
       laid out: the seven modes first, because that is where everyone starts
       and it is the one vocabulary that covers a whole tune on its own.

       The summaries name scales, not categories. "Melodic minor" means nothing
       to someone who has not met it; "Lydian dominant and altered" is the same
       thing said in sounds they have heard. */
    static const std::vector<ScaleStyle> styles = {
        { "modes", "The modes",
          "Ionian, Dorian, Phrygian, Lydian, Mixolydian, Aeolian, Locrian - one parent "
          "scale, seven ways in. Where most players start.",
          { ScaleFamily::major } },

        { "melodicminor", "Melodic minor",
          "Lydian dominant, altered and the rest of that family - the sound of a dominant "
          "chord going somewhere.",
          { ScaleFamily::melodicMinor } },

        { "harmonicminor", "Harmonic minor",
          "Phrygian dominant and its relatives: the minor-key sound, and the flavour a "
          "V7 takes resolving to one.",
          { ScaleFamily::harmonicMinor } },

        { "bebop", "Bebop",
          "The eight-note scales, with the passing tone that puts chord tones back on the "
          "beat. Built for running a line, not for holding one.",
          { ScaleFamily::bebop } },

        { "pentatonic", "Pentatonics and blues",
          "Five notes and the blues scale. Nothing to avoid, which is why they carry so "
          "far from the chord they started on.",
          { ScaleFamily::pentatonic } },

        { "symmetric", "Whole tone and diminished",
          "Scales with no home note: they repeat, so a shape learned once transposes all "
          "over the keyboard.",
          { ScaleFamily::symmetric } },

        { "everything", "Everything",
          "Every scale the engine knows, all 29 of them, best fit first.",
          {} }
    };

    return styles;
}

const ScaleStyle* findScaleStyle (std::string_view key)
{
    const auto& styles = scaleStyles();
    const auto found = std::find_if (styles.begin(), styles.end(),
                                     [key] (const ScaleStyle& style) { return style.key == key; });

    return found == styles.end() ? nullptr : &*found;
}

const ScaleDefinition* findScaleDefinition (std::string_view name)
{
    const auto& catalogue = scaleCatalogue();
    const auto found = std::find_if (catalogue.begin(), catalogue.end(),
                                     [name] (const ScaleDefinition& d) { return d.name == name; });

    return found == catalogue.end() ? nullptr : &*found;
}

std::vector<Scale> modesOf (const Scale& scale)
{
    std::vector<Scale> modes;

    if (scale.definition == nullptr)
        return modes;

    const auto mask = scale.pitchClassMask();

    for (const auto& definition : scaleCatalogue())
    {
        if (definition.family != scale.definition->family)
            continue;

        for (PitchClass tonic = 0; tonic < semitonesPerOctave; ++tonic)
        {
            const Scale candidate { &definition, tonic };

            // Same set of pitches, different tonic: that is a mode of this scale.
            if (candidate.pitchClassMask() == mask
                && ! (definition.name == scale.definition->name && tonic == scale.tonic))
                modes.push_back (candidate);
        }
    }

    return modes;
}

} // namespace jazz::core

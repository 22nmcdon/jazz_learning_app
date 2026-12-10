#include "TestFramework.h"
#include "jazz/core/ScaleSuggester.h"

using namespace jazz::core;

namespace
{
    ChordSymbol chordFrom (const std::string& text)
    {
        const auto chord = ChordSymbol::parse (text);
        CHECK (chord.has_value());
        return *chord;
    }

    std::string primaryScaleFor (const std::string& chordText)
    {
        const ScaleSuggester suggester;
        return suggester.primarySuggestionFor (chordFrom (chordText)).scale.name();
    }

    bool offers (const std::vector<ScaleSuggestion>& suggestions, const std::string& scaleName)
    {
        for (const auto& suggestion : suggestions)
            if (suggestion.scale.name() == scaleName)
                return true;

        return false;
    }
}

TEST ("picks the standard chord-scale for each quality")
{
    CHECK_EQ (primaryScaleFor ("Cmaj7"), std::string ("C Ionian"));
    CHECK_EQ (primaryScaleFor ("Cmaj7#11"), std::string ("C Lydian"));
    CHECK_EQ (primaryScaleFor ("Dm7"), std::string ("D Dorian"));
    CHECK_EQ (primaryScaleFor ("G7"), std::string ("G Mixolydian"));
    CHECK_EQ (primaryScaleFor ("G7alt"), std::string ("G Altered"));
    CHECK_EQ (primaryScaleFor ("G7#11"), std::string ("G Lydian Dominant"));
    CHECK_EQ (primaryScaleFor ("Bm7b5"), std::string ("B Locrian natural 2"));
    CHECK_EQ (primaryScaleFor ("Cdim7"), std::string ("C Diminished (Whole-Half)"));
    CHECK_EQ (primaryScaleFor ("CmMaj7"), std::string ("C Melodic Minor"));
}

TEST ("every suggested scale contains every essential chord tone")
{
    const ScaleSuggester suggester;

    for (const auto& text : { "Cmaj7", "Dm7", "G7b9", "F#m7b5", "Ab13#11", "Cm6" })
    {
        const auto chord = chordFrom (text);

        for (const auto& suggestion : suggester.suggestionsFor (chord))
            for (const auto& tone : chord.essentialTones())
                CHECK (suggestion.scale.contains (chord.root() + tone.semitones));
    }
}

TEST ("flags the fourth as an avoid note over a major seventh chord")
{
    const ScaleSuggester suggester;
    const auto suggestions = suggester.suggestionsFor (chordFrom ("Cmaj7"));

    for (const auto& suggestion : suggestions)
    {
        if (suggestion.scale.name() != "C Ionian")
            continue;

        CHECK_EQ (suggestion.avoidNotes.size(), std::size_t (1));
        CHECK_EQ (suggestion.avoidNotes.front(), 5);  // F
    }
}

TEST ("lydian has no avoid notes, which is why it outranks ionian for maj7#11")
{
    const ScaleSuggester suggester;

    for (const auto& suggestion : suggester.suggestionsFor (chordFrom ("Cmaj7")))
        if (suggestion.scale.name() == "C Lydian")
            CHECK (suggestion.avoidNotes.empty());
}

TEST ("dorian has no avoid notes over a minor seventh chord")
{
    const ScaleSuggester suggester;

    for (const auto& suggestion : suggester.suggestionsFor (chordFrom ("Cm7")))
        if (suggestion.scale.name() == "C Dorian")
            CHECK (suggestion.avoidNotes.empty());
}

TEST ("a b9 over a dominant is colour, not an avoid note")
{
    const ScaleSuggester suggester;
    const auto suggestions = suggester.suggestionsFor (chordFrom ("G7"));

    for (const auto& suggestion : suggestions)
        if (suggestion.scale.name() == "G Diminished (Half-Whole)")
            CHECK (suggestion.avoidNotes.empty());
}

TEST ("offers alternatives beyond the primary suggestion")
{
    const ScaleSuggester suggester;
    const auto suggestions = suggester.suggestionsFor (chordFrom ("G7"));

    CHECK (suggestions.size() > 3);
    CHECK (suggestions.front().isPrimary);
    CHECK (offers (suggestions, "G Lydian Dominant"));
    CHECK (offers (suggestions, "G Bebop Dominant"));
}

TEST ("pentatonics rooted away from the chord can be offered or suppressed")
{
    const ScaleSuggester withPentatonics { ScaleSuggester::with (true, 40) };
    const ScaleSuggester rootedOnly { ScaleSuggester::with (false, 40) };

    const auto chord = chordFrom ("Cm7");

    CHECK (offers (withPentatonics.suggestionsFor (chord), "Eb Major Pentatonic"));
    CHECK (! offers (rootedOnly.suggestionsFor (chord), "Eb Major Pentatonic"));
}

TEST ("suggestions are ordered best first")
{
    const ScaleSuggester suggester;
    const auto suggestions = suggester.suggestionsFor (chordFrom ("Dm7"));

    for (std::size_t i = 1; i < suggestions.size(); ++i)
        CHECK (suggestions[i - 1].score >= suggestions[i].score);
}

TEST ("modes of a scale share its pitches")
{
    const Scale dMinor { findScaleDefinition ("Dorian"), 2 };
    const auto modes = modesOf (dMinor);

    CHECK (! modes.empty());

    for (const auto& mode : modes)
        CHECK_EQ (mode.pitchClassMask(), dMinor.pitchClassMask());
}

TEST ("seven-note scales are spelled with one letter per degree")
{
    const auto spelling = [] (const char* name, PitchClass tonic)
    {
        std::string text;

        for (const auto& note : Scale { findScaleDefinition (name), tonic }.noteNames())
            text += note + " ";

        if (! text.empty())
            text.pop_back();

        return text;
    };

    CHECK_EQ (spelling ("Ionian", 0),          std::string ("C D E F G A B"));
    CHECK_EQ (spelling ("Lydian Dominant", 7), std::string ("G A B C# D E F"));
    CHECK_EQ (spelling ("Dorian", 3),          std::string ("Eb F Gb Ab Bb C Db"));
    // Spelled from the sharp side: one accidental beats the six that spelling
    // the same scale from Gb would need.
    CHECK_EQ (spelling ("Altered", 6),         std::string ("F# G A Bb C D E"));
    CHECK_EQ (spelling ("Harmonic Minor", 9),  std::string ("A B C D E F G#"));
}

/*  Whole tone keeps the plain naming, and is now the **only** scale that does.
    Renamed because the reason changed: the other eight that do not fit seven
    letters carry a pattern now, and this one deliberately does not.
*/
TEST ("a whole-tone scale is still named plainly, and that is a decision")
{
    const auto spelling = [] (PitchClass tonic)
    {
        std::string text;

        for (const auto& note : Scale { findScaleDefinition ("Whole Tone"), tonic }.noteNames())
            text += note + " ";

        if (! text.empty())
            text.pop_back();

        return text;
    };

    CHECK_EQ (spelling (0), std::string ("C D E F# G# A#"));

    /*  **Why it has no pattern.** Six notes over seven letters means one letter
        goes unused, and which one depends on the key, because a symmetric scale
        has no parent to inherit degree names from. Fixing it at "skip the
        seventh" was measured worse in eight keys of twelve - these two are
        what it produced, against what plain naming produces. */
    CHECK_EQ (spelling (4), std::string ("E F# G# A# C D"));    // not Fb Gb Ab Bb C D
    CHECK_EQ (spelling (9), std::string ("A B C# D# F G"));     // not A B C# D# E# Fx
}

/*  **The table itself**, asserted entry by entry so a changed pattern is a
    changed test rather than a surprise. The reasoning for each sits beside it
    in `scaleCatalogue()`, on the terms `VoicingCatalogue.h` sets for content
    that carries a source.
*/
TEST ("the eight scales that carry a letter pattern spell themselves by it")
{
    const auto spelling = [] (const char* name, PitchClass tonic)
    {
        std::string text;

        for (const auto& note : Scale { findScaleDefinition (name), tonic }.noteNames())
            text += note + " ";

        if (! text.empty())
            text.pop_back();

        return text;
    };

    //  Bebop: a parent mode with one note added, so one letter repeats.
    CHECK_EQ (spelling ("Bebop Dominant", 0), std::string ("C D E F G A Bb B"));
    CHECK_EQ (spelling ("Bebop Major", 0),    std::string ("C D E F G G# A B"));
    CHECK_EQ (spelling ("Bebop Dorian", 0),   std::string ("C D Eb E F G A Bb"));

    //  Pentatonic: a parent scale with notes left out, so letters are skipped.
    CHECK_EQ (spelling ("Major Pentatonic", 0), std::string ("C D E G A"));
    CHECK_EQ (spelling ("Minor Pentatonic", 0), std::string ("C Eb F G Bb"));
    CHECK_EQ (spelling ("Blues Scale", 0),      std::string ("C Eb F Gb G Bb"));

    //  Diminished: eight notes, one repeated letter, in the keys it is used in.
    CHECK_EQ (spelling ("Diminished (Half-Whole)", 0),
              std::string ("C Db Eb E F# G A Bb"));
    CHECK_EQ (spelling ("Diminished (Whole-Half)", 0),
              std::string ("C D Eb F Gb Ab A B"));

    /*  **The two that were contested, pinned under their own names** so neither
        is quietly flipped: both spellings of each are in print and the project
        owner settled them. Bebop major's added note is a raised fifth, not a
        flattened sixth; the blues scale's blue note is a flattened fifth, not
        a raised fourth. */
    CHECK (spelling ("Bebop Major", 0).find ("G#") != std::string::npos);
    CHECK (spelling ("Bebop Major", 0).find ("Ab") == std::string::npos);
    CHECK (spelling ("Blues Scale", 0).find ("Gb") != std::string::npos);
    CHECK (spelling ("Blues Scale", 0).find ("F#") == std::string::npos);

    /*  **A pattern, not a list of names**: the same entry has to work in every
        key, and these are the ones where the repeat or the skip moves. Bebop
        dorian's repeat lands on F from D where it lands on E from C. */
    CHECK_EQ (spelling ("Bebop Dorian", 2),     std::string ("D E F F# G A B C"));
    CHECK_EQ (spelling ("Minor Pentatonic", 10), std::string ("Bb Db Eb F Ab"));
    CHECK_EQ (spelling ("Bebop Dominant", 10),  std::string ("Bb C D Eb F G Ab A"));
    CHECK_EQ (spelling ("Diminished (Half-Whole)", 7), std::string ("G Ab Bb B C# D E F"));

    /*  The cost of one letter per degree, kept visible: the flattened fifth of
        Bb is Fb, where plenty would write E. That is the pattern being
        consistent rather than wrong. */
    CHECK_EQ (spelling ("Blues Scale", 10), std::string ("Bb Db Eb Fb F Ab"));
}

/*  **The two guards, and the keys that made them necessary.** A pattern is
    dropped where the key has outrun it, and the scale goes back to plain
    names - which is better than a technically correct spelling nobody writes.
*/
TEST ("a letter pattern is dropped where the key outruns it")
{
    const auto spelling = [] (const char* name, PitchClass tonic)
    {
        std::string text;

        for (const auto& note : Scale { findScaleDefinition (name), tonic }.noteNames())
            text += note + " ";

        if (! text.empty())
            text.pop_back();

        return text;
    };

    /*  A double accidental means the pattern no longer fits: these two were
        `Ab Bbb Cb C D Eb F Gb` and `C# D E E# Fx G# A# B` before the guard. */
    CHECK_EQ (spelling ("Diminished (Half-Whole)", 8), std::string ("Ab A B C D Eb F Gb"));
    CHECK_EQ (spelling ("Diminished (Half-Whole)", 1), std::string ("Db D E F G Ab Bb B"));
    CHECK_EQ (spelling ("Diminished (Whole-Half)", 3), std::string ("Eb F Gb Ab A B C D"));

    /*  And the tonic has to be spelled as plainly as its pitch allows, or the
        first guard makes things worse rather than better: B bebop major lost
        its double-sharp candidate and kept `Cb Db Eb Fb Gb G Ab Bb`, a correct
        spelling of a scale nobody would title that way. */
    CHECK_EQ (spelling ("Bebop Major", 11), std::string ("B C# D# E F# G G# A#"));

    //  A black key may still be spelled either way, so this does not force
    //  F# blues to Gb.
    CHECK_EQ (spelling ("Blues Scale", 6), std::string ("F# A B C C# E"));
}

/*  **The exhaustive one.** A pattern that works in C and runs past a double
    accidental in F# is the failure mode, and the only honest way to hold a
    claim of the form "all twelve keys" is to check all twelve - the
    `diminishedRelationTo` precedent.
*/
TEST ("every scale in the catalogue spells itself completely in all twelve keys")
{
    for (const auto& definition : scaleCatalogue())
    {
        for (PitchClass tonic = 0; tonic < semitonesPerOctave; ++tonic)
        {
            const Scale scale { &definition, tonic };
            const auto names = scale.noteNames();

            CHECK_EQ (names.size(), definition.intervals.size());

            for (const auto& note : names)
                CHECK (! note.empty());

            /*  A scale carrying a pattern never writes a double accidental,
                because the guard sends it to plain names first. A derived
                seven-note scale still may, and should: B Ionian #5 really is
                `B C# D# E Fx G# A#`. */
            if (! definition.letters.empty())
                for (const auto& note : names)
                    CHECK (note != "x" && note.find ("bb") == std::string::npos
                             && note.find ('x') == std::string::npos);
        }
    }
}

/*  `spell` reads the same letters, which is the point of their being chosen in
    one place: a note named against C minor pentatonic is named from that
    scale's own `Eb`, not from a `D#` nothing else in the engine would write.
*/
TEST ("a patterned scale lends its letters to the notes read against it")
{
    const Scale cMinorPentatonic { findScaleDefinition ("Minor Pentatonic"), 0 };

    CHECK_EQ (cMinorPentatonic.spell (3), std::string ("Eb"));
    CHECK_EQ (cMinorPentatonic.spell (10), std::string ("Bb"));

    //  And a chromatic note is still named by the degree it displaced.
    CHECK_EQ (cMinorPentatonic.spell (4, 3), std::string ("E"));
    CHECK_EQ (cMinorPentatonic.spell (2, 3), std::string ("Ebb"));

    const Scale cBebopDominant { findScaleDefinition ("Bebop Dominant"), 0 };

    CHECK_EQ (cBebopDominant.spell (10), std::string ("Bb"));
    CHECK_EQ (cBebopDominant.spell (11), std::string ("B"));
}

/*  **The fallback can be told which way to spell, and a derivation cannot.**
    That asymmetry is the whole of `noteNames`' parameter and the thing most
    likely to look like a bug later, so both halves are pinned here.

    It exists because the title and the notes used to be decided separately: a
    scale offered for an `F#m7b5` came back titled "F# Blues Scale" with its
    notes spelled "Gb A B C Db E", on one line.
*/
TEST ("a spelling preference steers the fallback and never a derived spelling")
{
    const auto spelling = [] (const char* name, PitchClass tonic,
                              std::optional<Accidental> preferred)
    {
        std::string text;

        for (const auto& note : Scale { findScaleDefinition (name), tonic }.noteNames (preferred))
            text += note + " ";

        if (! text.empty())
            text.pop_back();

        return text;
    };

    /*  Six notes into seven letters does not go, and whole tone is the one
        scale left with no letter pattern to settle it - so the caller still
        gets a say here, and this is now the only place a preference changes a
        note name at all. */
    CHECK_EQ (spelling ("Whole Tone", 0, Accidental::sharps), std::string ("C D E F# G# A#"));
    CHECK_EQ (spelling ("Whole Tone", 0, Accidental::flats),  std::string ("C D E Gb Ab Bb"));

    //  And unasked, the per-tonic guess is exactly what it always was.
    CHECK_EQ (spelling ("Whole Tone", 6, std::nullopt), std::string ("Gb Ab Bb C D E"));

    /*  **The blues scale used to be the example here and has moved sides.** It
        carries a letter pattern now, so it derives `F# A B C C# E` whatever it
        is asked for - which is the same answer the sharp preference used to
        coax out of the fallback, arrived at by the scale rather than by the
        chord above it. */
    CHECK_EQ (spelling ("Blues Scale", 6, Accidental::sharps), std::string ("F# A B C C# E"));
    CHECK_EQ (spelling ("Blues Scale", 6, Accidental::flats),  std::string ("F# A B C C# E"));
    CHECK_EQ (spelling ("Blues Scale", 6, std::nullopt),       std::string ("F# A B C C# E"));

    /*  A seven-note scale answers the same either way, because its letters are
        derived rather than chosen. Forcing flats on A harmonic minor would have
        to write `Ab` for a seventh the scale calls G#, which is not a spelling
        anybody wants - so a preference is ignored rather than obeyed. */
    const auto sharp = spelling ("Harmonic Minor", 9, Accidental::sharps);
    const auto flat  = spelling ("Harmonic Minor", 9, Accidental::flats);

    CHECK_EQ (sharp, std::string ("A B C D E F G#"));
    CHECK_EQ (sharp, flat);
}

/*  **A note is named by the scale it is being read against**, which is the
    question a display site actually has - not "sharps or flats for this reply".
*/
TEST ("a scale spells a note by its own letters, and a chromatic one by what it displaced")
{
    const Scale cIonian { findScaleDefinition ("Ionian"), 0 };

    //  In the scale: the scale's own letter.
    CHECK_EQ (cIonian.spell (5), std::string ("F"));
    CHECK_EQ (cIonian.spell (11), std::string ("B"));

    /*  Out of it, a semitone from the note that was wanted: that degree's
        letter, raised or lowered. This is the sentence that prompted the
        change - a raised 4th read as `Gb` where a musician writes `F#`. */
    CHECK_EQ (cIonian.spell (6, 5), std::string ("F#"));   // wanted F, played a semitone up
    CHECK_EQ (cIonian.spell (1, 2), std::string ("Db"));   // wanted D, played a semitone down
    CHECK_EQ (cIonian.spell (1, 0), std::string ("C#"));   // wanted C, played a semitone up

    /*  The same pitch class, two names, decided by what it was played instead
        of - which is why the rule is relative. A blanket "spell it sharp" gives
        #1 #2 #4 #5 #6 over a major scale where the convention is b2 b3 #4 b6
        b7, so it would be right once in five. */
    CHECK (cIonian.spell (1, 0) != cIonian.spell (1, 2));

    //  A scale that spells itself with sharps names its own notes that way:
    //  `Ab` would be a bare pitch class disagreeing with the scale above it.
    const Scale fSharpLocrian2 { findScaleDefinition ("Locrian natural 2"), 6 };

    CHECK_EQ (fSharpLocrian2.spell (8), std::string ("G#"));
    CHECK_EQ (fSharpLocrian2.spell (6), std::string ("F#"));

    //  Neither in the scale nor a semitone from what was wanted: a plain name,
    //  spelled the way that scale's fallback would spell it.
    CHECK_EQ (cIonian.spell (3, 0), pitchClassName (3, Accidental::sharps));
    CHECK_EQ (cIonian.spell (3), pitchClassName (3, Accidental::sharps));

    //  An in-scale note is named as itself however it is asked about, because
    //  step one wins before the chromatic rule is reached.
    CHECK_EQ (cIonian.spell (5, 4), std::string ("F"));
}

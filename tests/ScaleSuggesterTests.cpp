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

TEST ("scales that do not fit seven letters fall back to plain names")
{
    std::string text;

    for (const auto& note : Scale { findScaleDefinition ("Whole Tone"), 0 }.noteNames())
        text += note + " ";

    CHECK_EQ (text, std::string ("C D E F# G# A# "));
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

    //  Six notes into seven letters does not go, so the caller gets a say.
    CHECK_EQ (spelling ("Whole Tone", 0, Accidental::sharps), std::string ("C D E F# G# A#"));
    CHECK_EQ (spelling ("Whole Tone", 0, Accidental::flats),  std::string ("C D E Gb Ab Bb"));

    //  The case that prompted this: asked for sharps, the notes are sharp.
    CHECK_EQ (spelling ("Blues Scale", 6, Accidental::sharps), std::string ("F# A B C C# E"));

    //  And unasked, the per-tonic guess is exactly what it always was.
    CHECK_EQ (spelling ("Blues Scale", 6, std::nullopt), std::string ("Gb A B C Db E"));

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

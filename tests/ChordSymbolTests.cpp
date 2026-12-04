#include "TestFramework.h"
#include "jazz/core/ChordSymbol.h"

using namespace jazz::core;

namespace
{
    ChordSymbol parsed (const std::string& text)
    {
        const auto chord = ChordSymbol::parse (text);
        CHECK (chord.has_value());
        return *chord;
    }

    bool hasTone (const ChordSymbol& chord, int semitones)
    {
        for (const auto& tone : chord.chordTones())
            if (tone.semitones == semitones)
                return true;

        return false;
    }

    bool hasEssentialTone (const ChordSymbol& chord, int semitones)
    {
        for (const auto& tone : chord.essentialTones())
            if (tone.semitones == semitones)
                return true;

        return false;
    }
}

TEST ("parses a plain major triad")
{
    const auto chord = parsed ("C");
    CHECK_EQ (chord.root(), 0);
    CHECK (chord.quality() == ChordQuality::major);
    CHECK (chord.seventh() == SeventhType::none);
}

TEST ("parses roots with accidentals")
{
    CHECK_EQ (parsed ("Bb7").root(), 10);
    CHECK_EQ (parsed ("F#m7").root(), 6);
    CHECK_EQ (parsed ("Eb").root(), 3);
}

TEST ("a plain seventh over a major triad is a dominant chord")
{
    const auto chord = parsed ("G7");
    CHECK (chord.quality() == ChordQuality::dominant);
    CHECK (chord.seventh() == SeventhType::minor);
    CHECK (hasTone (chord, 4));   // major 3rd
    CHECK (hasTone (chord, 10));  // b7
}

TEST ("distinguishes major sevenths from dominants")
{
    for (const auto& text : { "Cmaj7", "CMaj7", "CM7", "Cma7", "C^7" })
    {
        const auto chord = parsed (text);
        CHECK (chord.quality() == ChordQuality::major);
        CHECK (chord.seventh() == SeventhType::major);
    }
}

TEST ("parses minor seventh spellings")
{
    for (const auto& text : { "Dm7", "Dmin7", "Dmi7", "D-7" })
    {
        const auto chord = parsed (text);
        CHECK_EQ (chord.root(), 2);
        CHECK (chord.quality() == ChordQuality::minor);
        CHECK (chord.seventh() == SeventhType::minor);
        CHECK (hasTone (chord, 3));
    }
}

TEST ("parses half-diminished and diminished chords")
{
    const auto halfDim = parsed ("Bm7b5");
    CHECK (halfDim.quality() == ChordQuality::halfDiminished);
    CHECK (hasEssentialTone (halfDim, 6));   // b5 defines the quality
    CHECK (hasEssentialTone (halfDim, 10));

    const auto dim = parsed ("Bdim7");
    CHECK (dim.quality() == ChordQuality::diminished);
    CHECK (dim.seventh() == SeventhType::diminished);
    CHECK (hasTone (dim, 9));
}

TEST ("a minor-major seventh is not read as a minor seventh")
{
    const auto chord = parsed ("CmMaj7");
    CHECK (chord.quality() == ChordQuality::minorMajor);
    CHECK (chord.seventh() == SeventhType::major);
    CHECK (hasTone (chord, 3));
    CHECK (hasTone (chord, 11));
}

TEST ("alt spells out every altered tension")
{
    const auto chord = parsed ("C7alt");
    CHECK (chord.quality() == ChordQuality::dominant);
    CHECK (hasEssentialTone (chord, 1));   // b9
    CHECK (hasEssentialTone (chord, 3));   // #9
    CHECK (hasEssentialTone (chord, 6));   // #11
    CHECK (hasEssentialTone (chord, 8));   // b13
}

TEST ("extensions imply the seventh underneath them")
{
    const auto thirteenth = parsed ("Bb13");
    CHECK (thirteenth.seventh() == SeventhType::minor);
    CHECK (hasTone (thirteenth, 9));

    const auto majorNinth = parsed ("Ebmaj9");
    CHECK (majorNinth.seventh() == SeventhType::major);
    CHECK (hasTone (majorNinth, 2));
}

TEST ("a sixth chord keeps its sixth as an essential tone")
{
    const auto sixth = parsed ("C6");
    CHECK (sixth.seventh() == SeventhType::none);
    CHECK (hasEssentialTone (sixth, 9));

    // Alongside a seventh the same pitch is colour, not identity.
    const auto thirteenth = parsed ("C13");
    CHECK (! hasEssentialTone (thirteenth, 9));
}

TEST ("suspended chords replace the third")
{
    const auto sus4 = parsed ("G7sus4");
    CHECK (sus4.quality() == ChordQuality::suspended);
    CHECK (hasEssentialTone (sus4, 5));
    CHECK (! hasTone (sus4, 4));

    const auto sus2 = parsed ("Gsus2");
    CHECK (hasEssentialTone (sus2, 2));
}

TEST ("reads a slash bass but not a 6/9 chord as one")
{
    const auto slash = parsed ("Am7/D");
    CHECK (slash.bass().has_value());
    CHECK_EQ (*slash.bass(), 2);

    const auto sixNine = parsed ("C6/9");
    CHECK (! sixNine.bass().has_value());
    CHECK (hasTone (sixNine, 9));
    CHECK (hasTone (sixNine, 2));
}

TEST ("rejects text that is not a chord symbol")
{
    CHECK (! ChordSymbol::parse ("").has_value());
    CHECK (! ChordSymbol::parse ("H7").has_value());
    CHECK (! ChordSymbol::parse ("Cmaj7zz").has_value());
    CHECK (! ChordSymbol::parse ("hello").has_value());
}

TEST ("guide tones are the third and the seventh")
{
    const auto guides = parsed ("Dm7").guideTones();
    CHECK_EQ (guides.size(), std::size_t (2));
    CHECK_EQ (guides[0].semitones, 3);
    CHECK_EQ (guides[1].semitones, 10);
}

TEST ("round-trips symbols through toString")
{
    CHECK_EQ (parsed ("Cmaj7").toString(), std::string ("Cmaj7"));
    CHECK_EQ (parsed ("Dm7").toString(), std::string ("Dm7"));
    CHECK_EQ (parsed ("G7").toString(), std::string ("G7"));
    CHECK_EQ (parsed ("Bb13").toString(), std::string ("Bb13"));
    CHECK_EQ (parsed ("Bm7b5").toString(), std::string ("Bm7b5"));
    CHECK_EQ (parsed ("F#dim7").toString(), std::string ("F#dim7"));
    CHECK_EQ (parsed ("G7sus4").toString(), std::string ("G7sus4"));
    CHECK_EQ (parsed ("Am7/D").toString(), std::string ("Am7/D"));

    // A fully altered dominant is written "alt" rather than spelled out.
    CHECK_EQ (parsed ("D7alt").toString(), std::string ("D7alt"));
}

TEST ("transposition moves root and bass together")
{
    const auto chord = parsed ("Am7/D").transposed (2);
    CHECK_EQ (chord.root(), 11);
    CHECK_EQ (*chord.bass(), 4);
}

TEST ("an eleventh implies the ninth beneath it")
{
    const auto eleventh = parsed ("Dm11");

    CHECK (hasTone (eleventh, 2));    // the 9th
    CHECK (hasTone (eleventh, 5));    // the 11th
    CHECK (! hasEssentialTone (eleventh, 2));  // colour, not identity

    // A chord built with the 11th and one written as m11 must hold the same notes.
    const auto built = ChordSymbol::build (2, ChordQuality::minor, SeventhType::minor,
                                           { Extension::eleven });
    CHECK (built == eleventh);
    CHECK_EQ (built.pitchClassMask(), eleventh.pitchClassMask());
}

TEST ("a suspended chord carries extensions all the way up")
{
    // Ebsus13, voiced Eb Bb C Db F Ab: root, 5th, 13th, b7, 9th and the sus 4th.
    const auto sus13 = parsed ("Ebsus13");

    CHECK (sus13.quality() == ChordQuality::suspended);
    CHECK (sus13.seventh() == SeventhType::minor);

    CHECK (hasEssentialTone (sus13, 5));    // the 4th, standing in for the 3rd
    CHECK (hasEssentialTone (sus13, 10));   // b7
    CHECK (hasTone (sus13, 2));             // 9th, implied under the 13th
    CHECK (hasTone (sus13, 7));             // 5th
    CHECK (hasTone (sus13, 9));             // 13th
    CHECK (! hasTone (sus13, 4));           // and no 3rd anywhere
}

TEST ("the spellings of a suspended thirteenth all mean the same chord")
{
    // Written any of these ways, read back the way a chart would print it.
    for (const auto& text : { "Ebsus13", "Eb13sus4", "Eb13sus" })
    {
        const auto chord = parsed (text);
        CHECK_EQ (chord.toString(), std::string ("Eb13sus4"));
        CHECK (chord == parsed ("Ebsus13"));
    }
}

TEST ("every chord the engine can name prints as itself")
{
    // A printed name that loses a note is a name for a different chord. This
    // sweeps the vocabulary the identifier draws on, because a hole here is
    // invisible until something is named wrongly.
    for (const auto& text : { "C", "Cm", "Cdim", "C+", "Csus4", "Csus2",
                              "C6", "Cm6", "C6/9", "Cm6/9", "Cadd9", "Cmadd9",
                              "Cmaj7", "Cmaj9", "Cmaj13", "Cmaj7#11", "Cmaj9#11", "Cmaj7#5",
                              "Cm7", "Cm9", "Cm11", "Cm13", "CmMaj7", "CmMaj9",
                              "C7", "C9", "C13", "C7b5", "C7b9", "C7#9", "C7#11", "C7b13",
                              "C7#5", "C9#11", "C13#11", "C7b9b13", "C7#9b13", "C13b9", "C7alt",
                              "C7sus4", "C9sus4", "C13sus4", "C7sus4b9",
                              "Cm7b5", "Cm9b5", "Cdim7" })
    {
        const auto chord = parsed (text);
        const auto printed = chord.toString();
        const auto reparsed = ChordSymbol::parse (printed);

        CHECK (reparsed.has_value());

        if (reparsed.has_value())
        {
            CHECK (*reparsed == chord);
            CHECK_EQ (reparsed->pitchClassMask(), chord.pitchClassMask());
        }
    }
}

TEST ("a minor triad with a major seventh is a minor-major however it is spelled")
{
    // iReal Pro writes this one "C-^7"; it used to read as a plain Cm.
    for (const auto& text : { "CmMaj7", "C-^7", "Cm^7", "C-Maj7", "CmM7" })
    {
        const auto chord = parsed (text);
        CHECK (chord.quality() == ChordQuality::minorMajor);
        CHECK (chord.seventh() == SeventhType::major);
        CHECK_EQ (chord.toString(), std::string ("CmMaj7"));
    }
}

TEST ("chords written with real accidentals are read")
{
    // What a printed chart contains, and what a PDF hands back.
    CHECK_EQ (parsed ("B♭maj7").toString(), std::string ("Bbmaj7"));
    CHECK_EQ (parsed ("Am7♭5").toString(), std::string ("Am7b5"));
    CHECK_EQ (parsed ("F♯m7").toString(), std::string ("F#m7"));
    CHECK_EQ (parsed ("G7♯11").toString(), std::string ("G7#11"));
    CHECK_EQ (parsed ("E♭13sus4").toString(), std::string ("Eb13sus4"));
}

TEST ("a name never drops a note the chord is defined by")
{
    // Both of these used to print as something else: a diminished triad with a
    // major 7th came out "Cdim", and a sus chord with a sixth came out "Csus4".
    CHECK_EQ (parsed ("CdimMaj7").toString(), std::string ("CdimMaj7"));
    CHECK_EQ (parsed ("C6sus4").toString(), std::string ("C6sus4"));
    CHECK_EQ (parsed ("C6sus2").toString(), std::string ("C6sus2"));

    // And the neighbours they were colliding with still print as themselves.
    CHECK_EQ (parsed ("Cdim").toString(), std::string ("Cdim"));
    CHECK_EQ (parsed ("Cdim7").toString(), std::string ("Cdim7"));
    CHECK_EQ (parsed ("Csus4").toString(), std::string ("Csus4"));
    CHECK_EQ (parsed ("C7sus4").toString(), std::string ("C7sus4"));
    CHECK_EQ (parsed ("C13sus4").toString(), std::string ("C13sus4"));
}

//==============================================================================
TEST ("two spellings of a sixth-with-seventh chord agree on roles")
{
    /*  `C6maj7` and `Cmaj13` are the same pitches, and the 9-semitone tone used
        to come back as role `sixth` from the first and role `extension` from
        the second. `guideTones()` is a role filter, so the first answered with
        *three* guide tones - and every consumer that assumes two (the drill's
        required list, `voiceGuideTones`' two key badges, `voiceLeadingCost`,
        `classify`'s shell rule) saw a different list depending on how somebody
        had written the chord down.

        The file's own comment always said what should happen: "on a chord with
        no seventh the 6th carries the sound; alongside a seventh it is heard as
        the 13th". Only the `essential` flag followed it.
    */
    const auto sixSeven = parsed ("C6maj7");
    const auto thirteenth = parsed ("Cmaj13");

    CHECK_EQ (sixSeven.guideTones().size(), std::size_t (2));
    CHECK_EQ (sixSeven.guideTones().size(), thirteenth.guideTones().size());

    //  The same two: the 3rd and the major 7th.
    CHECK (hasTone (sixSeven, 9));          // the 6 is still in the chord
    CHECK (! hasEssentialTone (sixSeven, 9));  // as colour, not as the chord

    for (const auto& tone : sixSeven.guideTones())
        CHECK (tone.semitones == 4 || tone.semitones == 11);

    /*  A 6th chord with no seventh is untouched - there the 6 *is* the tone
        that slot wants, which is what makes a shell voicing of a C6 possible. */
    const auto six = parsed ("C6");

    CHECK_EQ (six.guideTones().size(), std::size_t (2));
    CHECK (hasEssentialTone (six, 9));
}

TEST ("the eleventh that stands in for a third, and the three that do not")
{
    /*  One rule, read by four callers: a drill deciding whether the 3rd may go,
        the analyser deciding whether a missing one is a fault, the voicing
        search deciding whether to offer a shape without one, and the finding
        that remarks on sounding both. `ChordSymbol` owns it so they cannot
        disagree.
    */
    CHECK (parsed ("C11").namesANaturalEleventh());
    CHECK (parsed ("C11").eleventhStandsInForTheThird());
    CHECK (parsed ("Eb11").eleventhStandsInForTheThird());

    //  A minor 11th's 3rd is a whole tone from its 11th - mild, not a clash -
    //  so dropping it is taste and stays behind the player's own setting.
    CHECK (parsed ("Fm11").namesANaturalEleventh());
    CHECK (! parsed ("Fm11").eleventhStandsInForTheThird());

    //  A #11 colours the chord rather than replacing anything.
    CHECK (! parsed ("C13#11").namesANaturalEleventh());
    CHECK (! parsed ("Cmaj7#11").eleventhStandsInForTheThird());

    /*  **`Cadd11` is the one that is easy to get wrong.** `add11` parses to the
        same extension as `11`, so the fact is true of it - but "add" means the
        11th joins a triad whose 3rd is exactly what was asked for. The seventh
        is what tells the dominant-11 sonority from an added colour tone. */
    CHECK (parsed ("Cadd11").namesANaturalEleventh());
    CHECK (! parsed ("Cadd11").eleventhStandsInForTheThird());

    //  And a suspended chord has no 3rd to replace, which thirdSemitones()
    //  answers for free by reporting 5.
    CHECK (! parsed ("C13sus4").eleventhStandsInForTheThird());
}

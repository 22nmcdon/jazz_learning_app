#include "TestFramework.h"
#include "jazz/core/VoicingAnalyzer.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace jazz::core;

namespace
{
    ChordSymbol chordFrom (const std::string& text)
    {
        const auto chord = ChordSymbol::parse (text);
        CHECK (chord.has_value());
        return *chord;
    }

    bool mentions (const VoicingAnalysis& analysis, const std::string& fragment)
    {
        if (analysis.summary.find (fragment) != std::string::npos)
            return true;

        for (const auto& finding : analysis.findings)
            if (finding.message.find (fragment) != std::string::npos)
                return true;

        for (const auto& suggestion : analysis.suggestions)
            if (suggestion.find (fragment) != std::string::npos)
                return true;

        return false;
    }

    bool hasProblem (const VoicingAnalysis& analysis)
    {
        for (const auto& finding : analysis.findings)
            if (finding.severity == FindingSeverity::problem)
                return true;

        return false;
    }
}

TEST ("recognises a rootless left-hand voicing as correct")
{
    // Cm7 played as the A-form rootless shape: Eb3 G3 Bb3 D4.
    const VoicingAnalyzer analyzer;
    const auto analysis = analyzer.analyse (Voicing::fromNotes ({ 51, 55, 58, 62 }), chordFrom ("Cm7"));

    CHECK (analysis.type == VoicingType::rootlessLeftHand);
    CHECK (analysis.matchesChord);
    CHECK (! hasProblem (analysis));
    CHECK_EQ (analysis.score, 100);
}

TEST ("does not penalise a rootless voicing for having no root")
{
    const VoicingAnalyzer analyzer;
    const auto analysis = analyzer.analyse (Voicing::fromNotes ({ 52, 57, 58, 62 }), chordFrom ("C7"));

    CHECK (analysis.missingTones.empty());
    CHECK (mentions (analysis, "No root"));
}

TEST ("but does flag the missing root when the caller demands it")
{
    VoicingAnalyzer::Options options;
    options.requireRoot = true;

    const VoicingAnalyzer analyzer { options };
    const auto analysis = analyzer.analyse (Voicing::fromNotes ({ 52, 57, 58, 62 }), chordFrom ("C7"));

    CHECK_EQ (analysis.missingTones.size(), std::size_t (1));
    CHECK (analysis.missingTones.front().role == ChordToneRole::root);
}

TEST ("catches a missing third")
{
    // C, G, Bb: no third, so the chord quality is undefined.
    const VoicingAnalyzer analyzer;
    const auto analysis = analyzer.analyse (Voicing::fromNotes ({ 48, 55, 58 }), chordFrom ("C7"));

    CHECK (! analysis.matchesChord);
    CHECK (hasProblem (analysis));
    CHECK (mentions (analysis, "Missing the 3"));
    CHECK (analysis.score < 70);
}

TEST ("catches a missing seventh")
{
    const VoicingAnalyzer analyzer;
    const auto analysis = analyzer.analyse (Voicing::fromNotes ({ 48, 52, 55 }), chordFrom ("Cmaj7"));

    CHECK (! analysis.matchesChord);
    CHECK (mentions (analysis, "Missing the maj7"));
}

TEST ("flags a note that is outside both the chord and its scale")
{
    // Dm7 with a C# in it: outside D Dorian.
    const VoicingAnalyzer analyzer;
    const auto analysis = analyzer.analyse (Voicing::fromNotes ({ 50, 53, 57, 61 }), chordFrom ("Dm7"));

    CHECK (! analysis.matchesChord);
    CHECK_EQ (analysis.outsideNotes.size(), std::size_t (1));
    CHECK_EQ (analysis.outsideNotes.front(), 61);
}

TEST ("flags a scale tone that clashes a semitone above a chord tone")
{
    // Cmaj7 with the natural 4th (F) held against the 3rd (E).
    const VoicingAnalyzer analyzer;
    const auto analysis = analyzer.analyse (Voicing::fromNotes ({ 60, 64, 65, 71 }), chordFrom ("Cmaj7"));

    CHECK (! analysis.matchesChord);
    CHECK (mentions (analysis, "semitone above a chord tone"));
    CHECK (analysis.outsideNotes.empty());  // in the scale, just not against this chord
}

TEST ("accepts an unnamed tension as good colour")
{
    // Dm7 with the 9th on top: not in the symbol, but idiomatic.
    const VoicingAnalyzer analyzer;
    const auto analysis = analyzer.analyse (Voicing::fromNotes ({ 50, 53, 60, 64 }), chordFrom ("Dm7"));

    CHECK (analysis.matchesChord);
    CHECK (mentions (analysis, "good colour"));
}

TEST ("warns about close intervals in the low register")
{
    // Root-position Cmaj7 an octave too low: C2 E2 G2 B2.
    const VoicingAnalyzer analyzer;
    const auto analysis = analyzer.analyse (Voicing::fromNotes ({ 36, 40, 43, 47 }), chordFrom ("Cmaj7"));

    CHECK (mentions (analysis, "muddy"));
}

TEST ("classifies the common voicing shapes")
{
    const auto cmaj7 = chordFrom ("Cmaj7");

    CHECK (VoicingAnalyzer::classify (Voicing::fromNotes ({ 48, 52, 59 }), cmaj7) == VoicingType::shell);
    CHECK (VoicingAnalyzer::classify (Voicing::fromNotes ({ 48, 52, 55, 59 }), cmaj7) == VoicingType::rootPosition);
    CHECK (VoicingAnalyzer::classify (Voicing::fromNotes ({ 52, 55, 59, 62 }), cmaj7) == VoicingType::rootlessLeftHand);
    CHECK (VoicingAnalyzer::classify (Voicing::fromNotes ({ 52, 59, 62, 64 }), cmaj7) == VoicingType::twoHandedRootless);
    CHECK (VoicingAnalyzer::classify (Voicing::fromNotes ({ 60 }), cmaj7) == VoicingType::singleNote);
    CHECK (VoicingAnalyzer::classify (Voicing::fromNotes ({}), cmaj7) == VoicingType::unknown);
}

TEST ("a bigger hand never makes a six-note voicing read as root position")
{
    /*  The declared reach moves two boundaries, and before this it moved them
        both without limit. `Eb11` voiced as `Eb Bb Db F Ab C` is six notes
        across 21 semitones - the shape a player actually holds for a dominant
        11th, root and fifth in the left hand, the rest in the right. With the
        five-semitone allowance applying at any note count it read as a solo
        voicing for a hand that declared a ninth and as **root position** for
        one that declared a tenth: the bigger hand, the more compact verdict,
        for notes no hand of any size holds in one.

        Swept over the reach rather than asked at the default, because the
        default is the one setting at which it read correctly. */
    const auto eb11 = chordFrom ("Eb11");
    const auto voicing = Voicing::fromNotes ({ 51, 58, 61, 65, 68, 72 });

    CHECK_EQ (voicing.spanInSemitones(), 21);

    for (auto reach = 5; reach < voicing.spanInSemitones(); ++reach)
        CHECK_EQ (voicingTypeName (VoicingAnalyzer::classify (voicing, eb11, reach)),
                  voicingTypeName (VoicingType::solo));

    /*  **And the boundary is the voicing's own span, which is the honest place
        for it.** A hand that declares 21 semitones covers these notes, so root
        position stops being the wrong answer and becomes a defensible one -
        this is no longer the allowance speaking, it is the declared hand. The
        picker tops out at a 12th (19), so nothing on the menu reaches it; the
        row is here so the limit is written down rather than discovered. */
    CHECK (VoicingAnalyzer::classify (voicing, eb11, 21) == VoicingType::rootPosition);
}

TEST ("the one-note allowance stops at the solo gate and nowhere else")
{
    /*  The bound of the rule above, which is narrower than the argument for it
        and deliberately so. "A rooted voicing gets one note's worth of slack"
        would also say that *any* five-note voicing wider than the hand has
        stopped being root position - but applying it at the root-position
        boundary as well was measured and rejected: it turned 14 of the rich
        root-position voicings the generator offers into spread voicings for a
        hand that declared an octave, which is the app marking its own examples
        as the wrong shape. So the limit is applied where it was shown wrong and
        not by analogy anywhere else.

        What that leaves: a five-note voicing wider than the hand reads as solo
        when it has the solo *shape* - a left-hand pair, then a leap - and still
        as root position when it does not. The leap was always what told those
        two apart; this row is here so the asymmetry is on purpose and stays
        legible rather than looking like a miss. */
    const auto c9 = chordFrom ("C9");

    for (auto reach = 12; reach <= 24; ++reach)
    {
        //  Five notes spanning a semitone past the hand, with the leap: the
        //  root, its fifth, then a jump to three notes of colour.
        const auto withTheLeap = Voicing::fromNotes ({ 48, 55, 48 + reach - 2,
                                                      48 + reach - 1, 48 + reach + 1 });
        CHECK_EQ (voicingTypeName (VoicingAnalyzer::classify (withTheLeap, c9, reach)),
                  voicingTypeName (VoicingType::solo));

        //  Just as wide, just as many notes, no leap - the second note is a
        //  minor third up, too close to be a left hand holding its own pair.
        const auto blocked = Voicing::fromNotes ({ 48, 51, 48 + reach - 2,
                                                  48 + reach - 1, 48 + reach + 1 });
        CHECK_EQ (voicingTypeName (VoicingAnalyzer::classify (blocked, c9, reach)),
                  voicingTypeName (VoicingType::rootPosition));
    }
}

TEST ("suggests idiomatic voicings when the played one can be improved")
{
    const VoicingAnalyzer analyzer;
    const auto analysis = analyzer.analyse (Voicing::fromNotes ({ 48, 55 }), chordFrom ("Cm7"));

    CHECK (! analysis.examples.empty());
    CHECK (! analysis.suggestions.empty());
}

TEST ("idiomatic voicings actually contain the chord's guide tones")
{
    for (const auto& text : { "Cm7", "F7", "Bbmaj7", "Em7b5", "A7alt" })
    {
        const auto chord = chordFrom (text);

        for (auto type : { VoicingType::shell, VoicingType::rootPosition,
                           VoicingType::rootlessLeftHand, VoicingType::twoHandedRootless })
        {
            for (const auto& voicing : idiomaticVoicings (chord, type))
            {
                CHECK (! voicing.isEmpty());

                for (const auto& guide : chord.guideTones())
                    CHECK (voicing.containsPitchClass (chord.root() + guide.semitones));
            }
        }
    }
}

TEST ("generated rootless voicings pass their own analysis")
{
    const VoicingAnalyzer analyzer;

    for (const auto& text : { "Cm7", "F7", "Bbmaj7", "Dm7", "G7b9" })
    {
        const auto chord = chordFrom (text);

        for (const auto& voicing : idiomaticVoicings (chord, VoicingType::rootlessLeftHand, 53))
        {
            const auto analysis = analyzer.analyse (voicing, chord);
            CHECK (analysis.matchesChord);
        }
    }
}

TEST ("problems are reported before confirmations")
{
    // A rootless Dm7 with an outside Bb: the "no root is fine" note must not
    // push the outside note out of a short feedback panel.
    const VoicingAnalyzer analyzer;
    const auto analysis = analyzer.analyse (Voicing::fromNotes ({ 53, 57, 58, 60, 64 }), chordFrom ("Dm7"));

    CHECK (! analysis.findings.empty());
    CHECK (analysis.findings.front().severity == FindingSeverity::problem);

    auto lastSeverity = static_cast<int> (FindingSeverity::problem) + 1;

    for (const auto& finding : analysis.findings)
    {
        CHECK (static_cast<int> (finding.severity) <= lastSeverity);
        lastSeverity = static_cast<int> (finding.severity);
    }
}

TEST ("describes a voicing by note name")
{
    CHECK_EQ (Voicing::fromNotes ({ 51, 55, 58, 62 }).describe(), std::string ("Eb3 G3 Bb3 D4"));
}

//==============================================================================
// Practising one shape: the analyser judges the voicing as an exercise as well
// as a chord.

namespace
{
    VoicingAnalyzer practising (VoicingType type)
    {
        VoicingAnalyzer::Options options;
        options.practiseType = type;
        return VoicingAnalyzer { options };
    }
}

TEST ("accepts the shape being practised")
{
    // Root-position Cmaj7: C E G B.
    const auto analysis = practising (VoicingType::rootPosition)
                              .analyse (Voicing::fromNotes ({ 48, 52, 55, 59 }), chordFrom ("Cmaj7"));

    CHECK (analysis.matchesStyle);
    CHECK (analysis.expectedType.has_value());
    CHECK (mentions (analysis, "as asked for"));
}

TEST ("says so when a rootless voicing turns up in a root-position exercise")
{
    // E G B D spells Cmaj7 perfectly - but there is no root under it.
    const auto analysis = practising (VoicingType::rootPosition)
                              .analyse (Voicing::fromNotes ({ 52, 55, 59, 62 }), chordFrom ("Cmaj7"));

    CHECK (analysis.matchesChord);      // the notes are right
    CHECK (! analysis.matchesStyle);    // the exercise is not
    CHECK (hasProblem (analysis));
    CHECK (mentions (analysis, "C needs to be the lowest note"));
    CHECK (analysis.score < 85);
}

TEST ("says so when the root turns up in a rootless exercise")
{
    const auto analysis = practising (VoicingType::rootlessLeftHand)
                              .analyse (Voicing::fromNotes ({ 48, 52, 55, 59 }), chordFrom ("Cmaj7"));

    CHECK (! analysis.matchesStyle);
    CHECK (hasProblem (analysis));
    CHECK (mentions (analysis, "leave the C to the bass"));
}

TEST ("a shape mismatch that is not about the root is a milder note")
{
    // A rootless left-hand voicing where two-handed ones are being practised.
    const auto analysis = practising (VoicingType::twoHandedRootless)
                              .analyse (Voicing::fromNotes ({ 52, 55, 59, 62 }), chordFrom ("Cmaj7"));

    CHECK (! analysis.matchesStyle);
    CHECK (! hasProblem (analysis));
    CHECK (mentions (analysis, "this exercise is on two-handed rootless voicings"));
}

TEST ("the root is reported once, not twice, while practising")
{
    const auto analysis = practising (VoicingType::rootPosition)
                              .analyse (Voicing::fromNotes ({ 52, 55, 59, 62 }), chordFrom ("Cmaj7"));

    auto mentionsOfRoot = 0;

    for (const auto& finding : analysis.findings)
        if (finding.message.find ("root") != std::string::npos)
            ++mentionsOfRoot;

    CHECK_EQ (mentionsOfRoot, 1);
}

TEST ("examples show the shape being practised, not the one played")
{
    const auto analysis = practising (VoicingType::rootPosition)
                              .analyse (Voicing::fromNotes ({ 52, 55, 59, 62 }), chordFrom ("Cmaj7"));

    CHECK (! analysis.examples.empty());

    // Every example puts the root at the bottom, which is what was asked for.
    for (const auto& example : analysis.examples)
        CHECK_EQ (jazz::core::toPitchClass (example.lowestNote()), 0);
}

TEST ("with no shape being practised, any shape is accepted")
{
    const VoicingAnalyzer analyzer;
    const auto analysis = analyzer.analyse (Voicing::fromNotes ({ 52, 55, 59, 62 }), chordFrom ("Cmaj7"));

    CHECK (analysis.matchesStyle);
    CHECK (! analysis.expectedType.has_value());
    CHECK (! hasProblem (analysis));
}

TEST ("the summary names the shape that was missed")
{
    const auto analysis = practising (VoicingType::rootlessLeftHand)
                              .analyse (Voicing::fromNotes ({ 48, 52, 55, 59 }), chordFrom ("Cmaj7"));

    CHECK (analysis.summary.find ("rootless left-hand voicing") != std::string::npos);
}

//==============================================================================
// The shapes each voicing type is built from. These are the structures a player
// learns by name, so they are pinned here rather than left to the builder.
namespace
{
    /** The voicing's notes as semitones above the chord's root, in order:
        "4 11 2" is a third, a seventh and a ninth.
    */
    std::string degreesOf (const Voicing& voicing, const ChordSymbol& chord)
    {
        std::string degrees;

        for (auto note : voicing.midiNotes)
            degrees += (degrees.empty() ? "" : " ")
                     + std::to_string (toPitchClass (note - static_cast<int> (chord.root())));

        return degrees;
    }

    Voicing suggestion (const std::string& symbol, VoicingType type, std::size_t index,
                        int anchor = 53, VoicingDensity density = VoicingDensity::plain)
    {
        const auto voicings = idiomaticVoicings (chordFrom (symbol), type, anchor, density);
        CHECK (voicings.size() > index);
        return voicings.size() > index ? voicings[index] : Voicing {};
    }
}

TEST ("a rootless left hand is 3-7-9 and 7-3-13")
{
    // Cmaj7: E B D, then B E A.
    CHECK_EQ (degreesOf (suggestion ("Cmaj7", VoicingType::rootlessLeftHand, 0), chordFrom ("Cmaj7")),
              std::string ("4 11 2"));
    CHECK_EQ (degreesOf (suggestion ("Cmaj7", VoicingType::rootlessLeftHand, 1), chordFrom ("Cmaj7")),
              std::string ("11 4 9"));
}

TEST ("the left-hand shapes take the alterations the symbol names")
{
    // G7alt: 3-7-b9 and 7-3-b13, which is where an altered chord lives.
    CHECK_EQ (degreesOf (suggestion ("G7alt", VoicingType::rootlessLeftHand, 0), chordFrom ("G7alt")),
              std::string ("4 10 1"));
    CHECK_EQ (degreesOf (suggestion ("G7alt", VoicingType::rootlessLeftHand, 1), chordFrom ("G7alt")),
              std::string ("10 4 8"));
}

TEST ("a two-handed voicing is 3-7 under 9-13")
{
    const auto chord = chordFrom ("Cmaj7");
    const auto voicing = suggestion ("Cmaj7", VoicingType::twoHandedRootless, 0);

    CHECK_EQ (degreesOf (voicing, chord), std::string ("4 11 2 9"));

    // The left hand takes the lower two, the right hand the upper two.
    CHECK (voicing.midiNotes[1] - voicing.midiNotes[0] <= 12);
    CHECK (voicing.midiNotes[3] - voicing.midiNotes[2] <= 12);
}

TEST ("a solo voicing holds its own root")
{
    const auto chord = chordFrom ("Cmaj7");
    const auto voicing = suggestion ("Cmaj7", VoicingType::solo, 0, 40);

    // Root and seventh in the left hand, then 3-13-9 in the right.
    CHECK_EQ (degreesOf (voicing, chord), std::string ("0 11 4 9 2"));
    CHECK_EQ (toPitchClass (voicing.lowestNote()), static_cast<int> (chord.root()));
}

TEST ("the left hand of a solo voicing opens out as it goes down")
{
    const auto chord = chordFrom ("Cmaj7");

    CHECK_EQ (soloLeftHandPartner (chord, 60), 11);   // C4: the seventh
    CHECK_EQ (soloLeftHandPartner (chord, 48), 11);   // C3: still the seventh
    CHECK_EQ (soloLeftHandPartner (chord, 43), 7);    // G2: the fifth
    CHECK_EQ (soloLeftHandPartner (chord, 36), 12);   // C2: only the octave
}

TEST ("a solo voicing keeps the root out of the right hand")
{
    for (const auto* symbol : { "Cmaj7", "Dm7", "G7alt", "Bbm6", "Cm7b5" })
    {
        const auto chord = chordFrom (symbol);

        for (auto index : { std::size_t (0), std::size_t (1) })
        {
            const auto voicing = suggestion (symbol, VoicingType::solo, index, 40);

            for (std::size_t i = 2; i < voicing.midiNotes.size(); ++i)
                CHECK (toPitchClass (voicing.midiNotes[i]) != static_cast<int> (chord.root()));
        }
    }
}

TEST ("a rich voicing says more than the plain one it is built on")
{
    const auto chord = chordFrom ("Cmaj7");
    const auto plain = suggestion ("Cmaj7", VoicingType::rootlessLeftHand, 0);
    const auto rich = suggestion ("Cmaj7", VoicingType::rootlessLeftHand, 0, 53, VoicingDensity::rich);

    CHECK (rich.size() > plain.size());

    // The base shape is still in there: 3, 7 and 9, with the 13th added.
    for (auto degree : { 4, 11, 2, 9 })
        CHECK (rich.containsPitchClass (toPitchClass (static_cast<int> (chord.root()) + degree)));
}

TEST ("a shell has no richer form, because a fourth note would stop it being one")
{
    const auto plain = idiomaticVoicings (chordFrom ("Cmaj7"), VoicingType::shell, 53);
    const auto rich = idiomaticVoicings (chordFrom ("Cmaj7"), VoicingType::shell, 53,
                                         VoicingDensity::rich);

    CHECK_EQ (rich.size(), plain.size());

    for (std::size_t i = 0; i < rich.size(); ++i)
        CHECK_EQ (rich[i].describe(), plain[i].describe());
}

TEST ("every voicing offered for a shape is read back as that shape")
{
    // Otherwise "show me one" hands the player a voicing the analyser then marks
    // as the wrong shape.
    //
    // **The seventh-less qualities are in this list because they were not, and
    // every one of them was broken.** `seventhOf` answers 9 for a chord with no
    // seventh - right for a 6th chord, whose 6 is a real chord tone taking that
    // slot, and wrong for a triad, which has neither. So a "shell voicing" of C
    // came out `C E A`: a C6 voicing, not a C shell, and it classified as root
    // position. Twelve voicings across six qualities, invisible because this
    // sweep had no triad in it - augmented harmony arrived with L21 and the
    // voicing sweep was never widened to match.
    const char* symbols[] = { "Cmaj7", "Dm7", "G7", "G7alt", "Cm7b5", "C7sus4",
                              "Ebmaj7", "Am7", "F#7b9", "Bbm6", "CmMaj7", "Adim7",
                              "C", "Cm", "C+", "Cdim", "Csus4", "C6", "Cm6" };

    const std::pair<VoicingType, int> types[] = {
        { VoicingType::shell,             48 },
        { VoicingType::rootPosition,      48 },
        { VoicingType::rootlessLeftHand,  53 },
        { VoicingType::twoHandedRootless, 48 },
        { VoicingType::solo,              40 },
        { VoicingType::spread,            40 }
    };

    for (const auto* symbol : symbols)
    {
        const auto chord = chordFrom (symbol);

        for (const auto& entry : types)
            for (auto density : { VoicingDensity::plain, VoicingDensity::rich })
                for (const auto& voicing : idiomaticVoicings (chord, entry.first, entry.second, density))
                    CHECK_EQ (voicingTypeName (VoicingAnalyzer::classify (voicing, chord)),
                              voicingTypeName (entry.first));
    }
}

TEST ("and still reads back as that shape for a hand that is not the default one")
{
    /*  The same sweep over the thing it never varied. Three of these shapes are
        named for how many hands they take, and `classify` answers that about
        the hand it is given - so asking only at the default was asking the one
        question that happened to come out right. At a declared 10th, 15 of the
        436 voicings offered came back as a different shape; at a 12th, 31, all
        but one of them a two-handed rootless voicing read as a one-hand one,
        which for a tenth it honestly was. The generator takes the reach now and
        spaces those shapes for the hand asked about.

        The five reaches are the ones the picker offers. Below them the shapes
        are simply wider than the hand - a rootless 3-7-9 cannot be made
        narrower than the chord's own notes - and that is answered by
        `canBePlayed` not setting the task, not by the generator. */
    const char* symbols[] = { "Cmaj7", "Dm7", "G7", "G7alt", "Cm7b5", "C7sus4",
                              "Ebmaj7", "Am7", "F#7b9", "Bbm6", "CmMaj7", "Adim7",
                              "C", "Cm", "C+", "Cdim", "Csus4", "C6", "Cm6" };

    const std::pair<VoicingType, int> types[] = {
        { VoicingType::shell,             48 },
        { VoicingType::rootPosition,      48 },
        { VoicingType::rootlessLeftHand,  53 },
        { VoicingType::twoHandedRootless, 48 },
        { VoicingType::solo,              40 },
        { VoicingType::spread,            40 }
    };

    auto offered = 0;

    for (auto reach : { 12, 14, 16, 17, 19 })
        for (const auto* symbol : symbols)
        {
            const auto chord = chordFrom (symbol);

            for (const auto& entry : types)
                for (auto density : { VoicingDensity::plain, VoicingDensity::rich })
                    for (const auto& voicing : idiomaticVoicings (chord, entry.first, entry.second,
                                                                  density, reach))
                    {
                        ++offered;
                        CHECK_EQ (voicingTypeName (VoicingAnalyzer::classify (voicing, chord, reach)),
                                  voicingTypeName (entry.first));
                    }
        }

    CHECK (offered > 2000);   // five reaches' worth, or it swept one by mistake
}

TEST ("chord practice never marks its own example the wrong shape")
{
    /*  The promise one layer up, and the one that actually reaches a player.
        `matchesStyle` is strict equality against the shape being practised, and
        the examples beside the verdict come from the same generator - so if the
        two disagree the panel says "that is not a two-handed voicing" while
        offering a voicing it would say the same thing about.

        This asks it the way the page does: practise a shape, play the app's own
        suggestion for it, and see whether it passes. Two things keep it true
        and this row does not care which did the work - the generator spacing
        for the hand, and `analyse` filtering what it offers by the same
        comparison that produces the verdict. */
    const char* symbols[] = { "Cmaj7", "Dm7", "G7", "G7alt", "Cm7b5", "C7sus4",
                              "Ebmaj7", "Am7", "F#7b9", "Bbm6", "CmMaj7", "Adim7",
                              "C", "Cm", "C+", "Cdim", "Csus4", "C6", "Cm6" };

    const std::pair<VoicingType, int> types[] = {
        { VoicingType::shell,             48 },
        { VoicingType::rootPosition,      48 },
        { VoicingType::rootlessLeftHand,  53 },
        { VoicingType::twoHandedRootless, 48 },
        { VoicingType::solo,              40 },
        { VoicingType::spread,            40 }
    };

    auto played = 0;

    for (auto reach : { 12, 14, 16, 17, 19 })
        for (const auto* symbol : symbols)
        {
            const auto chord = chordFrom (symbol);

            for (const auto& entry : types)
            {
                VoicingAnalyzer::Options options;
                options.practiseType = entry.first;
                options.reachSemitones = reach;

                const VoicingAnalyzer analyzer { options };

                for (auto density : { VoicingDensity::plain, VoicingDensity::rich })
                    for (const auto& example : idiomaticVoicings (chord, entry.first, entry.second,
                                                                  density, reach))
                    {
                        ++played;
                        CHECK (analyzer.analyse (example, chord).matchesStyle);
                    }
            }
        }

    CHECK (played > 2000);
}

TEST ("every voicing offered passes the analyser's own reading of the chord")
{
    /*  The third invariant over this table, and the one the other two could not
        see. "Reads back as that shape" asks whether the *shape* is right and
        says nothing about the notes; "no stretch no hand has" asks about the
        span. A voicing can satisfy both and still contain a note that is in
        neither the chord nor the scale the chord implies - which is the one
        thing the app must never offer, because `matchesChord` is what the
        analyser then tells the player.

        Measured before the fix, on this exact sweep: 162 of 2088 offered
        voicings failed it, across four chords - `C+` 54, `C7#9` 30, `C7b5` 48,
        `Cm7b9` 30. A `C+` was handed an A, the colour 6, which is ordinary over
        a major triad and is in neither the chord nor the whole-tone scale a
        `C+` reads against. `C7#9` was handed a natural 13th and `C7b5` a
        natural 9th, neither of which the altered scale has; `Cm7b9` a natural
        13th its C Phrygian does not have either. One cause: the generator chose
        its tensions from the symbol's extensions and never asked the scale the
        analyser would judge them by.

        **The fourth chord is why this sweeps three anchors.** An earlier pass
        at one anchor found three, not four: the solo shape's notes depend on
        where its root lands, through `soloLeftHandPartner`, so a failure there
        shows at some anchors and not others.

        **Swept with the analyser's default options on purpose.**
        `allowUnnamedTensions` defaults to on, which is the reading the engine
        has to be able to satisfy - a strict reading filters its own examples
        and is the player's choice, tested separately below.
    */
    const char* symbols[] = { "Cmaj7", "Dm7", "G7", "G7alt", "Cm7b5", "C7sus4",
                              "Ebmaj7", "Am7", "F#7b9", "Bbm6", "CmMaj7", "Adim7",
                              "C", "Cm", "C+", "Cdim", "Csus4", "C6", "Cm6",
                              "C7#9", "C7b5", "C7b13", "Cm7b9", "Cmaj7#11",
                              "G+", "Ab+" };

    const VoicingType types[] = { VoicingType::shell, VoicingType::rootPosition,
                                  VoicingType::rootlessLeftHand, VoicingType::twoHandedRootless,
                                  VoicingType::solo, VoicingType::spread };

    const VoicingAnalyzer analyzer;
    auto offered = 0;

    for (const auto* symbol : symbols)
    {
        const auto chord = chordFrom (symbol);

        for (auto type : types)
            for (auto anchor : { 48, 53, 57 })
                for (auto density : { VoicingDensity::plain, VoicingDensity::rich })
                    for (const auto& voicing : idiomaticVoicings (chord, type, anchor, density))
                    {
                        ++offered;
                        const auto analysis = analyzer.analyse (voicing, chord);

                        if (! analysis.matchesChord)
                            std::printf ("        %s offered for %s: %s\n", voicing.describe().c_str(),
                                         symbol, analysis.findings.empty()
                                                     ? "" : analysis.findings.front().message.c_str());

                        CHECK (analysis.matchesChord);
                    }
    }

    CHECK (offered > 1000);   // the sweep is only worth anything if it swept
}

TEST ("the colour 6 over a plain triad survives, because that is what a player plays")
{
    /*  The behaviour a blunt version of the fix above would quietly delete, and
        the reason `hasASeventhSlot` guards only two shapes rather than all of
        them. A rootless 3-6-9 over a bare C is ordinary pianism: the A and the
        D are not chord tones and are not meant to be, and C Ionian has both.

        So "a tension must be in the chord's scale" is the rule, and "a voicing
        contains only the chord's own notes" is not - the second would reject
        this, and `docs/HANDOFF.md` proposed it.
    */
    const auto c = chordFrom ("C");
    const auto rootless = idiomaticVoicings (c, VoicingType::rootlessLeftHand, 53);

    CHECK (! rootless.empty());
    CHECK (rootless.front().containsPitchClass (PitchClass { 4 }));    // E, the 3rd
    CHECK (rootless.front().containsPitchClass (PitchClass { 9 }));    // A, the 6th
    CHECK (rootless.front().containsPitchClass (PitchClass { 2 }));    // D, the 9th

    //  And the 6th chord whose 6 is a real chord tone keeps it in every shape,
    //  which is the case that makes this about the scale and not about triads.
    for (const auto& voicing : idiomaticVoicings (chordFrom ("C6"), VoicingType::shell, 48))
        CHECK (voicing.containsPitchClass (PitchClass { 9 }));
}

TEST ("an augmented triad is never handed the 6 its scale does not have")
{
    /*  The regression this names. `idiomaticVoicings (G+, rootlessLeftHand)`
        offered `B3 E4 A4`: the E is the 6th of G, and G whole tone is
        `G A B C# D# F` - no E anywhere. The analyser called it outside and the
        band played it.

        Checked in all twelve keys, because the generator works in offsets and a
        bug in one key is a bug in all of them.
    */
    for (int root = 0; root < 12; ++root)
    {
        const auto chord = chordFrom (pitchClassName (toPitchClass (root)) + "+");
        const auto sixth = toPitchClass (root + 9);

        for (auto type : { VoicingType::rootPosition, VoicingType::rootlessLeftHand,
                           VoicingType::twoHandedRootless, VoicingType::solo, VoicingType::spread })
            for (auto density : { VoicingDensity::plain, VoicingDensity::rich })
                for (const auto& voicing : idiomaticVoicings (chord, type, 53, density))
                {
                    CHECK (! voicing.containsPitchClass (sixth));

                    //  And the #5 that makes it augmented is in every one of
                    //  them: dropping the slot instead of filling it left the
                    //  rootless A form two notes long and silent about it.
                    CHECK (voicing.containsPitchClass (toPitchClass (root + 8)));
                }
    }
}

TEST ("an altered dominant takes the altered form of a tension, not the natural one")
{
    /*  The other two chords the sweep found, and the reason fixing the
        augmented triad alone would have been a test documenting a bug. Both
        read against the altered scale, which has no natural 9th and no natural
        13th; the generator used to hand them both.

        These are the voicings a pianist plays, so the fix is not merely
        compliance: `Bb E Ab` over a C7#9 and `E Bb Db` over a C7b5.
    */
    const auto sharpNine = chordFrom ("C7#9");
    const auto flatFive  = chordFrom ("C7b5");

    //  The two rootless shapes, by the names the generator gives them: the A
        //  form up from the 3rd, the B form up from the 7th. Which one carries
        //  which tension differs, so a test that asks the wrong one proves
        //  nothing - the first draft of this checked the A form for a b13 that
        //  only the B form has a slot for.
    const auto form = [] (const ChordSymbol& chord, std::size_t which)
    {
        const auto voicings = idiomaticVoicings (chord, VoicingType::rootlessLeftHand, 53);
        CHECK (voicings.size() > which);
        return voicings[which];
    };

    const auto aForm = [&form] (const ChordSymbol& chord) { return form (chord, 0); };
    const auto bForm = [&form] (const ChordSymbol& chord) { return form (chord, 1); };

    //  A natural 13th (A) over a C7#9, and a natural 9th (D) over a C7b5, are
    //  the two notes that used to be offered and are outside the altered scale.
    for (const auto& voicing : idiomaticVoicings (sharpNine, VoicingType::rootlessLeftHand, 53))
        CHECK (! voicing.containsPitchClass (PitchClass { 9 }));

    for (const auto& voicing : idiomaticVoicings (flatFive, VoicingType::rootlessLeftHand, 53))
        CHECK (! voicing.containsPitchClass (PitchClass { 2 }));

    //  The B form is the one with a 13th slot, so that is where the C7#9's
    //  natural 13th was and where its flat 13th now is. The C7b5's 9th is in
    //  the A form's own slot.
    CHECK (bForm (sharpNine).containsPitchClass (PitchClass { 8 }));   // Ab, the b13
    CHECK (aForm (flatFive).containsPitchClass (PitchClass { 1 }));    // Db, the b9

    //  And the A form of a C7#9 keeps the sharp 9th the symbol asked for: that
    //  half was never wrong, which is worth pinning beside the half that was.
    CHECK (aForm (sharpNine).containsPitchClass (PitchClass { 3 }));   // Eb, the #9

    //  **And it is not only the dominants.** `Cm7b9` reads against C Phrygian,
    //  which has a flat 13th and no natural one, so it was handed the same
    //  wrong note by the same rule - the fourth chord the sweep found, and one
    //  an earlier pass at a single anchor missed.
    const auto minorFlatNine = chordFrom ("Cm7b9");

    for (const auto& voicing : idiomaticVoicings (minorFlatNine, VoicingType::rootlessLeftHand, 53))
        CHECK (! voicing.containsPitchClass (PitchClass { 9 }));

    CHECK (bForm (minorFlatNine).containsPitchClass (PitchClass { 8 }));       // Ab, the b13

    //  A chord whose scale does hold the natural tension is untouched, which is
    //  what keeps this a fix rather than a change of vocabulary.
    CHECK (aForm (chordFrom ("Dm7")).containsPitchClass (PitchClass { 4 }));   // E, the 9th of D
    CHECK (aForm (chordFrom ("G7")).containsPitchClass (PitchClass { 9 }));    // A, the 9th of G
}

TEST ("a shape a chord cannot be voiced in is offered nothing, not something else")
{
    /*  The other half of the shell bug, and the assertion the sweep above was
        missing: it only ever checked the voicings it was *given*, so a shape
        built out of a note the chord does not have passed as long as it
        classified right.

        A shell is the root and the two guide tones by definition. A chord with
        no seventh and no sixth has nothing to put in that slot, so it gets no
        shell - an empty answer, which is a real one. It is not the same as a
        chord with no voicings: every other shape still has something to offer,
        because there the slot is colour and a 6th over a triad is ordinary
        pianism rather than a wrong note.
    */
    for (const auto* symbol : { "C", "Cm", "C+", "Cdim", "Csus4" })
    {
        const auto chord = chordFrom (symbol);

        CHECK (idiomaticVoicings (chord, VoicingType::shell, 48).empty());

        //  And the plain root position of a triad is the triad, with no
        //  invented seventh in it.
        const auto rooted = idiomaticVoicings (chord, VoicingType::rootPosition, 48);
        CHECK (! rooted.empty());

        for (auto note : rooted.front().midiNotes)
            CHECK (chord.containsPitchClass (toPitchClass (note)));
    }

    //  A 6th chord keeps its shell, because its 6 really is the chord tone that
    //  slot wants - which is what makes this about the missing note rather than
    //  about the missing seventh.
    for (const auto* symbol : { "C6", "Cm6" })
        CHECK (! idiomaticVoicings (chordFrom (symbol), VoicingType::shell, 48).empty());
}

TEST ("no suggested voicing asks for a stretch no hand has")
{
    // Both of these shapes put two notes in the left hand - 3-7, or the root and
    // its partner - and the rest in the right, so that is where they split. Each
    // side has to fall under one hand: an octave and a little, no more.
    const char* symbols[] = { "Cmaj7", "Dm7", "G7alt", "Cm7b5", "C7sus4", "Bbm6" };

    for (const auto* symbol : symbols)
    {
        const auto chord = chordFrom (symbol);

        for (auto type : { VoicingType::twoHandedRootless, VoicingType::solo })
            for (auto density : { VoicingDensity::plain, VoicingDensity::rich })
                for (const auto& voicing : idiomaticVoicings (chord, type, type == VoicingType::solo ? 40 : 48, density))
                {
                    CHECK (voicing.size() >= 4);

                    if (voicing.size() < 4)
                        continue;

                    CHECK (voicing.midiNotes[1] - voicing.midiNotes[0] <= 14);
                    CHECK (voicing.highestNote() - voicing.midiNotes[2] <= 14);
                }
    }
}

//==============================================================================
// Comping: the same two-handed shapes, chosen for where the last one left the
// hands rather than at a fixed anchor.
namespace
{
    /** Comps a progression straight through, as the page does bar by bar. */
    std::vector<Voicing> compThrough (const std::vector<std::string>& symbols)
    {
        std::vector<Voicing> played;
        std::vector<int> previous;

        for (const auto& symbol : symbols)
        {
            played.push_back (compingVoicing (chordFrom (symbol), previous));
            previous = played.back().midiNotes;
        }

        return played;
    }

    /** The widest a single hand moves anywhere in a comped progression. */
    int biggestLeap (const std::vector<Voicing>& played)
    {
        auto worst = 0;

        for (std::size_t i = 1; i < played.size(); ++i)
            worst = std::max (worst, std::abs (played[i].lowestNote() - played[i - 1].lowestNote()));

        return worst;
    }
}

TEST ("what a comping piano plays is a two-handed rootless voicing")
{
    // The invariant the suggestions are already held to: the app must never
    // play a voicing it would then read as a different kind of voicing.
    for (const auto& symbol : { "Cmaj7", "Dm7", "G7", "Bbmaj7", "Am7b5", "D7alt", "F6", "Ebmaj7" })
    {
        const auto chord = chordFrom (symbol);
        const auto voicing = compingVoicing (chord);

        CHECK (! voicing.isEmpty());
        CHECK (VoicingAnalyzer::classify (voicing, chord) == VoicingType::twoHandedRootless);
    }
}

TEST ("with nothing to lead from, comping opens on the shape the app would show")
{
    const auto chord = chordFrom ("Dm7");
    const auto opening = idiomaticVoicings (chord, VoicingType::twoHandedRootless,
                                            naturalAnchorFor (VoicingType::twoHandedRootless));

    CHECK (! opening.empty());
    CHECK_EQ (compingVoicing (chord).describe(), opening.front().describe());
}

TEST ("comping leads from the voicing before it rather than re-anchoring")
{
    const std::vector<std::string> tune { "Dm7", "G7", "Cmaj7", "Cm7", "F7", "Bbmaj7" };

    // What a fixed anchor costs: every chord spelled from scratch at C3.
    std::vector<Voicing> reanchored;

    for (const auto& symbol : tune)
        reanchored.push_back (idiomaticVoicings (chordFrom (symbol), VoicingType::twoHandedRootless,
                                                 naturalAnchorFor (VoicingType::twoHandedRootless)).front());

    const auto comped = compThrough (tune);

    CHECK (biggestLeap (comped) <= biggestLeap (reanchored));
    CHECK (biggestLeap (comped) <= 6);
}

TEST ("a chord repeated is comped the same way twice")
{
    // Nothing to gain by moving, so nothing moves: the cheapest voicing to
    // lead to from a voicing is that voicing.
    const auto twice = compThrough ({ "Cmaj7", "Cmaj7" });

    CHECK_EQ (twice[0].describe(), twice[1].describe());
}

TEST ("comping stays in its register over a long tune")
{
    /*  Voice leading on its own drifts: every chord picks the nearest voicing
        to the last one, and a progression that keeps rising takes the hands up
        with it until they are somewhere nobody comps. The window is what stops
        that, so the test is a tune that climbs. */
    const auto climbing = compThrough ({ "Cmaj7", "Ebmaj7", "Gbmaj7", "Amaj7", "Cmaj7",
                                         "Ebmaj7", "Gbmaj7", "Amaj7", "Cmaj7" });

    for (const auto& voicing : climbing)
    {
        CHECK (voicing.lowestNote() >= 45);    // A2
        CHECK (voicing.highestNote() <= 84);   // C6
    }
}

//==============================================================================
// A saved shape: what a voicing is once the key is taken out of it.

TEST ("a shape is read against the root below the voicing, never above it")
{
    // F A C E over Dm7 is a rootless left hand. Its root is the D below the F,
    // so the shape sits above a root nobody played rather than hanging under it.
    const auto shape = shapeOf (Voicing::fromNotes ({ 53, 57, 60, 64 }), chordFrom ("Dm7"));

    CHECK (shape.quality == ChordQuality::minor);
    CHECK (shape.anchorNote == 53);
    CHECK_EQ (shape.offsets.size(), std::size_t (4));
    CHECK (shape.offsets[0] == 3);
    CHECK (shape.offsets[1] == 7);
    CHECK (shape.offsets[2] == 10);
    CHECK (shape.offsets[3] == 14);

    for (const auto offset : shape.offsets)
        CHECK (offset >= 0);
}

TEST ("a shape saved over one chord comes back over the same one unchanged")
{
    const auto chord = chordFrom ("Ebmaj7");
    const auto played = Voicing::fromNotes ({ 51, 55, 58, 62 });

    CHECK_EQ (voicingFromShape (chord, shapeOf (played, chord)).describe(), played.describe());
}

TEST ("a shape transposes, which is the whole reason it is a shape")
{
    /*  The case that decided what a voicing is saved *against*. Saved against
        the literal symbol this shape would be invisible on Gm7; saved as
        offsets from the root it is the same shape a fourth up, note for note. */
    const auto shape = shapeOf (Voicing::fromNotes ({ 53, 57, 60, 64 }), chordFrom ("Dm7"));
    const auto moved = voicingFromShape (chordFrom ("Gm7"), shape);

    CHECK_EQ (moved.size(), std::size_t (4));

    for (std::size_t i = 0; i < moved.size(); ++i)
        CHECK (moved.midiNotes[i] - 53 == shape.offsets[i] + 5 - 3);

    // And the intervals between the voices are the shape, so they survive.
    CHECK (moved.midiNotes[1] - moved.midiNotes[0] == 4);
    CHECK (moved.midiNotes[2] - moved.midiNotes[1] == 3);
    CHECK (moved.midiNotes[3] - moved.midiNotes[2] == 4);
}

TEST ("a shape comes back in the register it was saved in, in every key")
{
    /*  The half a chart cannot give you. A shape found under the left hand has
        to come back under the left hand rather than wherever a default anchor
        would put it - so the root octave is chosen by the anchor, and the
        answer never lands an octave out however far the root has to move. */
    const auto shape = shapeOf (Voicing::fromNotes ({ 53, 57, 60, 64 }), chordFrom ("Dm7"));

    for (const auto* symbol : { "Cm7", "C#m7", "Dm7", "Ebm7", "Em7", "Fm7",
                                "F#m7", "Gm7", "Abm7", "Am7", "Bbm7", "Bm7" })
    {
        const auto moved = voicingFromShape (chordFrom (symbol), shape);

        CHECK (! moved.isEmpty());

        // Within a tritone of where it was saved: any further and the octave
        // was chosen wrongly rather than the key simply being far away.
        CHECK (std::abs (moved.lowestNote() - shape.anchorNote) <= 6);
    }
}

TEST ("a shape whose root sits above its own anchor still lands in register")
{
    /*  The off-by-an-octave case. A voicing low on the keyboard whose root
        pitch class is high in the octave is what breaks the arithmetic that
        looks obviously right, so it is walked rather than divided. */
    const auto shape = shapeOf (Voicing::fromNotes ({ 40, 47, 50 }), chordFrom ("Bm7"));
    const auto same = voicingFromShape (chordFrom ("Bm7"), shape);

    CHECK_EQ (same.describe(), Voicing::fromNotes ({ 40, 47, 50 }).describe());
}

TEST ("an empty voicing is an empty shape, and an empty shape sounds nothing")
{
    const auto nothing = shapeOf (Voicing {}, chordFrom ("Dm7"));

    CHECK (nothing.offsets.empty());
    CHECK (voicingFromShape (chordFrom ("Dm7"), nothing).isEmpty());
}

TEST ("every chord quality has a key and a name, and the keys are distinct")
{
    std::vector<std::string> keys;

    for (const auto quality : allChordQualities())
    {
        CHECK (! qualityKey (quality).empty());
        CHECK (! qualityName (quality).empty());
        keys.push_back (qualityKey (quality));
    }

    CHECK_EQ (keys.size(), allChordQualities().size());

    std::sort (keys.begin(), keys.end());
    CHECK (std::adjacent_find (keys.begin(), keys.end()) == keys.end());
}

//==============================================================================
//  Searching for voicings rather than looking them up.

TEST ("the search finds voicings the slot patterns cannot")
{
    /*  The reason this exists. `idiomaticVoicings` is a whitelist of about a
        dozen slot patterns and **none of them has an 11th slot** - `grep
        eleventh` over the builder finds nothing - so it can never offer an
        Fm11 with an 11th in it, the tone the symbol is named for. The search
        enumerates instead, so it can.
    */
    const auto fm11 = chordFrom ("Fm11");
    const auto eleventh = toPitchClass (fm11.root() + 5);   // Bb over F

    auto patternsHaveIt = false;

    for (auto type : { VoicingType::shell, VoicingType::rootPosition,
                       VoicingType::rootlessLeftHand, VoicingType::twoHandedRootless,
                       VoicingType::spread, VoicingType::solo })
        for (auto density : { VoicingDensity::plain, VoicingDensity::rich })
            for (const auto& voicing : idiomaticVoicings (fm11, type, 53, density))
                if (voicing.containsPitchClass (eleventh))
                    patternsHaveIt = true;

    CHECK (! patternsHaveIt);          // the gap this closes

    VoicingSearch search;
    search.most = 200;

    auto searchHasIt = false;

    for (const auto& voicing : voicingsWithin (fm11, search))
        if (voicing.containsPitchClass (eleventh))
            searchHasIt = true;

    CHECK (searchHasIt);
}

TEST ("every voicing the search returns is one the search would accept")
{
    /*  Self-consistency, and the same shape of promise the drill makes about
        its examples: whatever comes back has to survive the rules it was
        found by. A ranking that smuggled a rejected voicing to the top would
        be the "hands you one then marks it wrong" bug in another costume. */
    for (const auto* symbol : { "Fm11", "Cmaj7", "G7alt", "Bbm6", "C+", "Adim7" })
    {
        const auto chord = chordFrom (symbol);

        for (auto twoHands : { false, true })
        {
            VoicingSearch search;
            search.twoHands = twoHands;
            search.mostNotes = twoHands ? 7 : 5;
            search.most = 24;

            const auto found = voicingsWithin (chord, search);

            for (const auto& voicing : found)
            {
                //  Only notes of the chord.
                for (auto note : voicing.midiNotes)
                    CHECK (chord.containsPitchClass (toPitchClass (note)));

                //  The guide tones are there.
                for (const auto& tone : chord.guideTones())
                    CHECK (voicing.containsPitchClass (toPitchClass (chord.root() + tone.semitones)));

                //  No doublings, which is on by default.
                CHECK (voicing.doubledNotes().empty());

                //  And it fits the hands it was searched for.
                if (! twoHands)
                    CHECK (voicing.spanInSemitones() <= search.reachSemitones);
            }
        }
    }
}

TEST ("the search honours how many were asked for, and says nothing when nothing fits")
{
    const auto chord = chordFrom ("Fm11");

    VoicingSearch five;
    five.most = 5;
    CHECK (voicingsWithin (chord, five).size() <= 5);

    VoicingSearch none;
    none.most = 0;
    CHECK (voicingsWithin (chord, none).empty());

    /*  A reach no hand has to be asked about: four notes of this chord cannot
        be got inside three semitones, so the honest answer is nothing at all.
        That is what tells a drill it is asking for the impossible. */
    VoicingSearch tiny;
    tiny.reachSemitones = 3;
    tiny.fewestNotes = 4;
    CHECK (voicingsWithin (chord, tiny).empty());
}

TEST ("a tighter reach never finds more than a wider one")
{
    /*  Monotonicity, which is the property the drill's satisfiability check
        leans on: narrowing the hand can only ever take voicings away. */
    const auto chord = chordFrom ("Cmaj7");

    std::size_t previous = 0;

    for (auto reach : { 9, 12, 14, 16, 19 })
    {
        VoicingSearch search;
        search.reachSemitones = reach;

        const auto found = countVoicingsWithin (chord, search);
        CHECK (found >= previous);
        previous = found;
    }

    CHECK (previous > 0);
}

TEST ("the quality bars prune, and the measurement is the point")
{
    /*  The funnel, asserted rather than only reported, because the number is
        what the architecture was chosen on. Measured for Fm11 across two
        hands: 28,043 voicings pass the facts alone - every note in the chord,
        guide tones present, fits the hands, nothing muddy low down - and 2,001
        survive all three quality bars.

        That is a fourteenfold cut from rules alone, and it is **not** the few
        hundred a player would actually use. Pruning works and does not
        finish: ranking by what players really play is the part rules cannot
        do, which is why the named catalogue comes next rather than more
        heuristics. See `docs/DRILLS.md`.
    */
    const auto fm11 = chordFrom ("Fm11");

    VoicingSearch facts;
    facts.twoHands = true;
    facts.mostNotes = 7;

    /*  A tenth per hand, said out loud rather than taken from the default:
        the counts below are a measurement, and a measurement whose conditions
        move with somebody else's default is not one. */
    facts.reachSemitones = 16;
    facts.avoidDoublings = false;
    facts.avoidWideGaps = false;
    facts.guideToneAtTheBottom = false;

    auto all = facts;
    all.avoidDoublings = all.avoidWideGaps = all.guideToneAtTheBottom = true;

    const auto loose = countVoicingsWithin (fm11, facts);
    const auto tight = countVoicingsWithin (fm11, all);

    CHECK (loose > 20000);              // the facts alone are not a filter
    CHECK (tight < loose / 10);         // the bars are worth an order of magnitude
    CHECK (tight > 500);                // and they do not finish the job
}

//==============================================================================
TEST ("how far a hand stretches decides where one hand ends and two begin")
{
    /*  Two of `classify`'s boundaries are the same question - is this wider
        than one hand? - and both were fixed numbers standing in for a hand
        nobody had measured. Each moves with the player's reach now.

        Bb3 D4 F4 A4 is Gm11 rootless, four notes spanning eleven semitones,
        with no gap wide enough to say "two hands" on its own. So the span is
        what decides, and it decides differently for different hands - which is
        the right answer in both cases rather than a disagreement.
    */
    const auto gm11 = chordFrom ("Gm11");
    const auto rootless = Voicing::fromNotes ({ 58, 62, 65, 69 });

    CHECK_EQ (rootless.spanInSemitones(), 11);
    CHECK (VoicingAnalyzer::classify (rootless, gm11, 10) == VoicingType::twoHandedRootless);
    CHECK (VoicingAnalyzer::classify (rootless, gm11, 12) == VoicingType::rootlessLeftHand);

    /*  And the second boundary, five semitones further out, on a rooted
        voicing: G3 up to C5 is seventeen semitones, root position for a hand
        that can be asked for twelve and spread for one that cannot. The five
        semitones between the two boundaries are inherited, not re-derived. */
    const auto rooted = Voicing::fromNotes ({ 55, 58, 62, 65, 69, 72 });

    CHECK_EQ (rooted.spanInSemitones(), 17);
    CHECK (VoicingAnalyzer::classify (rooted, gm11, 10) == VoicingType::spread);
    CHECK (VoicingAnalyzer::classify (rooted, gm11, 12) == VoicingType::rootPosition);
}

TEST ("the default reach is the hand every judgment here used to assume")
{
    /*  The negative control for the parameter: a call that names no hand must
        read exactly as it did before there was one to name, or every existing
        caller - the line analyser reading a chord inside a solo among them -
        has quietly changed its mind.
    */
    const char* symbols[] = { "Cmaj7", "Dm7", "G7", "Gm11", "G7alt", "C6", "Cm7b5" };
    auto compared = 0;

    for (const auto* symbol : symbols)
    {
        const auto chord = chordFrom (symbol);

        for (auto type : { VoicingType::rootlessLeftHand, VoicingType::twoHandedRootless,
                           VoicingType::rootPosition, VoicingType::solo })
            for (auto density : { VoicingDensity::plain, VoicingDensity::rich })
                for (const auto& voicing : idiomaticVoicings (chord, type,
                                                              naturalAnchorFor (type), density))
                {
                    ++compared;
                    CHECK (VoicingAnalyzer::classify (voicing, chord)
                           == VoicingAnalyzer::classify (voicing, chord, oneHandByDefault));
                }
    }

    //  A negative control passes when it is empty, so say how much it saw.
    CHECK (compared > 50);
}

TEST ("asking whether one exists is not asking whether one is near the top")
{
    /*  Why `anyVoicingWithin` exists rather than callers sifting
        `voicingsWithin`'s answer. That answer is ranked and capped, so a
        voicing the rules accept can be absent from it - and "not in the best
        twelve" is a different answer from "does not exist". A drill that
        confused the two would hide an exercise that is perfectly playable.

        Demonstrated on the accepted voicing the ranking likes least, which is
        in the full list by construction and not in the capped one.
    */
    const auto fm11 = chordFrom ("Fm11");

    VoicingSearch everything;
    everything.most = 100000;

    const auto all = voicingsWithin (fm11, everything);
    CHECK (all.size() > 12);

    const auto& worst = all.back();
    const auto isWorst = [&] (const Voicing& voicing) { return voicing.midiNotes == worst.midiNotes; };

    VoicingSearch capped;   // the default cap
    auto inTheList = false;

    for (const auto& voicing : voicingsWithin (fm11, capped))
        inTheList = inTheList || isWorst (voicing);

    CHECK (! inTheList);
    CHECK (anyVoicingWithin (fm11, capped, isWorst));

    //  And it says no when it means no, rather than only ever yes.
    CHECK (! anyVoicingWithin (fm11, capped, [] (const Voicing&) { return false; }));
}

//==============================================================================
TEST ("and reads the same note as not in the symbol when asked to")
{
    /*  The other half of "accepts an unnamed tension as good colour", and the
        same notes: Dm7 with the 9th on top. Both readings are useful and they
        are not the same question - a chart's C7 very often means a C13, and
        somebody practising the chord in front of them wants to be told when
        they played a different one.

        A **suggestion** rather than a problem, which is the honest severity:
        the note is in the scale and sounds fine, and what is wrong with it is
        only that the symbol does not name it. `matchesChord` is what carries
        the verdict.
    */
    VoicingAnalyzer::Options strictly;
    strictly.allowUnnamedTensions = false;

    const auto notes = Voicing::fromNotes ({ 50, 53, 60, 64 });
    const auto dm7 = chordFrom ("Dm7");

    const auto loose = VoicingAnalyzer().analyse (notes, dm7);
    const auto strict = VoicingAnalyzer (strictly).analyse (notes, dm7);

    CHECK (loose.matchesChord);
    CHECK (! strict.matchesChord);
    CHECK (mentions (strict, "does not name"));

    //  One direction only: a voicing with *less* in it does not pass either
    //  way, and a note outside the chord's scale is a problem in both.
    const auto thin = Voicing::fromNotes ({ 50, 57 });   // D and A: no 3rd, no 7th
    CHECK (! VoicingAnalyzer().analyse (thin, dm7).matchesChord);
    CHECK (! VoicingAnalyzer (strictly).analyse (thin, dm7).matchesChord);
}

TEST ("a strict reading never suggests a voicing it would reject")
{
    /*  The "hands you a voicing and then marks it wrong" guard, for the
        setting that makes it reachable. The generator's base rootless shape is
        3-7-9 and a `Dm7` does not name the 9th, so reading strictly while
        offering those would be the app contradicting itself on the same
        screen. Every example a strict analysis offers is run back through a
        strict analysis.

        It is the drill's invariant, asked of chord practice - and it failed
        before the examples were filtered, which is how it proved itself.
    */
    VoicingAnalyzer::Options strictly;
    strictly.allowUnnamedTensions = false;

    const char* symbols[] = { "Dm7", "G7", "Cmaj7", "C6", "Gm11", "G7alt", "Cm7b5" };
    auto offered = 0;

    for (const auto* symbol : symbols)
    {
        const auto chord = chordFrom (symbol);

        for (auto shape : { VoicingType::rootlessLeftHand, VoicingType::rootPosition,
                            VoicingType::twoHandedRootless })
        {
            auto options = strictly;
            options.practiseType = shape;

            //  One note, so the reading is poor enough to offer examples.
            const auto analysis = VoicingAnalyzer (options).analyse (
                                      Voicing::fromNotes ({ 60 }), chord);

            for (const auto& example : analysis.examples)
            {
                ++offered;
                CHECK (VoicingAnalyzer (options).analyse (example, chord).matchesChord);
            }
        }
    }

    //  And it was not vacuous.
    CHECK (offered > 0);
}

//==============================================================================
TEST ("the 3rd under the 11th is remarked on, and how near they are decides how strongly")
{
    /*  The textbook avoid note, which this analyser could not see.
        `ScaleSuggester`'s rule exempts any pitch class the chord *contains*,
        and on a `C11` both the E and the F are chord tones - so the most famous
        clash in jazz harmony was invisible. That exemption is right in general
        and stays; this is a voicing finding, and it belongs beside the other
        one about notes that clash when held.

        **The distances are a closed set.** The 11th is a semitone above the
        3rd, so a voicing can only put them 1, 11, 13, 23, ... apart - and only
        two of those are the clash. A major 7th is the 11th sitting *below* the
        3rd, which is an ordinary interval, and two octaves is daylight.
    */
    const auto c11 = chordFrom ("C11");

    const auto said = [&c11] (std::vector<int> notes)
    {
        std::string out;

        /*  Matched on the clash finding's own opening and not on "the 11th",
            which the missing-3rd exemption also says - that made the
            only-one-sounds case below read the wrong finding and pass for the
            wrong reason until it failed. */
        for (const auto& finding : VoicingAnalyzer().analyse (Voicing::fromNotes (std::move (notes)),
                                                              c11).findings)
            if (finding.message.find ("is the 3rd and") != std::string::npos)
                out = finding.message;

        return out;
    };

    //  Adjacent in one octave, and a minor 9th apart: both clash.
    CHECK (said ({ 60, 64, 65, 70 }).find ("a semitone apart, which clashes") != std::string::npos);
    CHECK (said ({ 52, 65, 70, 74 }).find ("a minor 9th apart, which clashes") != std::string::npos);

    //  Two octaves of daylight is not a mistake and must not read like one.
    const auto far = said ({ 52, 70, 74, 77 });

    CHECK (! far.empty());
    CHECK (far.find ("clashes") == std::string::npos);

    //  It costs 8 when it clashes and nothing when it does not, which is the
    //  same weight the other playable-but-better-options findings carry.
    const auto scoreOf = [&c11] (std::vector<int> notes)
    {
        return VoicingAnalyzer().analyse (Voicing::fromNotes (std::move (notes)), c11).score;
    };

    CHECK (scoreOf ({ 52, 65, 70, 74 }) < scoreOf ({ 52, 70, 74, 77 }));

    //  And it says nothing at all when only one of the two sounds.
    CHECK (said ({ 48, 55, 58, 62, 65 }).empty());   // the 11th, no 3rd
    CHECK (said ({ 48, 55, 58, 62, 64 }).empty());   // the 3rd, no 11th
}

TEST ("a dominant 11th voiced without its 3rd reads as the chord")
{
    /*  The other half of the same statement, and the analyser had to be told
        too: with the 11th standing in, a missing 3rd is how the chord is voiced
        rather than a missing guide tone. Without this the voicing a player
        actually uses could never read as the chord, and the analyser
        contradicted the drill beside it.

        The voicing is the maj7 a whole step below the root over the root and
        5th - `Bb maj7` on `C` and `G` - which against C is root, 5, b7, 9, 11,
        13. A `suggestion`, so `matchesChord` stands: these notes do say C11.
    */
    const auto c11 = chordFrom ("C11");
    const auto played = VoicingAnalyzer().analyse (
                            Voicing::fromNotes ({ 48, 55, 58, 62, 65, 69 }), c11);

    CHECK (played.matchesChord);
    CHECK (mentions (played, "stands in for it"));

    //  Gated on the 11th having sounded. With no 11th nothing stood in for
    //  anything and the 3rd is plainly missing.
    const auto noEleventh = VoicingAnalyzer().analyse (
                                Voicing::fromNotes ({ 48, 55, 58, 62 }), c11);

    CHECK (! noEleventh.matchesChord);
    CHECK (mentions (noEleventh, "Missing the 3"));

    /*  And a minor 11th does not move. Its 3rd is a whole tone from its 11th,
        which is mild - so that is taste, it lives behind the player's own
        looseness setting, and this reading reaches `LineAnalyzer::chordSoFar`
        where taste has no business. */
    const auto fm11 = VoicingAnalyzer().analyse (
                          Voicing::fromNotes ({ 53, 60, 67, 70, 75 }), chordFrom ("Fm11"));

    CHECK (! fm11.matchesChord);
    CHECK (mentions (fm11, "Missing the b3"));
}

TEST ("the voicing search offers dominant-11 shapes without the 3rd")
{
    /*  The third place the same rule had to go. `guideTonesPresent` is a search
        *fact*, so while it demanded the 3rd every searched voicing of a `C11`
        contained both it and the 11th - and the app would have offered a
        voicing and said in the same breath that it clashes.

        Only dominant 11ths widen: an `Fm11` keeps its 3rd required, which is
        what leaves the funnel measurements in `docs/DRILLS.md` where they are.
    */
    VoicingSearch search;
    search.most = 40;

    const auto c11 = chordFrom ("C11");
    const auto eleventh = toPitchClass (c11.root() + 5);
    const auto third = toPitchClass (c11.root() + 4);

    auto withoutTheThird = 0;

    for (const auto& voicing : voicingsWithin (c11, search))
        if (voicing.containsPitchClass (eleventh) && ! voicing.containsPitchClass (third))
            ++withoutTheThird;

    CHECK (withoutTheThird > 0);

    //  And the minor case is untouched: every shape still carries its b3.
    const auto fm11 = chordFrom ("Fm11");

    for (const auto& voicing : voicingsWithin (fm11, search))
        CHECK (voicing.containsPitchClass (toPitchClass (fm11.root() + 3)));
}

#pragma once

#include "jazz/core/ChordSymbol.h"
#include "jazz/core/ScaleSuggester.h"
#include "jazz/core/Voicing.h"

#include <optional>
#include <string>
#include <vector>

namespace jazz::core
{

enum class FindingSeverity
{
    good,       ///< worth confirming back to the player
    suggestion, ///< playable, but there is a better option
    problem     ///< the voicing does not say what the chord symbol says
};

struct VoicingFinding
{
    FindingSeverity severity {};
    std::string message;
    std::vector<int> midiNotes;  ///< the notes the finding refers to, if any
};

struct VoicingAnalysis
{
    bool matchesChord {};              ///< no missing guide tones, nothing outside
    bool matchesStyle { true };        ///< the shape the player was practising
    int score {};                      ///< 0-100, for progress tracking
    VoicingType type { VoicingType::unknown };
    std::optional<VoicingType> expectedType;  ///< the shape being practised, if any
    std::string summary;               ///< one line for the feedback panel header
    std::vector<VoicingFinding> findings;
    std::vector<std::string> suggestions;
    std::vector<ChordTone> missingTones;
    std::vector<int> outsideNotes;     ///< MIDI notes outside chord and scale
    std::vector<Voicing> examples;     ///< idiomatic alternatives to try
};

/** Compares a played voicing against the chord symbol the chart expects.

    The analyser is deliberately voicing-type aware: a rootless left-hand voicing
    is not penalised for omitting the root, and a two-handed voicing is judged on
    its guide tones rather than on completeness.
*/
class VoicingAnalyzer
{
public:
    struct Options
    {
        /** Demand the root even in voicing types that normally omit it. */
        bool requireRoot { false };

        /** The note below which a minor 3rd turns muddy (F3 by convention).
            Wider intervals are allowed lower, narrower ones only higher.
        */
        int lowIntervalLimit { 53 };

        /** Include example voicings when the played one can be improved. */
        bool includeExamples { true };

        /** Let a tension the symbol does not name count as good colour.

            A chart's C7 very often means a C13, and reading it that way was
            the only reading there was - so somebody practising the chord in
            front of them was never told when they had played a different one.
            Both readings are useful, they are not the same question, and the
            player is the one who knows which they are asking.

            One direction only, as in a drill: turning it off never lets a
            voicing with *less* in it pass. A note outside the chord's scale is
            a problem in either setting, and a missing guide tone is missing in
            either.

            **On by default, and the default is not the page's.** Chord
            practice ships the checkbox unticked, so a player reading a chart
            gets the strict reading - that is what was asked for. But the
            default *here* has to stay permissive, for two measured reasons:

            - `idiomaticVoicings`' own rootless shape for a Dm7 is 3-7-9, and
              the 9th is a tension `Dm7` does not name. A strict default makes
              the app's own suggestions fail its own analysis, which is the
              "hands you a voicing and then marks it wrong" failure the
              invariant in `VoicingAnalyzerTests` exists to prevent.
            - `LineAnalyzer::chordSoFar` reads a block chord inside a solo
              through this class. A strict default would quietly change solo
              practice too, and this was scoped to chord practice.

            So the strictness is the caller's to ask for, and `analyseVoicing`
            on the wire is where the player's choice arrives.
        */
        bool allowUnnamedTensions { true };

        /** How far the player's hand stretches, in semitones.

            A 9th by default, which is what every judgment here assumed before
            anybody could say otherwise. A tenth is 16.

            It is what tells one hand from two, and that is a fact about the
            player rather than about the voicing: four notes spanning fifteen
            semitones are a comfortable left hand for one pianist and a
            two-handed voicing for another, so "that is two hands" was being
            said on behalf of a hand nobody had measured.
        */
        int reachSemitones { oneHandByDefault };

        /** The shape the player is working on.

            Set this and the analyser judges the voicing as an exercise as well
            as a chord: a rootless voicing played where root-position ones are
            being practised is reported, even though the notes spell the chord
            perfectly well. Unset, any shape is accepted - which is the right
            default for reading a chart rather than drilling a shape.
        */
        std::optional<VoicingType> practiseType;
    };

    VoicingAnalyzer() = default;
    explicit VoicingAnalyzer (Options optionsToUse) : options (optionsToUse) {}

    VoicingAnalysis analyse (const Voicing& voicing, const ChordSymbol& chord) const;

    /** Works out how the player laid the voicing out.

        @param reachSemitones  how far the hand stretches. Two of the shape
                 boundaries are "wider than one hand" asked in different
                 contexts, so both move with it: a voicing that is a rootless
                 left hand for a tenth is two hands for a ninth, and that is
                 the right answer in each case rather than a disagreement.

        Defaulted so that the four callers that have no player in mind - the
        line analyser reading a chord inside a solo, and the tests - carry on
        reading exactly as they did.
    */
    static VoicingType classify (const Voicing& voicing, const ChordSymbol& chord,
                                 int reachSemitones = oneHandByDefault);

    /** True for the shapes that put the root underneath the chord. */
    static bool expectsRoot (VoicingType type);

private:
    Options options;
    ScaleSuggester suggester { ScaleSuggester::with (false, 1) };
};

} // namespace jazz::core

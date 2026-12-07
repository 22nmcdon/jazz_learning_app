#include "jazz/core/Drill.h"

#include <algorithm>
#include <utility>

namespace jazz::core
{

namespace
{
    /*  What the drill requires, what it accepts as colour, and what the
        alteration rule is - all read off the **symbol**.

        **Not read off `idiomaticVoicings`' slot patterns**, and that distinction
        is what this rule was got wrong on. The generator builds 3-7-9 and
        7-3-13 and has no slot for an 11th at all, so holding a player to the
        generator's slots rejects `Bb-F-C` over Gm11 - 3-7-11, awkward and
        real. Keeping the question on the symbol also means the generator's
        blind spots limit only what the app can *suggest*, never what it
        accepts.
    */
    struct WhatIsAskedFor
    {
        std::vector<ChordTone> required;     ///< all of these must sound
        std::vector<ChordTone> tensions;     ///< at least one, when non-empty
        std::vector<ChordTone> alterations;  ///< at least one, when non-empty
    };

    /*  **Whether the 11th that is standing in for the 3rd actually sounded.**

        The condition that turns `eleventhStandsInForTheThird()` from a fact
        about the symbol into a fact about what was played, and the drill needs
        both. Without it, excusing the 3rd on a `C11` lets a plain C9 through -
        `Bb D G`, 7-9-5 - because the 3rd is excused, the b7 is there and the
        tension check below is satisfied by the 9th, so nothing notices that the
        chord's own 11th was never played. The rule is "the 11 takes the 3rd's
        place": no 11, no excuse.
    */
    bool eleventhSounded (const ChordSymbol& chord, const Voicing& played)
    {
        return played.containsPitchClass (toPitchClass (chord.root() + 5));
    }

    WhatIsAskedFor askedFor (const DrillTask& task, const Voicing& played)
    {
        WhatIsAskedFor asked;

        /*  The 3rd is a guide tone and normally required. Two stated cases let
            it go, and they are split on the **third's quality** rather than on
            the looseness setting, because the two intervals are not the same
            problem:

            - **A major 3rd under a natural 11th is a minor 9th**, which is the
              harshest clash in the vocabulary. `C11` is played as `C9sus4` by
              almost everybody - the voicing a player reaches for is the maj7 a
              whole step below the root - so the 3rd is **not required in either
              setting**. Demanding it meant a strict drill insisting on the one
              voicing nobody plays, which this file's own comment said while the
              code did the opposite.
            - **A minor 3rd under a natural 11th is a whole tone**, which is
              mild. Dropping it is a matter of taste, so it stays behind the
              player's looseness setting: an `Fm11` without its 3rd is met in
              loose and rejected with the reason in strict.

            Both need the 11th to have actually sounded. See `eleventhSounded`.

            Note what this never does: a Gm7 on a Gm11 drill still fails in
            either setting, because dropping every tension the symbol names is
            the symbol's content going missing rather than a convention. */
        /*  And a third case, which is research rather than reasoning.

            **A half-diminished chord is the one quality outside sus chords and
            the dominant 11th for which a documented practice puts the 11th
            where the 3rd would be.** `Dm7b5` as `D G Ab C` - root, 11, b5, b7 -
            is Earl MacDonald's "Bill Evans style" left-hand voicing, and Julian
            Bradley teaches the same shape as his favourite one-handed
            half-diminished voicing, describing it as moving the b3 up a whole
            step to the 4th. The symbol names no 11th, so this is not the clause
            above: the 11th arrives as an extra note and the b3 goes.

            **Loose only, and that is the research's own verdict rather than a
            compromise.** Berklee's basic chord sound for a m7b5 is b3 + b5 +
            b7, so a strict reading demands all three; what the documented
            voicing earns is "a real variant when the root is sounding", which
            is precisely what the looseness switch means here. See
            `docs/research/OMISSION.md`, which grades the evidence.

            Note that "the root is sounding" is answered by the **shape** and
            not by this clause. A rootless task does not require the root
            because the bass has it, which is the assumption `expectsRoot`
            encodes everywhere else; a shell or root-position task requires it
            in the hand. Either way the voicing without a root behind it is
            rejected for want of one, which is the same answer the research
            gives: with no D sounding, `G Ab C` spells Abmaj7 and not Dm7b5.  */
        const auto documentedForQuality = task.chord.namesANaturalEleventh()
                                       || task.chord.quality() == ChordQuality::halfDiminished;

        const auto standsIn = task.chord.eleventhStandsInForTheThird()
                           || (task.allowExtraExtensions && documentedForQuality);

        const auto thirdMayGo = standsIn && eleventhSounded (task.chord, played);

        /*  The guide tones are the chord - the 3rd and 7th, or the 6th where
            that is what the symbol puts in the seventh's place. `guideTones()`
            is the engine's own answer and is not second-guessed here. */
        for (const auto& tone : task.chord.guideTones())
        {
            if (thirdMayGo && tone.role == ChordToneRole::third)
                continue;

            asked.required.push_back (tone);
        }

        for (const auto& tone : task.chord.chordTones())
        {
            if (tone.role == ChordToneRole::root)
            {
                // Exactly when the shape puts a root underneath.
                if (VoicingAnalyzer::expectsRoot (task.shape))
                    asked.required.push_back (tone);

                continue;
            }

            //  An altered fifth is the symbol's point; a natural one is filler,
            //  which is the judgment the builder itself makes when it uses the
            //  5th to fill a slot that collapsed.
            if (tone.role == ChordToneRole::fifth)
            {
                if (tone.essential)
                    asked.required.push_back (tone);

                continue;
            }

            if (tone.role != ChordToneRole::extension)
                continue;   // a guide tone, required above

            asked.tensions.push_back (tone);

            if (tone.essential)
                asked.alterations.push_back (tone);
        }

        return asked;
    }

    bool sounded (const ChordSymbol& chord, const Voicing& played, const ChordTone& tone)
    {
        return played.containsPitchClass (toPitchClass (chord.root() + tone.semitones));
    }

    /*  The tone half of the verdict, with no words attached.

        Factored out because the example filter needs the same answer, and two
        copies of this rule is the likeliest way for the app to end up
        suggesting a voicing that fails its own drill - which is exactly what
        the invariant test caught when the examples went unfiltered.
    */
    struct ToneVerdict
    {
        bool spellsTheChord {};
        std::vector<std::string> missing;
        std::vector<std::string> extra;
    };

    ToneVerdict tonesOf (const DrillTask& task, const Voicing& played)
    {
        ToneVerdict verdict;

        if (played.isEmpty())
            return verdict;

        const auto wants = askedFor (task, played);

        for (const auto& tone : wants.required)
            if (! sounded (task.chord, played, tone))
                verdict.missing.push_back (tone.label);

        const auto anyOf = [&] (const std::vector<ChordTone>& of)
        {
            for (const auto& tone : of)
                if (sounded (task.chord, played, tone))
                    return true;

            return of.empty();
        };

        /*  A tension, and an alteration where the symbol has one. Named as what
            is missing rather than as a rule number: "Gm11 wants the 9 or the
            11" is something a player can act on. */
        if (! anyOf (wants.tensions))
        {
            for (const auto& tone : wants.tensions)
                verdict.missing.push_back (tone.label);
        }
        else if (! anyOf (wants.alterations))
        {
            for (const auto& tone : wants.alterations)
                verdict.missing.push_back (tone.label);
        }

        //  Tensions the symbol does not name. Its own check, because the
        //  analyser's `outsideNotes` only catches notes outside the chord *and*
        //  its scale: a 13th over a Gm7 is in D dorian, so the analyser calls it
        //  good colour and a strict drill has to see it anyway.
        for (const auto pitchClass : played.pitchClasses())
            if (! task.chord.containsPitchClass (pitchClass))
                verdict.extra.push_back (intervalLabel (ascendingInterval (task.chord.root(), pitchClass),
                                                        task.chord.hasMinorThird()));

        verdict.spellsTheChord = verdict.missing.empty()
                              && (task.allowExtraExtensions || verdict.extra.empty());

        return verdict;
    }

    /** The whole verdict, wordlessly - what the example filter asks. */
    bool meets (const DrillTask& task, const Voicing& played)
    {
        return ! played.isEmpty()
            && tonesOf (task, played).spellsTheChord
            && VoicingAnalyzer::classify (played, task.chord, task.reachSemitones) == task.shape;
    }

    /*  Two hands or one, which is a fact about the shape rather than a setting.
        `expectsRoot` already answers a neighbouring question off the same enum;
        this one has to be written out because "which shapes use both hands" is
        not derivable from anything else in the enum. */
    bool usesBothHands (VoicingType shape)
    {
        return shape == VoicingType::twoHandedRootless
            || shape == VoicingType::solo
            || shape == VoicingType::spread;
    }

    /** The search a task's own terms describe, quality bars and all. */
    VoicingSearch searchFor (const DrillTask& task)
    {
        VoicingSearch search;

        search.reachSemitones = task.reachSemitones;
        search.twoHands = usesBothHands (task.shape);
        search.fewestNotes = 3;
        search.mostNotes = search.twoHands ? 7 : 5;

        /*  From where the shape sits upwards. A drill does not mark a player
            for register, so this is only wide enough to settle the question -
            two octaves for one hand, three for two - rather than the whole
            keyboard, which would be a longer sweep for the same answer. */
        search.lowestNote = task.anchorNote;
        search.highestNote = task.anchorNote + (search.twoHands ? 36 : 24);

        return search;
    }

    std::string listOf (const std::vector<std::string>& labels)
    {
        std::string out;

        for (std::size_t i = 0; i < labels.size(); ++i)
        {
            if (i > 0)
                out += i + 1 == labels.size() ? " or the " : ", the ";

            out += labels[i];
        }

        return out;
    }
}

DrillReading readDrill (const DrillTask& task, const Voicing& played)
{
    DrillReading reading;

    if (played.isEmpty())
    {
        reading.summary = "Play " + task.chord.toString() + " as a "
                        + voicingTypeName (task.shape) + ".";
        return reading;
    }

    /*  What the player played, named on its own terms and before anything is
        said about what was wanted. Somebody who meant a Gm9 should be told they
        played a Gm9, not only that an 11th is missing from something else. */
    ChordIdentifier::Options naming;
    naming.maxCandidates = 1;

    const auto names = ChordIdentifier (naming).identify (played);

    if (! names.empty())
        reading.played = names.front().chord.toString();

    /*  And what the asked-for chord makes of it. `practiseType` is what turns
        the analyser from "does this work on a chart" into "is this the shape we
        are drilling", and it is set for every drill because a `DrillTask`
        cannot be built without a shape. */
    VoicingAnalyzer::Options how;
    how.practiseType = task.shape;
    how.includeExamples = true;
    how.reachSemitones = task.reachSemitones;

    const auto analysis = VoicingAnalyzer (how).analyse (played, task.chord);

    reading.score = analysis.score;
    reading.isTheShape = analysis.matchesStyle;
    reading.outside = analysis.outsideNotes;
    reading.examples = analysis.examples;

    for (const auto& finding : analysis.findings)
        reading.said.push_back (finding.message);

    const auto tones = tonesOf (task, played);

    reading.missing = tones.missing;
    reading.extra = tones.extra;

    /*  `outside` is the analyser's stricter complaint - outside the chord *and*
        its scale, rather than merely unnamed - and either bars the chord from
        being spelled. */
    reading.spellsTheChord = tones.spellsTheChord && reading.outside.empty();

    //  The summary says the three things in the order a player wants them: what
    //  they played, whether it was what was asked for, and what is in the way.
    const auto asked = task.chord.toString();

    if (reading.met())
    {
        reading.summary = "That is " + asked + ", as a " + voicingTypeName (task.shape) + ".";

        /*  Met with no 3rd in it: the quartal voicing. Worth naming rather than
            passing silently, because on its own the same notes are a different
            chord - and `ChordIdentifier` has already worked out which, with no
            chart and no context, which is exactly the reading a player would
            get from somebody looking over their shoulder. Saying both is the
            teaching, and saying what would settle it is the useful half. */
        const auto third = task.chord.guideTones();
        const auto missingThird = std::any_of (third.begin(), third.end(),
                                               [&] (const ChordTone& tone)
                                               {
                                                   return tone.role == ChordToneRole::third
                                                       && ! sounded (task.chord, played, tone);
                                               });

        if (missingThird)
        {
            reading.summary += " No 3rd";

            if (! reading.played.empty() && reading.played != asked)
                reading.summary += ", so on its own it reads as " + reading.played;

            /*  **The second half of that sentence forks, because on a dominant
                11th it was backwards.** Adding the 3rd to an `Fm11` settles
                what the chord is - a whole tone under the 11th, mild. Adding it
                to a `C11` is a minor 9th under the 11th and is the one thing
                the voicing is avoiding: it would not settle the chord, it would
                clash. Saying "the 3rd would settle it" there contradicted both
                this file's own rule and the finding the analyser makes. */
            reading.summary += task.chord.eleventhStandsInForTheThird()
                                 ? " - which is how this chord is voiced; the 3rd "
                                   "would clash with the 11th rather than settle it."
                                 : " - a common way to voice it, and the 3rd would settle it.";
        }
    }
    else if (! reading.missing.empty())
    {
        reading.summary = (reading.played.empty() ? "That" : "That is " + reading.played)
                        + " - " + asked + " wants the " + listOf (reading.missing) + ".";
    }
    else if (! reading.extra.empty() && ! task.allowExtraExtensions)
    {
        reading.summary = (reading.played.empty() ? "That" : "That is " + reading.played)
                        + " - the " + listOf (reading.extra) + " is not in " + asked + ".";
    }
    else if (! reading.spellsTheChord)
    {
        reading.summary = "There are notes in that which " + asked + " does not have.";
    }
    else
    {
        reading.summary = "Those notes are " + asked + ", but that is a "
                        + voicingTypeName (analysis.type) + " and this drill is on "
                        + voicingTypeName (task.shape) + "s.";
    }

    /*  **The examples are filtered, and that is not a tidy-up.** They arrive
        from `idiomaticVoicings`, which builds a fixed slot pattern per shape and
        knows nothing about which tensions the symbol names - measured, half of
        what it offers fails a strict drill. Showing those would hand the player
        a voicing and then mark it wrong, which is the one thing this must not
        do, and an invariant test asserts it cannot.

        When nothing survives, that is the honest answer and the shell says so:
        no stock voicing of this chord in this shape satisfies the drill.
        `voicingsWithin` is what will fill that gap, by searching rather than
        looking up. */
    if (reading.met())
    {
        reading.examples.clear();   // nothing to suggest to somebody who just played it
    }
    else
    {
        std::vector<Voicing> usable;

        for (const auto& example : reading.examples)
            if (meets (task, example))
                usable.push_back (example);

        reading.examples = std::move (usable);
    }

    return reading;
}

bool canBePlayed (const DrillTask& task)
{
    auto search = searchFor (task);

    /*  **The quality bars come down for this question and only this one.**
        "Nothing pretty fits" and "nothing fits" are different answers, and
        only the second should hide an exercise. What stays on is everything
        the sweep treats as a fact - every note belongs to the chord, the guide
        tones sound, it fits the hands, nothing muddy low down. */
    search.avoidDoublings = false;
    search.avoidWideGaps = false;
    search.guideToneAtTheBottom = false;

    return anyVoicingWithin (task.chord, search,
                             [&] (const Voicing& voicing) { return meets (task, voicing); });
}

std::vector<DrillHint> drillExamples (const DrillTask& task, int most,
                                      const std::vector<int>& previousNotes)
{
    std::vector<DrillHint> hints;

    /*  The named ones first, heaviest first, and only the ones that meet this
        task - a catalogued voicing is a better answer than anything the cost
        function can rank to the top, and it is not exempt from the rule. */
    auto named = namedVoicingsFor (task.chord);

    std::stable_sort (named.begin(), named.end(),
                      [] (const NamedVoicingMatch& a, const NamedVoicingMatch& b)
                      { return a.named->weight > b.named->weight; });

    for (auto& match : named)
    {
        if (static_cast<int> (hints.size()) >= most)
            return hints;

        if (meets (task, match.voicing))
            hints.push_back ({ std::move (match.voicing), match.named });
    }

    auto search = searchFor (task);
    search.most = most;
    search.previousNotes = previousNotes;

    const auto alreadyThere = [&hints] (const Voicing& voicing)
    {
        for (const auto& hint : hints)
            if (hint.voicing.midiNotes == voicing.midiNotes)
                return true;

        return false;
    };

    for (auto& voicing : voicingsWithin (task.chord, search,
                                         [&] (const Voicing& v) { return meets (task, v); }))
    {
        if (static_cast<int> (hints.size()) >= most)
            break;

        //  A searched voicing that happens to be a catalogued one is already
        //  here, with its name on it.
        if (! alreadyThere (voicing))
            hints.push_back ({ std::move (voicing), nullptr });
    }

    return hints;
}

namespace
{
    /*  Round the keys the way a player practises them - down in fourths, which
        is the cycle every ii-V-I exercise walks. Written out rather than
        computed from a step so the order is the one on the page.  */
    const std::vector<int>& inFourths()
    {
        static const std::vector<int> roots { 0, 5, 10, 3, 8, 1, 6, 11, 4, 9, 2, 7 };
        return roots;
    }

    DrillTask taskOf (const std::string& symbol, VoicingType shape, int semitones = 0,
                      int anchorNote = 0)
    {
        DrillTask task;
        const auto chord = ChordSymbol::parse (symbol);

        /*  The catalogue is written in this file, so a symbol that will not
            parse is a typo here rather than anything a caller did. It comes out
            as a drill on the chord it did parse as, which is nothing - caught
            by the test that every task in every set carries a chord.  */
        if (chord.has_value())
            task.chord = semitones == 0 ? *chord : chord->transposed (semitones);

        task.shape = shape;

        //  A shape sits where it belongs unless a set says otherwise: a solo
        //  voicing starts an octave and a half below a rootless one.
        task.anchorNote = anchorNote > 0 ? anchorNote : naturalAnchorFor (shape);

        return task;
    }
}

const std::vector<DrillSet>& drillSets()
{
    static const std::vector<DrillSet> catalogue = []
    {
        std::vector<DrillSet> built;

        {
            /*  The first thing anybody learns, and the reason `rootless` is the
                default shape: a ii-V-I in the left hand with the root left to
                the bass. Four keys rather than twelve - a set you finish is
                worth more than one you abandon, and the key cycle is the same
                either way.  */
            DrillSet set;
            set.key = "rootless-ii-v-i";
            set.name = "Rootless ii-V-I";
            set.summary = "The left hand's ii-V-I, round four keys. No root - that is the "
                          "bass player's note.";
            set.progressionLength = 3;

            for (auto i = 0; i < 4; ++i)
            {
                const auto step = inFourths()[static_cast<std::size_t> (i)];
                set.tasks.push_back (taskOf ("Dm7", VoicingType::rootlessLeftHand, step));
                set.tasks.push_back (taskOf ("G7", VoicingType::rootlessLeftHand, step));
                set.tasks.push_back (taskOf ("Cmaj7", VoicingType::rootlessLeftHand, step));
            }

            built.push_back (set);
        }

        {
            /*  Minor elevenths, which is where the difference between this and
                `VoicingAnalyzer` alone shows: an 11th is not essential to the
                chord's identity, so only a drill asks for it.  */
            DrillSet set;
            set.key = "rootless-11ths";
            set.name = "Minor 11ths";
            set.summary = "A minor 11th in the left hand, round four keys. The 11th is the "
                          "whole point of the symbol, so it has to be there.";

            for (auto i = 0; i < 4; ++i)
                set.tasks.push_back (taskOf ("Gm11", VoicingType::rootlessLeftHand,
                                             inFourths()[static_cast<std::size_t> (i)]));

            built.push_back (set);
        }

        {
            /*  Two hands, where an altered dominant's alterations actually
                sound. Rich rather than plain is `idiomaticVoicings`' business;
                what this set states is the shape and the symbols.  */
            DrillSet set;
            set.key = "two-handed-altered";
            set.name = "Altered dominants, two hands";
            set.summary = "Guide tones under colour, across both hands - the shape an "
                          "altered dominant needs to be heard in.";

            for (const auto* symbol : { "G7alt", "G7#9", "G7b13", "G13#11" })
                for (auto i = 0; i < 2; ++i)
                    set.tasks.push_back (taskOf (symbol, VoicingType::twoHandedRootless,
                                                 inFourths()[static_cast<std::size_t> (i)]));

            built.push_back (set);
        }

        {
            /*  The turnaround every standard ends on, and the first progression
                a player needs under the hands rather than in the head.  */
            DrillSet set;
            set.key = "turnaround-i-vi-ii-v";
            set.name = "I-vi-ii-V turnaround";
            set.summary = "The last two bars of almost every standard, round four keys. "
                          "Four chords, one progression at a time.";
            set.progressionLength = 4;

            for (auto i = 0; i < 4; ++i)
            {
                const auto step = inFourths()[static_cast<std::size_t> (i)];
                set.tasks.push_back (taskOf ("Cmaj7", VoicingType::rootlessLeftHand, step));
                set.tasks.push_back (taskOf ("Am7", VoicingType::rootlessLeftHand, step));
                set.tasks.push_back (taskOf ("Dm7", VoicingType::rootlessLeftHand, step));
                set.tasks.push_back (taskOf ("G7", VoicingType::rootlessLeftHand, step));
            }

            built.push_back (set);
        }

        {
            /*  The minor ii-V-i, which is a different set of shapes rather than
                the major one moved: the ii is half-diminished and the V is
                altered, and neither is reachable by transposing a major ii-V.  */
            DrillSet set;
            set.key = "minor-ii-v-i";
            set.name = "Minor ii-V-i";
            set.summary = "Half-diminished, altered, minor 9th - round four keys. Not the "
                          "major ii-V-I moved: different shapes.";
            set.progressionLength = 3;

            for (auto i = 0; i < 4; ++i)
            {
                const auto step = inFourths()[static_cast<std::size_t> (i)];
                set.tasks.push_back (taskOf ("Dm7b5", VoicingType::rootlessLeftHand, step));
                set.tasks.push_back (taskOf ("G7alt", VoicingType::rootlessLeftHand, step));
                set.tasks.push_back (taskOf ("Cm9", VoicingType::rootlessLeftHand, step));
            }

            built.push_back (set);
        }

        {
            /*  The backdoor cadence, which is the same device `Transitions.cpp`
                offers as an insert - practised here as a progression rather
                than recognised there as a way across a gap.  */
            DrillSet set;
            set.key = "backdoor-cadence";
            set.name = "The backdoor cadence";
            set.summary = "iv-bVII-I, the way into the tonic that is not a ii-V. Round four "
                          "keys, left hand.";
            set.progressionLength = 3;

            for (auto i = 0; i < 4; ++i)
            {
                const auto step = inFourths()[static_cast<std::size_t> (i)];
                set.tasks.push_back (taskOf ("Fm7", VoicingType::rootlessLeftHand, step));
                set.tasks.push_back (taskOf ("Bb7", VoicingType::rootlessLeftHand, step));
                set.tasks.push_back (taskOf ("Cmaj7", VoicingType::rootlessLeftHand, step));
            }

            built.push_back (set);
        }

        {
            /*  **The chord whose 3rd nobody plays.** A dominant 11th's major
                3rd sits a minor 9th under its natural 11th, so the voicing a
                player reaches for is the major 7th a whole step below the root
                over the root and the 5th - `Db maj7` on `Eb` and `Bb` for an
                `Eb11`, which against Eb is root, 5, b7, 9, 11, 13.

                A **solo** shape, which is what that voicing classifies as:
                the root underneath, a pair in the left hand, a leap, the colour
                above. The set is last in the catalogue so that the rootless
                ii-V-I stays the one a page opens on.  */
            DrillSet set;
            set.key = "dominant-elevenths";
            set.name = "Dominant 11ths";
            set.summary = "The chord nobody plays the 3rd of - a minor 9th under the 11th. "
                          "Two hands, the root underneath.";

            for (auto i = 0; i < 4; ++i)
                set.tasks.push_back (taskOf ("C11", VoicingType::solo,
                                             inFourths()[static_cast<std::size_t> (i)], 48));

            built.push_back (set);
        }

        return built;
    }();

    return catalogue;
}

const DrillSet& drillSetFor (std::string_view key)
{
    const auto& catalogue = drillSets();

    for (const auto& set : catalogue)
        if (set.key == key)
            return set;

    return catalogue.front();
}

int DrillSet::progressionSize() const
{
    if (progressionLength < 1 || tasks.empty())
        return 1;

    return std::min (progressionLength, static_cast<int> (tasks.size()));
}

std::vector<DrillTask> tasksWithin (const DrillSet& set, int reachSemitones)
{
    std::vector<DrillTask> playable;

    /*  A progression is kept whole or dropped whole. Filtering task by task
        reads as the obvious thing and is wrong the moment `progressionLength`
        is above 1: one chord of a ii-V-I that this hand cannot reach would
        leave a two-chord progression behind and shift every group after it, so
        a page would show "2 of 3" against the wrong chord and nothing would
        look broken. A player who cannot reach the V cannot practise the
        ii-V-I, and saying so is the honest answer.
    */
    const auto group = static_cast<std::size_t> (set.progressionSize());

    for (std::size_t start = 0; start < set.tasks.size(); start += group)
    {
        const auto end = std::min (start + group, set.tasks.size());

        std::vector<DrillTask> progression;

        for (auto i = start; i < end; ++i)
        {
            auto task = set.tasks[i];
            task.reachSemitones = reachSemitones;

            if (! canBePlayed (task))
            {
                progression.clear();
                break;
            }

            progression.push_back (std::move (task));
        }

        for (auto& task : progression)
            playable.push_back (std::move (task));
    }

    return playable;
}

} // namespace jazz::core

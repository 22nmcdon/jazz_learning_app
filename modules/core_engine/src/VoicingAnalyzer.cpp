#include "jazz/core/VoicingAnalyzer.h"

#include <algorithm>

namespace jazz::core
{

namespace
{
    bool isRootless (VoicingType type)
    {
        return type == VoicingType::rootlessLeftHand || type == VoicingType::twoHandedRootless;
    }

    /** "shell voicing" -> "shell voicings" */
    std::string plural (VoicingType type)
    {
        return voicingTypeName (type) + "s";
    }

    std::string noteList (const std::vector<int>& midiNotes)
    {
        std::string result;

        for (std::size_t i = 0; i < midiNotes.size(); ++i)
        {
            if (i > 0)
                result += ", ";

            result += midiNoteName (midiNotes[i]);
        }

        return result;
    }
}

bool VoicingAnalyzer::expectsRoot (VoicingType type)
{
    return type == VoicingType::shell || type == VoicingType::rootPosition
           || type == VoicingType::spread || type == VoicingType::solo;
}

VoicingType VoicingAnalyzer::classify (const Voicing& voicing, const ChordSymbol& chord,
                                       int reachSemitones)
{
    /*  Two boundaries here are the same question - is this wider than one hand?
        - asked in two places, so both move with the player's reach.

        `widerThanAHand` was 14 and `widerStill` 19. The five semitones between
        them are **inherited rather than derived**: a rooted voicing naturally
        spans further than a rootless one, because the root sits under the chord
        instead of in it, so the point at which it stops being root position and
        starts being spread was always further out. That gap is kept as it was
        and shifts with the reach; nothing here claims to have re-measured it.

        What *has* been measured is its **limit**, at the solo gate below. The
        allowance is one note's worth of slack - the root, sitting under a hand
        holding three - so it stops applying at a fifth note. The argument
        there says why, and what the sweep found.
    */
    const auto widerThanAHand = reachSemitones;
    const auto widerStill = reachSemitones + 5;

    if (voicing.isEmpty())
        return VoicingType::unknown;

    if (voicing.size() == 1)
        return VoicingType::singleNote;

    const auto rootPresent = voicing.containsPitchClass (chord.root());
    const auto bassPitchClass = toPitchClass (voicing.lowestNote());
    const auto bassIsRoot = bassPitchClass == toPitchClass (chord.bass().value_or (chord.root()));

    if (! rootPresent)
    {
        // Two hands show up as a gap wider than a hand can span, or as a
        // voicing too wide for one hand - not merely as crossing middle C.
        auto widestGap = 0;

        for (std::size_t i = 1; i < voicing.midiNotes.size(); ++i)
            widestGap = std::max (widestGap, voicing.midiNotes[i] - voicing.midiNotes[i - 1]);

        if (voicing.size() >= 4 && (widestGap >= 7 || voicing.spanInSemitones() > widerThanAHand))
            return VoicingType::twoHandedRootless;

        return VoicingType::rootlessLeftHand;
    }

    if (voicing.size() == 3 && bassIsRoot)
    {
        // Root plus two notes that are both guide tones is the classic shell.
        const auto guides = chord.guideTones();
        const auto isGuide = [&] (int note)
        {
            return std::any_of (guides.begin(), guides.end(), [&] (const ChordTone& tone)
                                { return toPitchClass (chord.root() + tone.semitones) == toPitchClass (note); });
        };

        if (isGuide (voicing.midiNotes[1]) && isGuide (voicing.midiNotes[2]))
            return VoicingType::shell;
    }

    // A solo voicing is the one shape that holds its own root: a left-hand pair
    // low down - the root with its fifth, seventh or octave - then a leap, then
    // the colour in the right hand. The leap is what tells it from a voicing
    // that merely happens to be wide.
    /*  **The five-semitone allowance is about one root sitting under the
        chord, so it does not stretch to a fifth and sixth note.** A rooted
        voicing is allowed to span `reach + 5` before it stops being one hand
        because the root sits *below* the hand rather than in it - one note's
        worth of slack. Nothing about that argument extends to a six-note
        voicing: nobody plays six notes across 21 semitones with one hand at
        any declared reach.

        Measured, the case the handoff named: `Eb11` as `Eb Bb Db F Ab C` spans
        21, so with the allowance alone it read as a solo voicing for a hand
        that declared a ninth and as **root position** for one that declared a
        tenth - the same six notes, the bigger hand, the more compact verdict.
        `DrillTests` pins the reach in that row rather than inheriting the
        default for exactly this reason.

        So the gate opens on either count, and the second is about note count
        rather than a bigger number - which is the whole point, since a bigger
        number moves every other verdict with it. Swept over the generated
        table at nine declared reaches this regresses nothing and improves two:
        identical at 10, 12, 14, 15, 16, 17 and 18,
        and at 20 and 24 it removes 4 and 72 voicings that were offered as solo
        and read back as root position. It also retires the one task in
        `drillSets()` - `Bb11` as a solo voicing - that `canBePlayed` called
        impossible above a declared 20, for the same reason. */
    const auto beyondOneHand = voicing.spanInSemitones() > widerStill
                            || (voicing.size() >= 5 && voicing.spanInSemitones() > widerThanAHand);

    if (bassIsRoot && voicing.size() >= 4 && beyondOneHand)
    {
        const auto leftHand = voicing.midiNotes[1] - voicing.midiNotes[0];
        const auto toTheRightHand = voicing.midiNotes[2] - voicing.midiNotes[1];

        if (leftHand >= 5 && leftHand <= semitonesPerOctave && toTheRightHand >= 3)
            return VoicingType::solo;
    }

    if (voicing.spanInSemitones() > widerStill)
        return VoicingType::spread;

    return bassIsRoot ? VoicingType::rootPosition : VoicingType::spread;
}

VoicingAnalysis VoicingAnalyzer::analyse (const Voicing& voicing, const ChordSymbol& chord) const
{
    VoicingAnalysis analysis;
    analysis.type = classify (voicing, chord, options.reachSemitones);

    if (voicing.isEmpty())
    {
        analysis.summary = "Nothing played yet.";
        return analysis;
    }

    const auto rootless = isRootless (analysis.type);
    const auto practising = options.practiseType.has_value();
    const auto rootIsPresent = voicing.containsPitchClass (chord.root());
    const auto primaryScale = suggester.primarySuggestionFor (chord);
    const auto scaleMask = primaryScale.scale.definition != nullptr ? primaryScale.scale.pitchClassMask() : 0;
    const auto avoidNotes = primaryScale.avoidNotes;

    auto score = 100;
    auto missingGuideTone = false;
    auto hasOutsideNote = false;
    auto hasClash = false;
    auto hasUnnamedTension = false;

    // --- tones the symbol asks for that are not in the voicing ---------------
    for (const auto& tone : chord.essentialTones())
    {
        const auto pitchClass = toPitchClass (chord.root() + tone.semitones);

        if (voicing.containsPitchClass (pitchClass))
            continue;

        // While a shape is being practised, the style check below owns what is
        // said about the root - saying it twice helps nobody.
        if (tone.role == ChordToneRole::root && practising)
            continue;

        if (tone.role == ChordToneRole::root && rootless && ! options.requireRoot)
        {
            analysis.findings.push_back ({ FindingSeverity::good,
                                           "No root - correct for a " + voicingTypeName (analysis.type)
                                               + "; the bass covers it.",
                                           {} });
            continue;
        }

        analysis.missingTones.push_back (tone);

        /*  **A dominant 11th's missing 3rd is the point, not a fault.**

            A major 3rd under a natural 11th is a minor 9th, so `C11` is voiced
            without it - the shape a player reaches for is the major 7th a whole
            step below the root. Calling that a missing guide tone meant the
            analyser contradicting the drill beside it, which stopped asking for
            the 3rd for exactly this reason, and meant no voicing of the chord
            as it is actually played could ever read as the chord.

            Gated on the 11th having **sounded**, like the drill's half: with no
            11th in the voicing nothing has stood in for anything, and the 3rd
            is plainly missing. Gated on the *major* third, so a minor 11th does
            not move - that reading reaches `LineAnalyzer::chordSoFar` and
            `saysTheChord`, and taste about an Fm11 belongs behind the player's
            own switch rather than in here.

            A `suggestion`, so `matchesChord` stands: these notes do say the
            chord. */
        const auto eleventhStandsIn = tone.role == ChordToneRole::third
                                   && chord.eleventhStandsInForTheThird()
                                   && voicing.containsPitchClass (toPitchClass (chord.root() + 5));

        if (eleventhStandsIn)
        {
            analysis.findings.push_back ({ FindingSeverity::suggestion,
                                           "No " + tone.label + " ("
                                               + pitchClassName (pitchClass)
                                               + ") - the 11th stands in for it, which is how "
                                               + chord.toString() + " is voiced.",
                                           {} });
        }
        else if (tone.role == ChordToneRole::third || tone.role == ChordToneRole::seventh
            || tone.role == ChordToneRole::sixth)
        {
            missingGuideTone = true;
            score -= 35;
            analysis.findings.push_back ({ FindingSeverity::problem,
                                           "Missing the " + tone.label + " (" + pitchClassName (pitchClass)
                                               + ") - that note is what makes this chord "
                                               + chord.toString() + ".",
                                           {} });
        }
        else if (tone.role == ChordToneRole::root)
        {
            score -= 15;
            analysis.findings.push_back ({ FindingSeverity::suggestion,
                                           "No root (" + pitchClassName (pitchClass)
                                               + ") - fine with a bass player, thin without one.",
                                           {} });
        }
        else
        {
            score -= 20;
            analysis.findings.push_back ({ FindingSeverity::problem,
                                           "Missing the " + tone.label + " ("
                                               + pitchClassName (pitchClass) + ").",
                                           {} });
        }
    }

    // --- notes in the voicing that the chord did not ask for ------------------
    for (auto note : voicing.midiNotes)
    {
        const auto pitchClass = toPitchClass (note);

        if (chord.containsPitchClass (pitchClass))
            continue;

        const auto label = intervalLabel (ascendingInterval (chord.root(), pitchClass), chord.hasMinorThird());
        const auto inScale = (scaleMask & (1u << pitchClass)) != 0;
        const auto isAvoid = std::find (avoidNotes.begin(), avoidNotes.end(), pitchClass) != avoidNotes.end();

        if (! inScale)
        {
            hasOutsideNote = true;
            score -= 30;
            analysis.outsideNotes.push_back (note);
            analysis.findings.push_back ({ FindingSeverity::problem,
                                           midiNoteName (note) + " (" + label + ") is outside "
                                               + chord.toString() + " and outside "
                                               + primaryScale.scale.name() + ".",
                                           { note } });
        }
        else if (isAvoid)
        {
            hasClash = true;
            score -= 20;
            analysis.findings.push_back ({ FindingSeverity::problem,
                                           midiNoteName (note) + " (" + label
                                               + ") sits a semitone above a chord tone - it clashes when held.",
                                           { note } });
        }
        else if (options.allowUnnamedTensions)
        {
            // An unnamed tension that fits the scale is colour, not an error.
            analysis.findings.push_back ({ FindingSeverity::good,
                                           midiNoteName (note) + " adds the " + label + " - good colour.",
                                           { note } });
        }
        else
        {
            /*  The same note, read against the symbol as written.

                A chart's C7 very often means a C13, so this used to be the
                only reading there was - and it meant that somebody practising
                the chord in front of them was never told when they had played
                a different one. Both readings are useful and they are not the
                same question, so the player picks (`allowUnnamedTensions`).

                A **suggestion** rather than a problem, which is the honest
                severity: the note is in the scale and sounds fine, and what is
                wrong is only that it is not what the symbol says. It is the
                strict half of `matchesChord` that carries the verdict. */
            hasUnnamedTension = true;
            score -= 10;
            analysis.findings.push_back ({ FindingSeverity::suggestion,
                                           midiNoteName (note) + " adds the " + label
                                               + ", which " + chord.toString()
                                               + " does not name.",
                                           { note } });
        }
    }

    /*  --- the 3rd under the 11th, which is the one clash a chord tone makes ---

        **Said here because nothing else could say it.** `ScaleSuggester`'s
        avoid-note rule exempts any pitch class the chord *contains*, which is
        right in general - you do not tell a player their chord's own note is an
        avoid note - and on a `C11` both the E and the F are chord tones. So the
        most famous clash in jazz harmony was invisible to the analyser. That
        exemption stays as it is: widening it would move scale ranking, which
        reaches solo practice and the bar dialog.

        **A suggestion, not a problem**, which is the player's own reading:
        *"while it is not technically wrong and there are some cases (though
        few) where it can work well, we need to say that it clashes and that it
        wouldn't typically be voiced this way."* So nothing here touches
        `matchesChord` - the notes do say the chord.

        **Proximity decides how strongly**, per the other half of that sentence:
        *"especially if they are near each other in a voicing."* Measured over
        MIDI notes rather than pitch classes, so the possible distances are 1,
        11, 13, 23, ... and the threshold at a minor 9th separates two notes in
        the same octave from two notes two octaves apart. The second is benign
        and should not read like a mistake.
    */
    if (chord.eleventhStandsInForTheThird())
    {
        const auto thirdClass = toPitchClass (chord.root() + chord.thirdSemitones());
        const auto eleventhClass = toPitchClass (chord.root() + 5);

        auto nearest = 0;
        auto third = 0;
        auto eleventh = 0;

        for (auto low : voicing.midiNotes)
            for (auto high : voicing.midiNotes)
            {
                if (toPitchClass (low) != thirdClass || toPitchClass (high) != eleventhClass)
                    continue;

                const auto apart = std::abs (high - low);

                if (nearest == 0 || apart < nearest)
                {
                    nearest = apart;
                    third = low;
                    eleventh = high;
                }
            }

        if (nearest > 0)
        {
            /*  **The distances here are a closed set, so they are named rather
                than bucketed.** The 11th is a semitone above the 3rd, so the
                only gaps a voicing can produce are 1, 11, 13, 23, 25, ... -
                and which one it is matters, because only two of them are the
                clash. A semitone or a minor 9th is the interval the chord is
                voiced to avoid; a major 7th is the 11th sitting *below* the
                3rd, which is an ordinary interval; anything wider is two
                octaves of daylight and should not read like a mistake.

                An earlier version called all of them "a minor 9th apart",
                which was wrong on the page for two notes in the same octave. */
            const auto clashes = nearest == 1 || nearest == semitonesPerOctave + 1;

            const auto gap = nearest == 1 ? "a semitone"
                           : nearest == semitonesPerOctave - 1 ? "a major 7th"
                           : nearest == semitonesPerOctave + 1 ? "a minor 9th"
                                                               : "more than an octave";

            if (clashes)
                score -= 8;

            analysis.findings.push_back ({ FindingSeverity::suggestion,
                                           midiNoteName (third) + " is the 3rd and "
                                               + midiNoteName (eleventh) + " the 11th, "
                                               + gap + " apart"
                                               + (clashes ? ", which clashes. " : ". ")
                                               + chord.toString() + " is not usually voiced "
                                                 "with its 3rd at all.",
                                           { third, eleventh } });
        }
    }

    // --- register and spacing -------------------------------------------------
    for (std::size_t i = 1; i < voicing.midiNotes.size(); ++i)
    {
        const auto lower = voicing.midiNotes[i - 1];
        const auto interval = voicing.midiNotes[i] - lower;

        // The low-interval limit widens as the interval narrows: a major 3rd is
        // playable lower than a minor 3rd, which is playable lower than a 2nd.
        const auto limitForInterval = interval <= 2 ? options.lowIntervalLimit + 4
                                    : interval == 3 ? options.lowIntervalLimit
                                                    : options.lowIntervalLimit - 2;

        if (interval > 0 && interval <= 4 && lower < limitForInterval)
        {
            score -= 8;
            analysis.findings.push_back ({ FindingSeverity::suggestion,
                                           "The " + std::to_string (interval) + "-semitone gap at "
                                               + midiNoteName (lower)
                                               + " is below the low-interval limit - it will sound muddy. "
                                                 "Open it up or move the voicing up an octave.",
                                           { lower, voicing.midiNotes[i] } });
            break;
        }
    }

    if (const auto doubled = voicing.doubledNotes(); ! doubled.empty() && rootless)
    {
        score -= 5;
        analysis.findings.push_back ({ FindingSeverity::suggestion,
                                       "Doubling " + noteList (doubled)
                                           + " - that finger could carry a tension instead.",
                                       doubled });
    }

    // --- the shape being practised -------------------------------------------
    if (practising && analysis.type != VoicingType::unknown)
    {
        const auto expected = *options.practiseType;
        analysis.expectedType = expected;
        analysis.matchesStyle = analysis.type == expected;

        if (expectsRoot (expected) && ! rootIsPresent)
        {
            score -= 25;
            analysis.findings.push_back ({ FindingSeverity::problem,
                                           "You are practising " + plural (expected)
                                               + ", which put the root underneath - "
                                               + pitchClassName (chord.root())
                                               + " needs to be the lowest note.",
                                           {} });
        }
        else if (isRootless (expected) && rootIsPresent)
        {
            score -= 25;
            analysis.findings.push_back ({ FindingSeverity::problem,
                                           "You are practising " + plural (expected) + " - leave the "
                                               + pitchClassName (chord.root())
                                               + " to the bass and give that finger a tension instead.",
                                           {} });
        }
        else if (! analysis.matchesStyle)
        {
            score -= 10;
            analysis.findings.push_back ({ FindingSeverity::suggestion,
                                           "That is a " + voicingTypeName (analysis.type)
                                               + "; this exercise is on " + plural (expected) + ".",
                                           {} });
        }
        else
        {
            analysis.findings.push_back ({ FindingSeverity::good,
                                           "A " + voicingTypeName (expected) + ", as asked for.",
                                           {} });
        }
    }

    // --- colour tones the symbol names and the player left out ---------------
    for (auto extension : chord.extensions())
    {
        const auto pitchClass = toPitchClass (chord.root() + semitonesAboveRoot (extension));

        if (! voicing.containsPitchClass (pitchClass)
            && std::none_of (analysis.missingTones.begin(), analysis.missingTones.end(),
                             [&] (const ChordTone& t) { return toPitchClass (chord.root() + t.semitones) == pitchClass; }))
        {
            analysis.suggestions.push_back ("Try adding the " + extensionLabel (extension) + " ("
                                            + pitchClassName (pitchClass) + ") - the symbol asks for it.");
        }
    }

    // Problems first: a feedback panel that runs out of room must never drop
    // the note that actually needs fixing in favour of a confirmation.
    std::stable_sort (analysis.findings.begin(), analysis.findings.end(),
                      [] (const VoicingFinding& a, const VoicingFinding& b)
                      { return static_cast<int> (a.severity) > static_cast<int> (b.severity); });

    analysis.matchesChord = ! missingGuideTone && ! hasOutsideNote && ! hasClash
                         && ! hasUnnamedTension;
    analysis.score = std::clamp (score, 0, 100);

    if (analysis.type == VoicingType::singleNote)
        analysis.summary = "One note - play a full voicing to get feedback on it.";
    else if (analysis.matchesChord && ! analysis.matchesStyle)
        analysis.summary = "That reads as " + chord.toString() + ", but not as a "
                           + voicingTypeName (*analysis.expectedType) + ".";
    else if (analysis.matchesChord)
        analysis.summary = "That reads as " + chord.toString() + " - "
                           + voicingTypeName (analysis.type) + ".";
    else if (missingGuideTone)
        analysis.summary = "Close, but this does not yet say " + chord.toString() + ".";
    else if (hasUnnamedTension && ! hasOutsideNote && ! hasClash)
        analysis.summary = "That works, but it is not " + chord.toString()
                           + " as written - there is more in it than the symbol says.";
    else
        analysis.summary = "Recognisable as " + chord.toString() + ", with notes to clean up.";

    if (options.includeExamples && (analysis.score < 85 || ! analysis.matchesStyle))
    {
        // Show the shape being practised, not the one that was played by mistake -
        // and show it where that shape belongs, which for a solo voicing is well
        // below wherever the player's hand happened to be.
        const auto wanted = options.practiseType.value_or (analysis.type);
        const auto natural = naturalAnchorFor (wanted);
        const auto anchor = voicing.lowestNote() > 0 && wanted != VoicingType::solo
                          ? voicing.lowestNote() : natural;

        analysis.examples = idiomaticVoicings (chord, wanted, anchor,
                                               VoicingDensity::plain, options.reachSemitones);

        /*  **And a reading must not suggest a shape it would call the wrong
            shape**, which is the same rule one axis over and the one chord
            practice did not have. Three of these shapes are named for how many
            hands they take, so a player who declares a tenth is asking a
            different question of the same notes: a two-handed rootless voicing
            spaced for a ninth is one hand for them, and `matchesStyle` - strict
            equality against the shape being practised - said so about the
            generator's own answer. Measured before `idiomaticVoicings` took the
            reach, 15 of the 436 voicings it offers were marked the wrong shape
            at a declared 10th and 31 at a 12th.

            The generator now spaces those shapes for the hand it is given, so
            this filter should find nothing to drop. It is here because it is
            the thing that makes it *impossible* rather than merely fixed - the
            drill frame has had exactly this filter since its own sweep caught
            the same failure, and chord practice reaching the same promise by a
            different route is how the two drift apart. Same rule, one copy
            each side of a layer that cannot be crossed the other way. */
        if (options.practiseType.has_value())
        {
            std::vector<Voicing> rightShape;

            for (auto& example : analysis.examples)
                if (classify (example, chord, options.reachSemitones) == *options.practiseType)
                    rightShape.push_back (std::move (example));

            analysis.examples = std::move (rightShape);
        }

        /*  **A strict reading must not suggest what it would reject.** The
            generator's base rootless shape is 3-7-9, and the 9th is a tension
            a `Dm7` does not name - so reading strictly while offering those
            would hand the player a voicing and then mark it wrong, which is
            the one thing this must never do. Filtered here rather than in the
            generator, because the generator is right: 3-7-9 is how a pianist
            voices a Dm7 on a chart. It is the *question* that narrowed.

            Nothing surviving is the honest answer, and the shell says nothing
            rather than something: there is no stock voicing of this chord, in
            this shape, with only the notes the symbol names. */
        if (! options.allowUnnamedTensions)
        {
            std::vector<Voicing> named;

            for (auto& example : analysis.examples)
            {
                auto everyNoteNamed = true;

                for (const auto pitchClass : example.pitchClasses())
                    everyNoteNamed = everyNoteNamed && chord.containsPitchClass (pitchClass);

                if (everyNoteNamed)
                    named.push_back (std::move (example));
            }

            analysis.examples = std::move (named);
        }

        for (const auto& example : analysis.examples)
            analysis.suggestions.push_back ("Try: " + example.describe());
    }

    return analysis;
}

} // namespace jazz::core

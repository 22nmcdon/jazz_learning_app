#pragma once

#include "jazz/core/ChordSymbol.h"
#include "jazz/core/Reharmonizer.h"

#include <optional>
#include <string>
#include <vector>

namespace jazz::core
{

/** Getting from one chord to another.

    **A different question from the reharmoniser's, and the difference is the
    whole reason this file exists.** `substitutionsFor` asks *what else could
    this bar be*; this asks *what goes in the gap between these two chords*. The
    bar's chord stays either way, which is what makes the second question a
    drill: a player is given two chords and has to find the way across.

    **Five of these already existed and could not be reached.** They are inline
    in `Reharmonizer::substitutionsFor`, inside its `next != nullptr` block, and
    the only way to ask for one is to build a `Chart` and name a measure. The
    secondary dominant, the chromatic approach dominant, the chromatic ii-V, the
    backdoor ii-V and the diminished passing chord are all target-anchored rules
    wearing a bar's clothing.

    **Four of them are therefore written twice, and that is a stated debt rather
    than an oversight.** `CLAUDE.md`'s rule is one rule, one copy, so the merge
    is wanted - but it is not a refactor. `substitutionsFor` emits
    `{ bar's chord, insert }` for some and *replaces the bar outright* for
    others, and routing it through this function would hand every bar in chord
    practice six options it does not offer today while widening the pool
    `recogniseSubstitution` draws from. That changes a shipped screen and what
    the app tells a player they found, which is a decision and not a tidy-up.
    `docs/HANDOFF.md` carries it with the four names and what the merge would
    move. Until then: **a change to one of those four devices has to be made in
    both files**, and the four are named in that entry so nobody has to go
    looking.

    **The finding this file is shaped by: most inserts never look at `from`.**
    `docs/research/TRANSITIONS.md` part two states it as *"most single-chord
    inserts are pinned to the target and ignore the first chord"*, and it is true
    of six of the eight devices here. So `from` is an argument that several rules
    simply do not consult, and the honest name for most of what this does is
    *approaches to `to`*. Two devices genuinely need both chords: the ascending
    passing diminished (whose predicate is a whole tone between the roots) and
    the guard that stops a V being offered in front of a chord that is already
    its own V.

    **No key, and that is deliberate rather than a limitation.** A drill has no
    chart in it at all, so a device describable only as *"V/IV in C major"*
    cannot be expressed here. Everything in this file is a function of the two
    chord symbols. The research is explicit that this rules out a large part of
    common-practice harmony - pivot-chord modulation, diatonic planing and
    fills, the Neapolitan's function, the cadential 6-4's quality - and those are
    absent for that reason, not by oversight. See `docs/research/TRANSITIONS.md`.

    **No new enums.** A transition carries the same three classifications a
    substitution does, for the reason `Reharmonizer.h` gives about a value living
    in an enum only while a record carries it: a fourth vocabulary of difficulty
    or style would be a second copy of a list the engine already owns and the
    shells already read.

    @see docs/research/TRANSITIONS.md, docs/DRILLS.md, Reharmonizer.h
*/
struct Transition
{
    std::string name;                 ///< "Backdoor ii-V"

    /** The chords that go **between** `from` and `to`, in order.

        Empty is legal and meaningful: some pairs are joined by playing nothing
        at all, which is the answer a direct chromatic-mediant move gives. The
        size is also what answers the player's *one chord or two* question, so it
        is a count rather than a flag. */
    std::vector<ChordSymbol> inserts;

    std::string explanation;          ///< why it works, in the player's language

    SubstitutionDifficulty difficulty { SubstitutionDifficulty::safe };
    ReharmStyle style { ReharmStyle::common };
    SubstitutionFamily family { SubstitutionFamily::passingChord };

    /** Guide-tone movement from the last insert into `to`, in semitones.

        **Measured here, never asserted by a device.** The research was asked not
        to call any device smooth, for the reason `VoiceLeadingVerdict` already
        documents: the same insert lands beautifully into one target and falls
        flat into the next, so smoothness is a fact about an instance. This is
        that measurement, through the same `voiceLeadingCost` the reharmoniser
        ranks with. */
    int voiceLeadingCost {};

    /** "Db7#11", or "Abm7 Db7" - the inserts as they would be written. */
    std::string insertText() const;
};

/** Where a diminished seventh stands in relation to a target root.

    **A theorem, not a heuristic, and that is why it is an enum rather than a
    guess.** The three diminished-seventh collections are the three residue
    classes mod 3, so for any target root `T` the notes `T-1`, `T` and `T+1` are
    three consecutive residues and therefore fall one into each collection.
    Every diminished seventh consequently has **exactly one** relation to any
    given target.

    Checked exhaustively over all twelve targets and all three collections in
    `TransitionTests.cpp`, which is the only honest way to hold a claim of the
    form *"exactly one, always"*.

    This closes a gap the one primary source in `docs/research/TRANSITIONS.md`
    reported as unsolved: Pardo & Birmingham's stepwise rule leaves "a tie
    between the four possible roots" for a chord that does not resolve by step,
    the common-tone diminished being their example. The partition answers it
    without a tie, because containing `T` is a different relation from
    containing `T-1`.
*/
enum class DiminishedRelation
{
    dominantFamily,  ///< contains T-1: a rootless V7b9, or vii°7 of the target
    commonTone,      ///< contains T: the target's own root is in the chord
    upperNeighbour   ///< contains T+1: an upper neighbour, or a descending passing chord
};

std::string diminishedRelationName (DiminishedRelation relation);

/** Which of the three relations @p diminishedRoot's collection has to @p targetRoot.

    Takes a root rather than a `ChordSymbol` because the answer is a fact about
    the collection, and all four spellings of one diminished seventh give the
    same answer - which is the point of the partition.
*/
DiminishedRelation diminishedRelationTo (PitchClass diminishedRoot, PitchClass targetRoot);

/** Whether a chord can be approached by a dominant or a leading-tone chord.

    **The taxonomy decision the research left open, made here and written down.**
    Both reports work in six quality families where `ChordQuality` has eight, so
    `suspended` and `minorMajor` had no predicate at all - and a `G13sus4` target
    is common in exactly the styles the research covers.

    Settled as: a suspended chord is approachable (it is a target like any
    other, and `isDominant` already treats a suspended chord with a flat 7th as
    a dominant *source*), and `minorMajor` is approachable as the minor-family
    chord it is. Diminished, half-diminished and augmented targets are **not**,
    following the research's reading of common practice that a diminished triad
    cannot be tonicised. That exclusion is a judgement rather than a theorem, so
    it is one function with one caller rather than a condition repeated at eight
    call sites.
*/
bool canBeApproached (const ChordSymbol& chord);

/** Every way of getting from @p from to @p to that this engine knows.

    @param style  the vocabulary to filter to, or nothing for all of them.
                  Filtered the same way `Reharmonizer::Options::style` filters,
                  including that `ReharmStyle::common` means *belongs to no
                  particular vocabulary* rather than *no filter*.

    Ordered the way `substitutionsFor` orders: by family, nearest the original
    harmony first, then by difficulty, then by what moves least into the target.
    **That ordering is a display convention and must not become a tie-break.**
    `docs/HANDOFF.md` records why - `recogniseSubstitution` currently resolves
    two devices that spell the same notes by whichever comes first in this
    order, which is a policy nobody chose.
*/
std::vector<Transition> transitionsBetween (const ChordSymbol& from, const ChordSymbol& to,
                                            std::optional<ReharmStyle> style = std::nullopt);

/** One pair to get across. */
struct TransitionTask
{
    ChordSymbol from;
    ChordSymbol to;
};

/** A set of pairs, as the drill menu offers them.

    **A different type from `DrillTask`, deliberately.** A transition task has
    no shape, no reach, no anchor and no strictness - four of `DrillTask`'s six
    fields would be dead in it, and `tasksWithin` would filter these by a hand
    span that means nothing here, quietly dropping pairs anybody can play. The
    project has made this call before: `readLinePlacement` is a different file
    taking its style as an argument rather than a field on `LineStats`, for the
    same reason. Where the question differs, the type differs.

    **Which pairs are worth practising is content, so the engine owns it**, the
    same way `drillSets()` owns which chords are. A shell holding its own list
    would be a second copy of a judgement that is theory.
*/
struct TransitionSet
{
    std::string key;       ///< "bebop-transitions", stable; what a shell stores
    std::string name;      ///< "Bebop transitions"
    std::string summary;   ///< one line, for the panel

    /** The vocabulary these are answered in, as a `reharmStyles()` key.

        A key rather than a `ReharmStyle`, because `styleFrom` is the only
        direction that exists and the engine owns the key list anyway - and
        because "all" is a key with no enum value behind it, which a
        `ReharmStyle` field could not hold. */
    std::string styleKey;

    std::vector<TransitionTask> pairs;
};

/** What a played sequence read as.

    **It holds a list and not a device, which is the whole point.**
    `docs/research/TRANSITIONS.md` part three establishes that some collisions
    cannot be resolved from the notes at all, and one of them is unavoidable:
    the 3rd and ♭7 of the dominant a fifth above a target are the same two pitch
    classes as those of the dominant a semitone above it, **for every target**.
    Checked over all twelve in `TransitionTests.cpp`. So on a rootless shell the
    app can be certain of the *function* and never of the *device*, and a reader
    that returned one answer would be picking by accident - which is exactly
    what `docs/HANDOFF.md` records `recogniseSubstitution` doing today.

    **There is no number here and there must not be one.** `CLAUDE.md`'s rule is
    that a number needs a standard the player chose; a style key is a filter on a
    vocabulary and states nothing measurable, unlike a `CompStyleDefinition` and
    its slots. So this is a naming, the same kind of thing as `saysTheChord`,
    which the docs already say is not a pass mark.
*/
struct TransitionReading
{
    /** Every device the sequence spells, in the engine's own order. Empty when
        nothing did. **Never trimmed to one.** */
    std::vector<Transition> couldBe;

    /** Every surviving device arrives on a dominant.

        **This is the sentence a shell may say when it cannot name the device**,
        and it is the one part three licenses: *"your tool can name the function
        (dominant into C) with confidence… it can name the device only if a bass
        note was played."*

        A *function* and not a family, which cost a wrong test to notice. The
        headline collision is the secondary dominant against the chromatic
        approach dominant, and those are `dominantFunction` and `passingChord`
        respectively - two families, one function, both plainly dominants
        resolving into the target. A shared family would have been false exactly
        where the claim is most useful.

        Derived rather than tagged, so nothing has to be kept in step: a
        diminished seventh counts, because a rootless dominant with a flat 9th
        is what it is. */
    bool allLeadWithADominant {};

    /** What was nearly right, when nothing matched. Empty otherwise.

        **Only ever filled when `couldBe` is empty**, which is a rule and not an
        implementation detail: a voicing a semitone from one device is often
        exactly another device, so calling it a near miss while something
        matched would correct a player who chose differently and correctly. Part
        three gives the counterexample - G7 moved up a semitone is Ab7, a valid
        tritone substitute of D7. */
    std::string nearMiss;

    bool recognised() const { return ! couldBe.empty(); }

    /** Exactly one device survived, so it can be named outright. */
    bool named() const { return couldBe.size() == 1; }
};

/** Which devices @p played spells, getting from @p from to @p to.

    @param played  the voicings the player put **in the gap**, in order - not
                 the two chords themselves. Which slot was which is the shell's
                 to know: segmenting a performance into chords is a judgement
                 about *when*, and the engine has no clock. The page decides
                 where one chord ended and sends the result as data.

    A device matches when the sequence has as many voicings as the device has
    inserts and each one spells the corresponding chord - asked of
    `VoicingAnalyzer` rather than answered here, so there is one reader of "do
    these notes say this chord" and this is not a second. Nothing spells a
    device's inserts better or worse; either the notes say the chord or they do
    not, and the collisions fall out of that without a special case.
*/
TransitionReading recogniseTransition (const ChordSymbol& from, const ChordSymbol& to,
                                       const std::vector<Voicing>& played,
                                       std::optional<ReharmStyle> style = std::nullopt);

/** Every set of pairs there is, in menu order.

    **Each pair is one `transitionsBetween` can answer**, and a test says so:
    a drill that puts up two chords and then has nothing to show is worse than
    no drill, which is the rule `canBePlayed` already enforces for voicings.
*/
const std::vector<TransitionSet>& transitionSets();

} // namespace jazz::core

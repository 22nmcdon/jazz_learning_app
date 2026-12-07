#pragma once

#include "jazz/core/ChordIdentifier.h"
#include "jazz/core/ChordSymbol.h"
#include "jazz/core/Voicing.h"
#include "jazz/core/VoicingAnalyzer.h"
#include "jazz/core/VoicingCatalogue.h"

#include <string>
#include <string_view>
#include <vector>

namespace jazz::core
{

/** Practising a chord away from a chart: the app asks for one, you play it.

    **A drill names the shape, and that is why `shape` is not optional.**
    "Play a Gm11" has no honest answer on its own. The notes either spell the
    chord or they do not - that part is theory and this file states it - but
    whether a *voicing* is any good is not a fact about the voicing. A Gm11
    stacked in thirds from the root spells Gm11 perfectly and is not how a
    pianist plays one; a shell voicing is thin on its own and exactly right
    under a bass player. So the question "is this good" is only answerable
    against a context, and a drill's job is to supply one.

    `Comping.h` says the same thing from the other end, about the root played
    under a bass player: *"the fault is not 'wrong shape', it is that is the
    bass player's note"*. The app never calls a shape bad. It says a thing that
    is true for a stated reason in a stated context, and the type system is
    where that promise is kept here - there is no way to build a `DrillTask`
    that asks for a chord without saying how.

    What this file is **not**: an opinion on taste with no context given. "Play
    it however you like and I will tell you whether a pianist would" is a
    different and much larger question, needing a corpus rather than a rule,
    and it is not smuggled in here. See `docs/DRILLS.md`.

    Nothing in here is new theory. `readDrill` **calls** `ChordIdentifier` to
    name what was played and `VoicingAnalyzer` to say what the asked-for chord
    is missing, and composes the two. A second opinion about either, written
    here, is the thing not to write.
*/
struct DrillTask
{
    ChordSymbol chord;

    /** The shape being asked for. Required, for the reason above. */
    VoicingType shape { VoicingType::rootlessLeftHand };

    /** The lowest note the shape may use, as `idiomaticVoicings` means it.
        Only the examples read it; a player is not marked for register here. */
    int anchorNote { 53 };  ///< F3

    /** How far the player's hand stretches, in semitones. A 9th by default.

        It does two jobs here, and the first is the one that matters: a task no
        hand of this size can play is **not offered** (`canBePlayed`). A drill
        that cannot be done is worse than no drill - the player concludes they
        cannot play, when the truth is that nobody with that hand can.

        The second is that it reaches `VoicingAnalyzer::classify` through
        `Options::reachSemitones`, so "that is two hands" is said about this
        player's hands. The same four notes spanning fifteen semitones are a
        rootless left hand for a tenth and a two-handed voicing for a ninth,
        and each is the right verdict for the hand that was asked about.
    */
    int reachSemitones { oneHandByDefault };

    /** Let tensions the symbol does not name count anyway.

        Off by default, because a drill is for practising the chord that is
        written: a Gm11 played over a Gm7 drill is not a Gm7. On, the chart's
        unwritten-but-expected extensions are welcome, which is the ordinary
        case on a real chart - a written C7 very often means a C13.

        **One direction only.** This never lets a chord with *less* in it
        count: a Gm7 is not a Gm11 in any setting, because the missing tension
        is missing information rather than a matter of taste.
    */
    bool allowExtraExtensions { false };
};

/** How one attempt read.

    Three separate answers rather than one, because they fail for different
    reasons and a player needs to know which: the notes can spell the chord in
    the wrong shape, or be the right shape and not spell the chord.
*/
struct DrillReading
{
    /** The chord is there: everything required sounded, a tension sounded if
        the symbol names any, an alteration sounded if the symbol has any, and
        nothing the symbol does not name was played.

        **Strict, but bounded by what a shape can hold**, which is the whole
        argument of this file. A one-hand rootless voicing is three or four
        notes and a Gm11 has six, so "every named tone" is a demand no hand can
        meet - it would reject the voicing a pianist actually plays. What is
        required instead:

        - **the guide tones**, always, since they are the chord;
        - **the root**, exactly when the shape puts one underneath
          (`VoicingAnalyzer::expectsRoot` is the single answer);
        - **the fifth only when `essential`** - an altered fifth is the point of
          its symbol, a natural one is the first note out of any voicing and
          says nothing the root does not;
        - **at least one tension the symbol names**, when it names any. Which
          one is the voicing's business: `Bb-F-C` over Gm11 is 3-7-11 and
          passes, `Bb-F-A` is 3-7-9 and passes, a bare Gm7 sounds none and
          fails. This is what makes the drill strict without making it
          impossible, and it is deliberately a question about the **symbol**
          rather than about what `idiomaticVoicings` happens to voice;
        - **at least one of the symbol's *essential* tensions**, when it has
          any. A `G7#9` voiced with a natural 9th is a G9, and the alteration is
          what the symbol exists for.

        Stricter than `VoicingAnalysis::matchesChord`, deliberately: that asks
        whether a voicing works on a chart, where a Gm9 under a Gm11 symbol is
        fine. A chart is a context; a drill is an instruction.
    */
    bool spellsTheChord {};

    /** The voicing is laid out the way the drill asked. */
    bool isTheShape {};

    bool met() const noexcept { return spellsTheChord && isTheShape; }

    /** What the notes say, as `ChordIdentifier` names them - "Gm9", "Gm11", or
        empty when nothing explains them. The player's own answer, before
        anything is said about what was wanted. */
    std::string played;

    /** One line for the panel: what was asked, what arrived, and the gap. */
    std::string summary;

    /** The words, most useful first - every finding the analyser made, in its
        own wording. Nothing here is a number. */
    std::vector<std::string> said;

    /** Passed straight through from `VoicingAnalysis::score`. The drill adds no
        number of its own: chord practice has scored a voicing 0-100 since
        before this file existed, and inventing a second scale for the same
        question is how two numbers start disagreeing. */
    int score {};

    /** Tones the symbol names that were not played, by label - "11", "b7". */
    std::vector<std::string> missing;

    /** Notes played that the chord and its scale cannot account for. */
    std::vector<int> outside;

    /** Tensions played that the symbol does not name, by label - "13" over a
        Gm7. Always reported; only a fault when `allowExtraExtensions` is off.

        Needs its own check rather than reusing `VoicingAnalysis::outsideNotes`,
        which only catches notes outside the chord **and** its scale: a 13th
        over a Gm7 is in D dorian, so the analyser calls it good colour and a
        strict drill has to see it anyway.
    */
    std::vector<std::string> extra;

    /** Voicings of the shape that was asked for, to try instead. Empty when
        the attempt was met - there is nothing to suggest to somebody who has
        just played it. */
    std::vector<Voicing> examples;
};

/** Reads one attempt at one task. */
DrillReading readDrill (const DrillTask& task, const Voicing& played);

/** Whether some voicing within `task.reachSemitones` meets the task.

    Asked of a task before it is offered, so the answer has to be about the
    hand rather than about taste: the search runs with its quality bars down
    (`avoidDoublings`, `avoidWideGaps`, `guideToneAtTheBottom`), because
    "nothing pretty fits" and "nothing fits" are different answers and only the
    second one should hide a drill.

    It is `meets` that decides, which is the same rule `readDrill` marks with
    and the same one the examples are filtered through - one copy, so the app
    cannot set a task it would refuse to pass.
*/
bool canBePlayed (const DrillTask& task);

/** One voicing to try, and who to credit for it if anybody.

    `named` is null for a searched voicing, which is most of them. A hint that
    has one is worth saying out loud - *"that is the So What chord"* - and a
    hint that has not is not worth apologising for: the search is where the
    coverage is, and `docs/DRILLS.md` has the measurement that says so.
*/
struct DrillHint
{
    Voicing voicing;
    const NamedVoicing* named {};  ///< borrowed from a catalogue that outlives every caller
};

/** Voicings that meet the task, best first - what *"show me one"* answers.

    **Named ones lead.** `VoicingCatalogue.h` holds the few voicings with
    somebody behind them, and one that fits is a better answer than any the
    rules can rank to the top - that is the whole argument for the catalogue
    existing (see `docs/DRILLS.md`: pruning works and does not finish). They
    go through the same `meets` as everything else, so a catalogued voicing
    that does not satisfy *this* task is not offered for it.

    Then the search. The quality bars stay **up** here, which is the difference
    from `canBePlayed`: a hint is the voicing somebody would actually play, not
    merely one that passes. And it searches rather than looking up, because
    `idiomaticVoicings` has no 11th slot in any of its patterns and so cannot
    offer an Fm11 with an 11th in it - half of what it does offer fails a
    strict drill, which is why `readDrill` has to filter it.

    @param previousNotes  the hand the player is coming from, when there is
                 one. Ranks the searched voicings by how little the hand has to
                 move, per voice. A named voicing is not reordered by it: it
                 leads because of what it is, not because of where the hand is.

    Empty is a real answer and the shell should say so plainly: nothing inside
    this reach, in this shape, satisfies this chord.
*/
std::vector<DrillHint> drillExamples (const DrillTask& task, int most = 6,
                                      const std::vector<int>& previousNotes = {});

/** A written-down run of tasks: what a practice session is.

    Content rather than theory, which is why there are few of these and each
    one is deliberate. A *useful curriculum* is a syllabus and a much bigger
    question than this file - see `docs/DRILLS.md` for what is deliberately not
    here yet.
*/
struct DrillSet
{
    std::string key;      ///< stable across versions; what a shell stores
    std::string name;     ///< "Rootless minor 11ths"
    std::string summary;  ///< one line, for the menu
    std::vector<DrillTask> tasks;

    /** How many consecutive tasks make one progression; 1 for unrelated chords.

        **A field rather than a type, because the question has not changed.** A
        progression drill still asks *play this chord as this shape*, one chord
        at a time, marked exactly as before - what is new is only that three of
        these tasks are one ii-V-I, which nothing in the data said before and
        which is why a shell could not show you where you were in it. Where the
        question genuinely differs the type differs, and `ScaleTask` is this
        file's evidence that the rule is still being kept.

        `tasksWithin` reads it, and had to be taught to: dropping one chord of a
        ii-V-I out of reach leaves a two-chord progression and misaligns every
        group after it, which renders without complaining.
    */
    int progressionLength { 1 };

    /** The grouping as a count a shell can trust: at least 1, and never more
        than there are tasks. The catalogue is written by hand, so this is the
        one place a typo in it is absorbed rather than propagated. */
    int progressionSize() const;
};

/** Every drill set there is, in the order a menu would show them. */
const std::vector<DrillSet>& drillSets();

/** The set with this key, or the first one when the key is unknown.

    Forgiving for the reason `compStyleFor` and `lineStyleFor` give: a stored
    key this version has renamed should still put a drill up.
*/
const DrillSet& drillSetFor (std::string_view key);

/** @p set's tasks as a hand of @p reachSemitones would be given them: the reach
    written onto each one, and the ones that hand cannot play left out.

    The reach is applied here rather than stored in the catalogue because it is
    a fact about the player and `drillSets()` is content - the same written-down
    set is a different run of tasks for a different pair of hands, which is the
    whole point of the setting.
*/
std::vector<DrillTask> tasksWithin (const DrillSet& set, int reachSemitones);

} // namespace jazz::core

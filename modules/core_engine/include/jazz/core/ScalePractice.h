#pragma once

#include "jazz/core/ChordSymbol.h"
#include "jazz/core/Scale.h"

#include <optional>
#include <string>
#include <vector>

namespace jazz::core
{

/** Playing a scale, and being read while you do it.

    **A different question from every other reader here, and the difference is
    that a scale is a sequence.** `readDrill` reads one voicing,
    `recogniseTransition` reads an ordered run of *voicings*, and `LineAnalyzer`
    reads a line against a chord without ever holding an expected note at all.
    Nothing in this engine compared a played run of single notes against an
    expected one before this file; the only ordered note-by-note comparison in
    the repository was the writer/reader round trip in `LineWriterTests.cpp`.

    **A scale attempt cannot be marked as a set of notes, and `modesOf` is the
    proof.** D Dorian, C Ionian and A Aeolian are the same seven pitch classes,
    so a mask comparison cannot tell them apart - and the mode drill is the set
    this file mostly exists for. The engine does not merely imply this: finding
    a scale's modes *is* finding the definitions and tonics that share its mask
    (`Scale.cpp`, `modesOf`), so the one operation that looks like the obvious
    way to mark a scale is the same operation used to find the scales a mark has
    to distinguish.

    So an attempt is read as an **ordered, tonic-anchored, octave-blind
    pitch-class cycle**: the played pitch classes must follow the scale's own
    cycle from its tonic, and the attempt passes once every degree has been
    played. Each of the three is load-bearing and each was chosen:

    - **Ordered**, because the set cannot separate the modes.
    - **Tonic-anchored**, which is the same reason one step further: the modes
      share a *cycle* too, as rotations of it, so only where you started
      separates D Dorian from C Ionian.
    - **Octave-blind**, because no fingering or register was ever asked for, and
      `CLAUDE.md`'s rule is that a number needs a standard the player chose. The
      task names a scale; it does not name an octave.

    Reading the cycle rather than absolute pitches has one consequence worth
    stating rather than discovering: **direction comes from the cycle walk, not
    from pitch.** A player who plays D and then the E *below* it is still
    ascending as far as this reading is concerned. That is the price of
    octave-blindness and it is the right price - the alternative marks a player
    for the octave they chose.

    @see docs/DRILLS.md, Drill.h, Transitions.h
*/
enum class ScaleDirection
{
    ascending,   ///< the cycle as `pitchClasses()` gives it, tonic first
    descending,  ///< the tonic, then the same cycle backwards
    upAndDown    ///< up to the octave and back down: the classic practice form
};

/** "up and down": what a panel shows. */
std::string scaleDirectionName (ScaleDirection direction);

/** "upanddown": what a shell stores and sends back, stable across versions.

    A key beside a name for the reason `reharmStyles()` carries both: the
    display string is free to be reworded and the stored one is not.
*/
std::string scaleDirectionKey (ScaleDirection direction);

/** The direction a key names, ascending for one this version does not know.

    Forgiving in the same direction `styleFrom` and `drillSetFor` are: a stored
    key from another version should put a drill up rather than empty one.
*/
ScaleDirection scaleDirectionFrom (std::string_view key);

/** One scale to play, as a drill set offers it.

    **A different type from `DrillTask`, for the reason `TransitionSet` already
    gives.** Of `DrillTask`'s five fields, four would be dead here: `shape`,
    `anchorNote`, `reachSemitones` and `allowExtraExtensions` all describe a
    simultaneity, and a scale is one note at a time. `tasksWithin` would filter
    these by a hand span that means nothing for a scale, quietly dropping tasks
    anybody can play. Where the question differs, the type differs.

    **Exactly one of the two prompts is set**, and which one is the difference
    between two genuinely different skills: `scale` names the shape and asks
    whether you know it, `chord` asks whether you can *find* it. A test pins the
    exactly-one rule, because a task with neither has no answer and a task with
    both has two.
*/
struct ScaleTask
{
    std::optional<Scale> scale;        ///< "play D Dorian"
    std::optional<ChordSymbol> chord;  ///< "play a scale over Dm7"

    ScaleDirection direction { ScaleDirection::ascending };

    /** What the stand says, either way: "D Dorian" or "Dm7". */
    std::string prompt() const;
};

/** A set of scales, as the drill menu offers them. */
struct ScaleSet
{
    std::string key;      ///< "modes-of-major", stable; what a shell stores
    std::string name;     ///< "The modes"
    std::string summary;  ///< one line, for the panel

    /** The vocabulary a chord-prompted task is answered in, as a
        `scaleStyles()` key; empty for every family.

        A key rather than a `ScaleStyle`, for the reason `TransitionSet::styleKey`
        gives: `findScaleStyle` is the only direction that exists, the engine
        owns the key list anyway, and "every family" is expressible as a key
        where a `ScaleStyle` field could not hold it. It reaches the suggester
        through the path that already exists - `findScaleStyle(key)->families`
        into `ScaleSuggester::Options::families`. */
    std::string styleKey;

    std::vector<ScaleTask> scales;
};

/** Every scale that would answer @p task, in the engine's own order.

    One entry for a named scale; for a chord, every scale `ScaleSuggester`
    offers it, narrowed by @p style. **The reading only ever sees a list**, which
    is `TransitionReading::couldBe`'s philosophy one domain over: several scales
    genuinely fit a chord, and naming the one you played is more honest than
    picking one of them for you.

    Non-rooted pentatonics are **off** here (`ScaleSuggester::with (false, n)`),
    unlike the bar dialog's reading. A drill that accepts fifteen answers teaches
    nothing, and "D minor pentatonic over Cmaj7" is a colour choice rather than
    the scale the chord is asking for.
*/
std::vector<Scale> acceptableScalesFor (const ScaleTask& task, const ScaleStyle* style);

/** One note that was not the one the cycle wanted next.

    **The cycle does not advance past a slip**, which is what lets a run carry
    on: the next right note continues from where the cycle already was, so one
    fumbled finger does not cost the shape. A slip is recorded rather than
    forgiven, because it costs the accept - see `ScaleReading::played`.
*/
struct ScaleSlip
{
    /** Index into the run, with immediate repeats discounted. Zero means the
        very first note, which is the case a shell should name outright: the
        tonic is what separates one mode from another. */
    int at {};

    PitchClass played {};

    /** What the cycle still wants here, since it did not advance. */
    PitchClass expected {};

    /** Whether the note is in the scale at all, from `Scale::contains`.

        The difference between *the right notes in the wrong order* and *a note
        that is not in this scale*, which are worth saying differently. Asked of
        the one membership test there is rather than worked out here.
    */
    bool inTheScale {};
};

/** What a run of single notes read as.

    **It holds a list and not a scale**, for the same reason `TransitionReading`
    does: until a run has gone far enough, several candidates still follow, and
    a reader that returned one would be picking by accident.

    **A run is never stopped by a wrong note, and a wrong note is never
    forgiven.** Those are one decision rather than two, and together they are
    what keeps the mode distinction without a special case anywhere. Forgiving a
    wrong note *and* passing the run would let C major played from C complete a
    D Dorian task - the opening C excused, the other six notes in order - so a
    tolerant reader that still passed would have needed a rule protecting the
    first note by hand. Withholding the accept instead means the first note is
    an ordinary position and there is one rule for all of them.
*/
struct ScaleReading
{
    /** The acceptable scales the run follows best: those tied for the **fewest
        slips**, in the engine's own order. **Never trimmed to one.**

        Tied rather than slip-free, which is what makes a run that has left
        every candidate still say something useful. It also means this is
        **unchanged from an elimination** whenever any candidate is still clean,
        since a clean candidate beats every slipped one - so slip tolerance
        only ever engages once everything has slipped. */
    std::vector<Scale> couldBe;

    /** How far along its cycle the best candidate has got, repeats discounted.
        A count of positions, not a mark - the same kind of thing `chordsPlayed`
        is on a transition reading. */
    int degreesPlayed {};

    /** Every slip in the run, in order. Empty for a clean run.

        The **first survivor's**, which matters only when candidates tie: two
        scales with one slip each may have slipped in different places, and the
        reading names one of them rather than merging two accounts of what
        happened. The count is `slips.size()`. */
    std::vector<ScaleSlip> slips;

    /** The pitch classes a surviving candidate wants next. Distinct, in order.

        After a slip this is still what was wanted *there*, because the cycle
        did not advance - so this needs no second meaning and there is no
        branch for one. Handed an empty run it is the candidates' tonics, which
        is what makes the same call answer *show me one*. */
    std::vector<PitchClass> expectedNext;

    /** A full pass of some surviving candidate has been reached.

        Per candidate rather than per reading, because a pentatonic's pass is
        five notes and a bebop scale's is eight.

        **Reaching the end is not the same as playing the scale** - see
        `played`. This says the shape was got through, which is worth telling a
        player; it says nothing about whether it was got through cleanly. */
    bool complete {};

    bool following() const { return ! couldBe.empty(); }

    /** Exactly one candidate survives, so it can be named outright. */
    bool named() const { return couldBe.size() == 1; }

    bool clean() const { return slips.empty(); }

    /** The scale was played: every degree, in order, and only the right notes.

        **This is the accept, and `complete` is not.** A run that reached the end
        with a wrong note in it is not a performance of the scale - it is the
        right notes and one other, which is a different thing. A boolean rather
        than a number for the reason `meets` is one: the task named the scale,
        so whether it was played is a fact about the run rather than a judgement
        needing a standard. */
    bool played() const { return complete && clean(); }
};

/** Which of @p acceptable the run @p playedMidiNotes is following.

    @param playedMidiNotes  every note struck since the attempt began, **in
                 strike order**. Octaves are read and discarded - the comparison
                 is on pitch classes - but MIDI notes are what a shell has, and
                 converting here keeps the one conversion in one place.
    @param asked  the direction the task set. A run is read against that
                 direction only: a task that asked for ascending does not
                 quietly accept a descending run, because the direction is part
                 of what was asked.

    **Two leniencies, and they are different on purpose.** An immediate repeated
    note is tolerated and costs nothing: `D D E E F` is a finger bouncing, not a
    wrong note. Any *other* note the cycle did not want is a **slip** - recorded,
    the cycle held where it was, and the run carried on. A note that repeats
    later in the run is not a repeat, it is a slip.

    So a wrong note costs the accept rather than the attempt: `played()` goes,
    `complete` can still arrive, and the player can finish the shape instead of
    starting it again. `ScaleReading` has why those two are one decision.

    **The slip count cascades, and this must not be "fixed" by aligning.** A
    player who raises one degree and carries on - `G A B C# D E F` over G
    Mixolydian - slips four times, not once, because the cycle holds at C and
    never gets it. That reads badly as a number, which is why a shell leads with
    the *first* slip and what was wanted there rather than with the count.

    The obvious repair is an edit distance over the run, and it is wrong here.
    Measured on both cases: alignment calls the raised degree one edit, and it
    also calls **D Dorian's notes read against a C Ionian task one edit with the
    end of C Ionian reached** - omitting the leading C lets the other six line
    up. That is the anchor sliding, which is the one thing this whole file exists
    to prevent. A reading anchored on the tonic cannot be an alignment, so the
    cascade is the price of the diagnosis and the count is not the thing to show.

    Membership and the cycle are `Scale::contains` and `Scale::pitchClasses` -
    there is no second reader of scale theory in this file.
*/
ScaleReading readScaleAttempt (const std::vector<Scale>& acceptable,
                               const std::vector<int>& playedMidiNotes,
                               ScaleDirection asked);

/** One pass of @p scale in @p direction, as pitch classes in playing order.

    Ascending is `pitchClasses()` as it comes, tonic first. Descending is the
    tonic and then the same collection *backwards* - what a player descending
    from the tonic plays, rather than the ascending cycle read right to left,
    which would start on the seventh. Up-and-down is the ascending pass, the
    octave, and the way back down, stopping before the tonic the next pass
    starts on.

    It is a **period** rather than a sequence, and that is what makes octaves
    free: position `i` of a run is read against `period[i % period.size()]`, so
    a scale practised over three octaves needs no field saying so.

    Public because the mark and the answer have to come from the same place.
    A shell showing *show me one* lights these notes in this order, so there is
    no second opinion about what the scale is - the property `meets` already has
    in `Drill.h`.
*/
std::vector<PitchClass> expectedCycle (const Scale& scale, ScaleDirection direction);

/** How many notes one full pass of @p scale is, in @p direction.

    Seven for a mode, five for a pentatonic, and twice that less the turn for
    `upAndDown` - which is why completion is a question about a candidate rather
    than about a reading.
*/
int notesInOnePass (const Scale& scale, ScaleDirection direction);

/** Every set of scales there is, in menu order.

    **Each task is one `acceptableScalesFor` can answer**, and a test says so:
    a drill that puts a scale up and then cannot say what would satisfy it is
    worse than no drill, which is the rule `canBePlayed` already enforces for
    voicings.
*/
const std::vector<ScaleSet>& scaleSets();

/** The set with this key, or the first one when the key is unknown.

    Forgiving for the reason `drillSetFor` gives: a stored key this version has
    renamed should still put a drill up.
*/
const ScaleSet& scaleSetFor (std::string_view key);

} // namespace jazz::core

#include "TestFramework.h"
#include "jazz/core/Drill.h"
#include "jazz/core/ScalePractice.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>

using namespace jazz::core;

namespace
{
    Scale scaleOf (const std::string& definitionName, PitchClass tonic)
    {
        const auto* definition = findScaleDefinition (definitionName);
        CHECK (definition != nullptr);
        return Scale { definition, tonic };
    }

    /*  A run written the way a player plays one: pitch classes from a starting
        MIDI note, each note placed above the last so the run really ascends.
        The reading is octave-blind, so this is a convenience rather than a
        requirement - which is what the octave test below exists to show.
    */
    std::vector<int> ascendingRun (const Scale& scale, int fromMidiNote, int howMany)
    {
        std::vector<int> notes;
        const auto cycle = scale.pitchClasses();
        auto note = fromMidiNote;

        for (auto i = 0; i < howMany; ++i)
        {
            const auto wanted = cycle[static_cast<std::size_t> (i) % cycle.size()];

            while (toPitchClass (note) != wanted)
                ++note;

            notes.push_back (note);
            ++note;
        }

        return notes;
    }

    ScaleReading readOne (const Scale& scale, const std::vector<int>& notes,
                          ScaleDirection direction = ScaleDirection::ascending)
    {
        return readScaleAttempt ({ scale }, notes, direction);
    }

    /*  A run that follows @p scale in whatever direction was asked, taken from
        the engine's own `expectedCycle` rather than rebuilt here - a test that
        worked out the expected order for itself would be a second copy of the
        rule it is checking, and the first version of this file was exactly that
        bug: it generated an *ascending* run for an up-and-down task and then
        reported the engine wrong.

        Every note is placed in one octave, which the reading is free to ignore.
    */
    std::vector<int> runFollowing (const Scale& scale, ScaleDirection direction,
                                   int howMany)
    {
        const auto cycle = expectedCycle (scale, direction);
        std::vector<int> notes;

        for (auto i = 0; i < howMany; ++i)
            notes.push_back (middleC + cycle[static_cast<std::size_t> (i) % cycle.size()]);

        return notes;
    }
}

/*  **The test that records why a set check was rejected**, asserted in both
    directions so a later reader cannot reasonably reintroduce one: D Dorian and
    C Ionian are the *same seven pitch classes* and a *different cycle*. The
    mask equality is the half that matters - it is the measurement that says a
    mask comparison cannot mark a mode drill.

    `modesOf` is implemented by mask equality, so this is also a statement about
    the engine's own machinery: the operation that finds a scale's modes is the
    operation that cannot tell them apart.
*/
TEST ("scale practice: the modes of one parent share a mask and not a cycle")
{
    const auto dDorian = scaleOf ("Dorian", 2);
    const auto cIonian = scaleOf ("Ionian", 0);
    const auto aAeolian = scaleOf ("Aeolian", 9);

    CHECK_EQ (dDorian.pitchClassMask(), cIonian.pitchClassMask());
    CHECK_EQ (dDorian.pitchClassMask(), aAeolian.pitchClassMask());

    CHECK (dDorian.pitchClasses() != cIonian.pitchClasses());
    CHECK (dDorian.pitchClasses() != aAeolian.pitchClasses());

    /*  And therefore the reading separates them, which is the point of all of
        the above - but **it is the accept that separates them, not a dead
        run.** Since a wrong note no longer stops a run, the wrong mode is told
        apart by `played()` and the slip count rather than by `couldBe`
        emptying, and the numbers are sharper for it: C major's notes read
        against a C Ionian task advance every step, and against a D Dorian task
        they advance once and slip six times.

        This is also the pair that would have forced a special case. Forgive a
        wrong note *and* pass the run, and `fromC` against D Dorian completes -
        the opening C excused, the other six in order - so C major would pass as
        D Dorian. Withholding the accept is what makes the first note an
        ordinary position instead of a guarded one.
    */
    const auto fromD = ascendingRun (dDorian, 50, 7);

    CHECK (readOne (dDorian, fromD).played());

    /*  One degree and six slips: the cycle holds at C, which the player never
        plays, so every note after the first is a note it did not want. **That
        cascade is what makes this diagnosis good**, and it is why the reading
        must not become an alignment - measured, edit distance calls this one
        edit and "the end of C Ionian reached", because omitting the leading C
        lets the other six line up. See `readScaleAttempt`.
    */
    const auto wrongMode = readOne (cIonian, fromD);
    CHECK (! wrongMode.played());
    CHECK (! wrongMode.clean());
    CHECK (! wrongMode.complete);
    CHECK_EQ (wrongMode.degreesPlayed, 1);
    CHECK_EQ (wrongMode.slips.size(), static_cast<std::size_t> (6));

    const auto fromC = ascendingRun (cIonian, 48, 7);

    CHECK (readOne (cIonian, fromC).played());

    //  Six of seven and one slip: the C belongs to D Dorian, but last.
    const auto fromTheWrongNote = readOne (dDorian, fromC);
    CHECK (! fromTheWrongNote.played());
    CHECK_EQ (fromTheWrongNote.degreesPlayed, 6);
    CHECK_EQ (fromTheWrongNote.slips.size(), static_cast<std::size_t> (1));
    CHECK_EQ (fromTheWrongNote.slips.front().at, 0);
    CHECK (fromTheWrongNote.slips.front().inTheScale);

    /*  And finishing it does not rescue it. Reaching the end of the shape is
        worth telling a player, which is why `complete` says so - but it is not
        a performance of D Dorian, and `played()` is what a tick reads.
    */
    auto finished = fromC;
    finished.push_back (60);   // the closing C, so every degree is reached

    const auto reachedTheEnd = readOne (dDorian, finished);
    CHECK (reachedTheEnd.complete);
    CHECK (! reachedTheEnd.played());
    CHECK_EQ (reachedTheEnd.slips.size(), static_cast<std::size_t> (1));
}

/*  **A claim of the form "always distinguishable" is only worth holding if it
    was checked exhaustively**, which is the `diminishedRelationTo` precedent.
    Written to record the answer rather than to assert a wish: if two shapes in
    the catalogue ever share an interval set they will collide at every tonic,
    and the reading already returns a list, so what changes is the copy on the
    page rather than the design.

    Measured today: 348 distinct cycles from 29 definitions x 12 tonics, and no
    collisions at all.
*/
TEST ("scale practice: every scale and tonic in the catalogue has its own cycle")
{
    std::map<std::vector<PitchClass>, std::vector<std::string>> byCycle;

    for (const auto& definition : scaleCatalogue())
        for (PitchClass tonic = 0; tonic < semitonesPerOctave; ++tonic)
        {
            const Scale scale { &definition, tonic };
            byCycle[scale.pitchClasses()].push_back (scale.name());
        }

    CHECK_EQ (byCycle.size(),
              scaleCatalogue().size() * static_cast<std::size_t> (semitonesPerOctave));

    for (const auto& [cycle, names] : byCycle)
    {
        (void) cycle;
        CHECK_EQ (names.size(), static_cast<std::size_t> (1));
    }
}

/*  Octave-blindness, which is the one property the player asked for by name:
    the same scale is the same scale wherever the hand is, and a drill that
    marked the register would be marking something nobody asked for.
*/
TEST ("scale practice: the octave a scale is played in does not matter")
{
    const auto bbLydianDominant = scaleOf ("Lydian Dominant", 10);

    //  One octave, two octaves, and the same seven pitch classes scattered
    //  across three - all the same reading.
    CHECK (readOne (bbLydianDominant, ascendingRun (bbLydianDominant, 46, 7)).complete);
    CHECK (readOne (bbLydianDominant, ascendingRun (bbLydianDominant, 58, 14)).complete);

    auto scattered = ascendingRun (bbLydianDominant, 58, 7);

    for (std::size_t i = 0; i < scattered.size(); ++i)
        if (i % 2 == 1)
            scattered[i] -= semitonesPerOctave;

    const auto reading = readOne (bbLydianDominant, scattered);
    CHECK (reading.complete);
    CHECK_EQ (reading.couldBe.size(), static_cast<std::size_t> (1));
}

/*  **The two leniencies, which are different on purpose.** An immediate repeat
    costs nothing at all; any other wrong note is a slip, which costs the accept
    and not the run. The run carrying on is the whole affordance: a fourteen-note
    pentatonic should not have to be restarted over one fumbled finger.
*/
TEST ("scale practice: a wrong note is a slip, the run carries on, and a repeat is free")
{
    const auto gMixolydian = scaleOf ("Mixolydian", 7);
    auto run = ascendingRun (gMixolydian, 55, 7);  // G A B C D E F

    //  A repeated note is a stutter: it costs neither a slip nor a position.
    std::vector<int> stuttered { run[0], run[0], run[1], run[1], run[2] };
    const auto stutter = readOne (gMixolydian, stuttered);

    CHECK (stutter.clean());
    CHECK_EQ (stutter.degreesPlayed, 3);
    CHECK_EQ (stutter.couldBe.size(), static_cast<std::size_t> (1));

    /*  A wrong note at the fourth degree: C is wanted, C# is played. The cycle
        **holds at C** rather than moving on, which is what lets the next right
        note carry on from there.
    */
    std::vector<int> wrong { run[0], run[1], run[2], run[3] + 1 };
    const auto slipped = readOne (gMixolydian, wrong);

    CHECK (slipped.following());
    CHECK (! slipped.clean());
    CHECK (! slipped.played());
    CHECK_EQ (slipped.degreesPlayed, 3);
    CHECK_EQ (slipped.slips.size(), static_cast<std::size_t> (1));
    CHECK_EQ (slipped.slips.front().at, 3);
    CHECK_EQ (slipped.slips.front().played, toPitchClass (run[3] + 1));
    CHECK_EQ (slipped.slips.front().expected, toPitchClass (run[3]));

    //  C# is not in G Mixolydian, which is a different sentence from the right
    //  notes in the wrong order - and `Scale::contains` is what says so.
    CHECK (! slipped.slips.front().inTheScale);

    //  `expectedNext` still wants what it wanted, because nothing advanced.
    CHECK_EQ (slipped.expectedNext.size(), static_cast<std::size_t> (1));
    CHECK_EQ (slipped.expectedNext.front(), toPitchClass (run[3]));

    /*  And the run carries on: the rest of the scale, played correctly after
        the slip, reaches the end. One slip, every degree, and still not a pass.
    */
    std::vector<int> recovered { run[0], run[1], run[2], run[3] + 1,
                                 run[3], run[4], run[5], run[6] };
    const auto carriedOn = readOne (gMixolydian, recovered);

    CHECK (carriedOn.complete);
    CHECK (! carriedOn.played());
    CHECK_EQ (carriedOn.degreesPlayed, 7);
    CHECK_EQ (carriedOn.slips.size(), static_cast<std::size_t> (1));

    /*  The same note again later in the run is a slip, not a repeat: the
        leniency is immediate and deliberately nothing more. It is in the scale,
        so it is the right notes out of order rather than a wrong note.
    */
    std::vector<int> cameBack { run[0], run[1], run[2], run[0] };
    const auto outOfOrder = readOne (gMixolydian, cameBack);

    CHECK_EQ (outOfOrder.slips.size(), static_cast<std::size_t> (1));
    CHECK (outOfOrder.slips.front().inTheScale);
    CHECK (! outOfOrder.played());
}

/*  The direction is part of what was asked, so a task that asked for ascending
    does not quietly accept a descending run - and descending starts on the
    tonic, not on the seventh, which is the thing a reversed cycle would get
    wrong.
*/
TEST ("scale practice: direction is asked for, and descending starts on the tonic")
{
    const auto dDorian = scaleOf ("Dorian", 2);
    const auto up = ascendingRun (dDorian, 50, 7);

    CHECK (readOne (dDorian, up, ScaleDirection::ascending).played());

    //  Read the other way it is slips rather than a dead run, and still no pass.
    const auto wrongWay = readOne (dDorian, up, ScaleDirection::descending);
    CHECK (! wrongWay.played());
    CHECK (! wrongWay.clean());

    //  D C B A G F E: the tonic, then the collection backwards.
    std::vector<int> down { 62, 60, 59, 57, 55, 53, 52 };
    const auto reading = readOne (dDorian, down, ScaleDirection::descending);

    CHECK (reading.complete);
    CHECK_EQ (reading.degreesPlayed, 7);

    //  Up and down is one pass through the turn and back, so its pass is longer
    //  than the scale: a five-note pentatonic is ten notes up and down.
    const auto cMajorPentatonic = scaleOf ("Major Pentatonic", 0);
    CHECK_EQ (notesInOnePass (cMajorPentatonic, ScaleDirection::ascending), 5);
    CHECK_EQ (notesInOnePass (cMajorPentatonic, ScaleDirection::upAndDown), 10);
    CHECK_EQ (notesInOnePass (dDorian, ScaleDirection::upAndDown), 14);

    //  C D E G A C A G E D, which is what a player actually plays.
    std::vector<int> pentUpDown { 60, 62, 64, 67, 69, 72, 69, 67, 64, 62 };
    const auto both = readOne (cMajorPentatonic, pentUpDown, ScaleDirection::upAndDown);
    CHECK (both.complete);
}

/*  Handed nothing, the reading is the answer: the candidates and their tonics.
    This is what makes one call serve both marking and *show me one*, so the
    hint cannot drift from the mark - the property `meets` already has in
    `Drill.h`.
*/
TEST ("scale practice: an empty run answers with the candidates and where to start")
{
    const auto eAltered = scaleOf ("Altered", 4);
    const auto reading = readOne (eAltered, {});

    CHECK (! reading.complete);
    CHECK (! reading.played());
    CHECK (reading.clean());      // nothing played is nothing wrong
    CHECK_EQ (reading.degreesPlayed, 0);
    CHECK (reading.named());
    CHECK_EQ (reading.expectedNext.size(), static_cast<std::size_t> (1));
    CHECK_EQ (reading.expectedNext.front(), 4);
}

/*  Several scales genuinely fit a chord, so the reading narrows rather than
    picks - `TransitionReading::couldBe`'s philosophy one domain over. The run
    starts ambiguous and ends named, and both ends are asserted because a reader
    that named too early would be guessing and one that never named would be
    useless.
*/
TEST ("scale practice: a chord-prompted task narrows as the run goes on")
{
    ScaleTask task;
    task.chord = ChordSymbol::parse ("Dm7");

    const auto acceptable = acceptableScalesFor (task, findScaleStyle ("everything"));
    CHECK (acceptable.size() > 1);

    //  Every candidate fits the chord it was offered for, which is the
    //  satisfiability promise one task at a time.
    for (const auto& scale : acceptable)
        CHECK (notesInOnePass (scale, ScaleDirection::ascending) > 0);

    const auto dDorian = scaleOf ("Dorian", 2);

    //  D alone could be most of them; the whole scale could only be one.
    const auto opening = readScaleAttempt (acceptable, { 62 }, ScaleDirection::ascending);
    CHECK (opening.couldBe.size() > 1);

    const auto whole = readScaleAttempt (acceptable, ascendingRun (dDorian, 50, 7),
                                         ScaleDirection::ascending);
    CHECK (whole.complete);
    CHECK (whole.named());
    CHECK (whole.couldBe.front().pitchClasses() == dDorian.pitchClasses());
}

/*  **The invariant `canBePlayed` already enforces for voicings**, carried over:
    a drill that puts a scale up and cannot say what would satisfy it is worse
    than no drill. Every task also has to carry a prompt, which is what catches
    a typo in a scale name or a chord symbol written in this file.
*/
TEST ("scale practice: every task in every set has a prompt and an answer")
{
    CHECK (! scaleSets().empty());

    std::set<std::string> keys;

    for (const auto& set : scaleSets())
    {
        CHECK (keys.insert (set.key).second);
        CHECK (! set.name.empty());
        CHECK (! set.summary.empty());
        CHECK (! set.scales.empty());

        //  A set names a style the engine actually has, or none at all.
        if (! set.styleKey.empty())
            CHECK (findScaleStyle (set.styleKey) != nullptr);

        const auto* style = findScaleStyle (set.styleKey);

        for (const auto& task : set.scales)
        {
            //  Exactly one prompt: neither has no answer, both has two.
            CHECK (task.scale.has_value() != task.chord.has_value());
            CHECK (! task.prompt().empty());

            const auto answers = acceptableScalesFor (task, style);
            CHECK (! answers.empty());

            //  And every answer is one the task would actually pass, which is
            //  `meets`' one-rule-one-copy promise in this file's terms: the
            //  scale the app would show you satisfies the task it was shown for.
            for (const auto& answer : answers)
            {
                const auto notes = runFollowing (answer, task.direction,
                                                 notesInOnePass (answer, task.direction));
                const auto reading = readScaleAttempt (answers, notes, task.direction);
                CHECK (reading.played());
            }
        }
    }
}

/*  **The invariant the whole affordance rests on: a run with a wrong note in it
    is never a pass of the scale it was a run of.** The run carrying on is a
    convenience for the player, so the thing most likely to go wrong is that it
    quietly becomes a pass - and `played()` is the only thing standing between a
    forgiving reader and a drill that can be brute-forced. Swept over every task
    in every set rather than spot-checked, because one scale behaving is not the
    claim.

    Each correct run is corrupted **at every position in turn**, which is what
    catches the first note being special: it is not, and nothing here treats it
    as such.

    **Asserted per scale and not per task**, which is a distinction the first
    version of this test got wrong and the sweep caught. On a chord-prompted
    task *any* scale that fits counts, so corrupting a run can land on a
    different valid answer rather than on nothing - the test below this one is
    the case that found it. The honest claim is about the scale, so that is what
    this asks.
*/
TEST ("scale practice: one wrong note anywhere in a run is never a pass of that scale")
{
    for (const auto& set : scaleSets())
    {
        const auto* style = findScaleStyle (set.styleKey);

        for (const auto& task : set.scales)
        {
            const auto answers = acceptableScalesFor (task, style);
            CHECK (! answers.empty());

            for (const auto& scale : answers)
            {
                const auto cycle = expectedCycle (scale, task.direction);
                const auto clean = runFollowing (scale, task.direction,
                                                 notesInOnePass (scale, task.direction));

                //  The clean run is the control: without it a broken reading
                //  that passed nothing would satisfy everything below.
                CHECK (readScaleAttempt ({ scale }, clean, task.direction).played());

                for (std::size_t at = 0; at < clean.size(); ++at)
                {
                    const auto wanted = cycle[at % cycle.size()];

                    /*  A note that is neither what was wanted nor a repeat of
                        the note before it - a repeat is free, deliberately, so
                        using one here would test the wrong leniency.
                    */
                    auto wrong = -1;

                    for (PitchClass candidate = 0; candidate < semitonesPerOctave; ++candidate)
                    {
                        if (candidate == wanted)
                            continue;

                        if (at > 0 && candidate == toPitchClass (clean[at - 1]))
                            continue;

                        wrong = candidate;
                        break;
                    }

                    CHECK (wrong >= 0);

                    auto corrupted = clean;
                    corrupted[at] = middleC + wrong;

                    const auto reading = readScaleAttempt ({ scale }, corrupted,
                                                           task.direction);

                    CHECK (! reading.played());
                    CHECK (! reading.clean());
                }
            }
        }
    }
}

/*  **The case that corrected the sweep above, kept because it is the design
    rather than an exception to it.** A chord-prompted task accepts any scale
    that fits, so a note that is wrong for one answer can be right for another:
    G Mixolydian with a raised 4th is G Lydian Dominant, and both fit a G7.

    So "a wrong note never passes" is a claim about a scale and not about a
    task, and on a chord task the reading's job is to *name what was played*
    rather than to mark it against whichever answer came first. Found by the
    sweep failing, which is the only reason it is written down.
*/
TEST ("scale practice: a note wrong for one answer can be right for another")
{
    ScaleTask task;
    task.chord = ChordSymbol::parse ("G7");

    const auto answers = acceptableScalesFor (task, findScaleStyle ("everything"));
    CHECK (answers.size() > 1);

    const auto mixolydian = scaleOf ("Mixolydian", 7);
    const auto lydianDominant = scaleOf ("Lydian Dominant", 7);

    //  G A B C D E F, and the same with a C# - one note apart.
    auto run = runFollowing (mixolydian, ScaleDirection::ascending, 7);
    CHECK (readScaleAttempt (answers, run, ScaleDirection::ascending).played());

    run[3] += 1;

    /*  Against G Mixolydian alone it is a slip and no pass. **The count is
        four, not one**, and that is the model rather than a bug: the cycle holds
        at C and the player never plays one, so every note after the C# is also
        a note the cycle did not want. The first slip is the useful fact, which
        is why a shell leads with that and not the count - see
        `readScaleAttempt`.
    */
    const auto againstOne = readScaleAttempt ({ mixolydian }, run,
                                              ScaleDirection::ascending);
    CHECK (! againstOne.played());
    CHECK (! againstOne.slips.empty());
    CHECK_EQ (againstOne.slips.front().at, 3);
    CHECK_EQ (againstOne.slips.front().expected, 0);        // C
    CHECK_EQ (againstOne.slips.front().played, 1);          // C#
    CHECK (! againstOne.slips.front().inTheScale);

    //  Against everything the chord accepts it is a clean G Lydian Dominant,
    //  and the reading names that rather than failing the player.
    const auto againstAll = readScaleAttempt (answers, run, ScaleDirection::ascending);
    CHECK (againstAll.played());
    CHECK (againstAll.named());
    CHECK (againstAll.couldBe.front().pitchClasses() == lydianDominant.pitchClasses());
}

/*  The mode sets are the reason the reading is ordered, so they are also where
    the omission would hurt: `modesOf` leaves the parent out, which is right for
    a related-scales list and wrong for a drill. Ionian is the first mode
    anybody practises.
*/
TEST ("scale practice: a mode set holds the parent scale as well as its modes")
{
    const auto& set = scaleSetFor ("modes-of-major");
    CHECK_EQ (set.key, std::string ("modes-of-major"));

    std::set<std::string> names;

    for (const auto& task : set.scales)
        names.insert (task.prompt());

    //  Seven modes per parent, not six.
    CHECK (names.count ("C Ionian") == 1);
    CHECK (names.count ("D Dorian") == 1);
    CHECK (names.count ("B Locrian") == 1);
    CHECK (names.count ("F Ionian") == 1);

    //  Every task in the set shares its mask with every other from the same
    //  parent, which is the whole reason this set needs an ordered reading.
    const auto cMajorMask = scaleOf ("Ionian", 0).pitchClassMask();
    auto fromCMajor = 0;

    for (const auto& task : set.scales)
        if (task.scale.has_value() && task.scale->pitchClassMask() == cMajorMask)
            ++fromCMajor;

    CHECK_EQ (fromCMajor, 7);

    //  An unknown key still puts a drill up, as `drillSetFor` does.
    CHECK_EQ (scaleSetFor ("no-such-set").key, scaleSets().front().key);
}

/*  **The test that catches the `tasksWithin` bug.** A progression is kept whole
    or dropped whole; filtering task by task leaves a two-chord ii-V-I behind
    and misaligns every group after it, which renders without complaining.
*/
TEST ("drills: a progression is filtered whole or not at all")
{
    for (const auto& set : drillSets())
    {
        CHECK (set.progressionSize() >= 1);

        //  A set's tasks divide evenly into progressions, or the last group is
        //  short and the page would mislabel it.
        CHECK_EQ (set.tasks.size() % static_cast<std::size_t> (set.progressionSize()),
                  static_cast<std::size_t> (0));

        //  At every reach a hand might have, including ones that drop tasks.
        for (const auto reach : { 8, 9, 10, 12, 14, 16 })
        {
            const auto given = tasksWithin (set, reach);

            CHECK_EQ (given.size() % static_cast<std::size_t> (set.progressionSize()),
                      static_cast<std::size_t> (0));

            for (const auto& task : given)
                CHECK_EQ (task.reachSemitones, reach);
        }
    }

    //  And the grouping is actually claimed where it exists, rather than every
    //  set quietly being 1.
    const auto& iiVI = drillSetFor ("rootless-ii-v-i");
    CHECK_EQ (iiVI.progressionSize(), 3);
    CHECK_EQ (drillSetFor ("turnaround-i-vi-ii-v").progressionSize(), 4);
    CHECK_EQ (drillSetFor ("minor-ii-v-i").progressionSize(), 3);
    CHECK_EQ (drillSetFor ("backdoor-cadence").progressionSize(), 3);

    //  A set of unrelated chords says so, which is what lets a shell tell the
    //  two kinds apart without a second field.
    CHECK_EQ (drillSetFor ("rootless-11ths").progressionSize(), 1);
}

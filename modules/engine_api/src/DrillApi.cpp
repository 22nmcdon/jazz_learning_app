// Practising a chord away from a chart, as JSON.
//
// One of the five files behind `jazz/api/EngineApi.h`, and the newest question
// the wire answers: not "how did that voicing read on this chart" but "play an
// Fm11 as a rootless left hand" - then whether you did.
//
// This holds no theory. It asks `jazz::core::readDrill` and writes down what it
// said. The one thing it decides is what a shape is called on the wire, and
// even that lives in `Wire.h`, because chord practice names them too.

#include "jazz/api/EngineApi.h"

#include "jazz/core/ScalePractice.h"

#include "Wire.h"

#include "jazz/core/Drill.h"
#include "jazz/core/Transitions.h"

#include <string>
#include <vector>

using namespace jazz::core;
namespace core = jazz::core;
using namespace jazz::api::wire;

namespace jazz::api
{

namespace
{

/** A voicing as the page already reads one, from `analyseVoicing`'s examples. */
std::string voicingJson (const Voicing& voicing)
{
    return "{\"notes\":"
         + jsonArray (voicing.midiNotes, [] (int note) { return std::to_string (note); })
         + ",\"describe\":" + quoted (voicing.describe()) + "}";
}

/** One transition, as both calls that answer with devices write it.

    Local rather than in `Wire.h` for the reason that file states: only what two
    callers in **two different files** goes there, and both of these live here.
*/
std::string transitionJson (const core::Transition& transition)
{
    return "{\"name\":" + quoted (transition.name)
         + ",\"inserts\":"
         + jsonArray (transition.inserts, [] (const ChordSymbol& chord)
           {
               return quoted (chord.toString());
           })
         /*  Written out as well as listed, because the dock shows the whole
             move as one line and a shell joining an array is a shell with an
             opinion about the separator. */
         + ",\"insertText\":" + quoted (transition.insertText())
         + ",\"count\":" + std::to_string (transition.inserts.size())
         + ",\"explanation\":" + quoted (transition.explanation)
         + ",\"family\":" + quoted (core::familyName (transition.family))
         + ",\"difficulty\":" + quoted (core::difficultyName (transition.difficulty))
         + ",\"style\":" + quoted (core::styleName (transition.style))
         + ",\"travel\":" + std::to_string (transition.voiceLeadingCost)
         + "}";
}

/** The voicings a player put in the gap, as flat text: "60,64,67|58,62,65".

    Pipes between chords and commas within one, because the engine has no JSON
    reader and must not grow one - the rule a comping style's description
    already follows. An empty string is **not** an error: no chords in the gap
    is what *go straight there* looks like, and it is a real answer.

    Which notes belong to which chord is settled before this point. Segmenting
    a performance is a judgement about *when*, and the engine has no clock - so
    the shell decides and sends the result as data.
*/
std::vector<Voicing> parseVoicingSequence (const std::string& text)
{
    std::vector<Voicing> played;
    std::size_t at = 0;

    while (at <= text.size())
    {
        const auto end = text.find ('|', at);
        const auto chunk = text.substr (at, end == std::string::npos ? std::string::npos
                                                                     : end - at);

        /*  A trailing or doubled pipe is dropped rather than refused: it comes
            from a shell joining a list, and an empty slot is a slot nobody
            played rather than a message that did not mean what it says. */
        const auto notes = parseNoteList (chunk);

        if (! notes.empty())
            played.push_back (Voicing::fromNotes (notes));

        if (end == std::string::npos)
            break;

        at = end + 1;
    }

    return played;
}

/** A reach off the wire, made usable.

    Zero or less means "the hand the engine assumes", which is what a shell
    with no setting for it sends and what an older one effectively sent.

    Anything else is **clamped rather than refused**, which is the opposite of
    what `numberIn` does to a tick and right for the opposite reason: a tick of
    900 is a message that did not mean what it says, while a reach is a
    preference with no wrong answer, and a player who typed two semitones has
    mistyped rather than broken anything.

    The floor is deliberately **below any real hand** - a fourth - rather than
    at the smallest plausible one. Clamping *upwards* is the dangerous
    direction: it would hand somebody tasks their hand cannot do, which is the
    exact failure `canBePlayed` exists to prevent. A floor of 5 keeps the
    honest "this set is out of reach for you" answer reachable; an earlier
    floor of 7 had quietly made it impossible to get, because 7 is also where
    the rootless ii-V-I becomes playable.
*/
int reachFrom (int reachSemitones)
{
    if (reachSemitones <= 0)
        return core::oneHandByDefault;

    return std::max (5, std::min (24, reachSemitones));
}

/** Everything a task needs, as the page sends it back. */
DrillTask taskFrom (const ChordSymbol& chord, VoicingType shape,
                    int allowExtraExtensions, int reachSemitones, int anchorNote)
{
    DrillTask task;

    task.chord = chord;
    task.shape = shape;
    task.allowExtraExtensions = allowExtraExtensions != 0;
    task.reachSemitones = reachFrom (reachSemitones);

    if (anchorNote > 0)
        task.anchorNote = anchorNote;

    return task;
}

/*  A scale spelled the way the task that asked for it is spelled.

    `Scale::name` defaults to flats, so a scale offered for an `F#m7b5` came
    back as "Gb Locrian natural 2" - not wrong, and jarring: the stand says F#
    and the answer said Gb. Measured on the chord-prompted set, where it was
    the one sharp chord of eight.

    Taken from `ChordSymbol::accidental()`, which is the field `toString` reads,
    so the chord spells its scales the way the player wrote it. Nothing to
    infer: an earlier version sniffed the prompt string for a '#', which is a
    guess about a display string rather than an answer about a chord.

    A task with no chord passes nothing, and `Scale::name`'s own default takes
    over. **A seven-note scale would ignore a preference anyway** - its letters
    are derived, not chosen - so this only ever steers the scales that fall back
    to plain names.
*/
std::string scaleNameFor (const Scale& scale, std::optional<Accidental> preferred)
{
    return scale.name (preferred.value_or (Accidental::flats));
}

/*  One scale, as both an answer and something to light up on a keyboard.

    `cycle` is the pitch classes **in playing order for the direction asked**,
    straight off `expectedCycle`, which is also what the reading marks against -
    so *show me one* and the mark cannot disagree about what the scale is.
    `notes` is the ascending spelling, one letter per degree, which is how a
    musician reads it rather than how a keyboard lights it.
*/
std::string scaleJson (const Scale& scale, std::optional<Accidental> preferred,
                       ScaleDirection direction)
{
    return "{\"name\":" + quoted (scaleNameFor (scale, preferred))
         + ",\"definition\":"
         + quoted (scale.definition != nullptr ? scale.definition->name : std::string())
         + ",\"tonic\":" + std::to_string (scale.tonic)
         + ",\"pass\":" + std::to_string (notesInOnePass (scale, direction))
         /*  **The same preference the title was given**, which is the whole of
             the bug this fixes: these two used to be decided separately, so a
             scale titled in sharps listed its notes in flats - "F# Blues Scale
             - Gb A B C Db E" on one line. A seven-note scale ignores it and
             spells itself, which is right and is why `noteNames` takes an
             optional rather than an accidental. */
         + ",\"notes\":" + jsonArray (scale.noteNames (preferred),
                                      [] (const std::string& note)
           {
               return quoted (note);
           })
         /*  The pitch class each of those names belongs to, in the same order.
             A shell drawing the notes somebody played needs to spell them the
             way the scale does - otherwise a verdict saying `F#` sits above a
             run reading `Gb` - and without this it would have to guess the
             mapping from `cycle`, whose order follows the direction asked
             rather than the degrees. */
         + ",\"notePitches\":" + jsonArray (scale.pitchClasses(),
                                            [] (PitchClass pitchClass)
           {
               return std::to_string (pitchClass);
           })
         + ",\"cycle\":" + jsonArray (expectedCycle (scale, direction),
                                      [] (PitchClass pitchClass)
           {
               return std::to_string (pitchClass);
           })
         + "}";
}

/*  A task as the menu offers it. It carries the prompt a stand shows and the
    pieces `drillScaleAttempt` takes back - a definition name and a tonic, or a
    chord symbol, which is `ScaleTask`'s exactly-one rule on the wire.

    `answers` is a count and not the scales themselves: the menu does not need
    them, and on the chord-prompted set each task would otherwise carry up to
    twelve scales nobody has asked for yet.
*/
std::string scaleTaskJson (const ScaleTask& task, const ScaleStyle* style)
{
    const auto named = task.scale.has_value();

    return "{\"prompt\":" + quoted (task.prompt())
         + ",\"direction\":" + quoted (scaleDirectionKey (task.direction))
         + ",\"directionName\":" + quoted (scaleDirectionName (task.direction))
         + ",\"asksAChord\":" + (task.chord.has_value() ? "true" : "false")
         + ",\"definition\":"
         + quoted (named && task.scale->definition != nullptr ? task.scale->definition->name
                                                              : std::string())
         + ",\"tonic\":" + std::to_string (named ? task.scale->tonic : 0)
         + ",\"chord\":"
         + quoted (task.chord.has_value() ? task.chord->toString() : std::string())
         + ",\"answers\":"
         + std::to_string (acceptableScalesFor (task, style).size()) + "}";
}

}

std::string drillSets (int reachSemitones)
{
    /*  Every set, with the tasks a hand of this size can play. A task left out
        is one no voicing within the reach satisfies, and leaving it out here is
        the whole point: an exercise that cannot be done teaches a player that
        they cannot play. The reply says how many were dropped rather than
        hiding the arithmetic, so a shell can say "two of these need a bigger
        hand than you told us about" instead of silently showing a shorter set.

        A set whose every task was dropped still comes back, empty. A shell
        showing a menu wants to know the set exists and is out of reach; one
        that only ever saw the sets it can do would offer no explanation. */
    const auto reach = reachFrom (reachSemitones);

    return hold ("{\"ok\":true,\"reach\":" + std::to_string (reach)
                 + ",\"sets\":" + jsonArray (core::drillSets(), [reach] (const DrillSet& set)
                   {
                       const auto playable = core::tasksWithin (set, reach);

                       return "{\"key\":" + quoted (set.key)
                            + ",\"name\":" + quoted (set.name)
                            + ",\"summary\":" + quoted (set.summary)
                            + ",\"outOfReach\":" + std::to_string (set.tasks.size() - playable.size())
                            /*  How many of these tasks are one progression, so
                                a shell can say "ii-V-I in F, chord 2 of 3"
                                instead of "task 5 of 12". `progressionSize`
                                rather than the field, so a shell never sees a
                                zero or a count longer than the set. */
                            + ",\"progression\":" + std::to_string (set.progressionSize())
                            + ",\"tasks\":" + jsonArray (playable, [] (const DrillTask& task)
                              {
                                  return "{\"chord\":" + quoted (task.chord.toString())
                                       + ",\"shape\":" + quoted (practiseTypeKey (task.shape))
                                       + ",\"shapeName\":" + quoted (voicingTypeName (task.shape))
                                       + ",\"anchor\":" + std::to_string (task.anchorNote) + "}";
                              })
                            + "}";
                   })
                 /*  **The transition sets ride on this call rather than getting
                     one of their own**, because this call answers "what can I
                     practise" and these are an answer to it. A shell builds one
                     menu from both, and an older shell that does not know the
                     key ignores it - which is also how a page can
                     feature-detect the whole feature on the data rather than on
                     a call's name.

                     They are a separate array and not more `sets`, because a
                     transition task has no shape and no reach: folding them in
                     would mean a shell reading `shape` off something that has
                     none. `TransitionSet`'s own comment has the argument. */
                 + ",\"transitionSets\":"
                 + jsonArray (core::transitionSets(), [] (const TransitionSet& set)
                   {
                       return "{\"key\":" + quoted (set.key)
                            + ",\"name\":" + quoted (set.name)
                            + ",\"summary\":" + quoted (set.summary)
                            + ",\"style\":" + quoted (set.styleKey)
                            + ",\"pairs\":"
                            + jsonArray (set.pairs, [] (const TransitionTask& task)
                              {
                                  return "{\"from\":" + quoted (task.from.toString())
                                       + ",\"to\":" + quoted (task.to.toString()) + "}";
                              })
                            + "}";
                   })
                 /*  **And the scale sets ride here too**, for the reason the
                     transition sets do: this call answers "what can I
                     practise", and however many kinds of answer that has it is
                     still one question. A third array rather than more `sets`
                     again, because a scale task has no shape, no anchor and no
                     reach - four of `DrillTask`'s five fields - which is the
                     same argument `ScaleTask` makes for being its own type.

                     No reach is applied. A scale is one note at a time, so
                     there is nothing for a hand span to rule out and no
                     `outOfReach` to report. */
                 + ",\"scaleSets\":"
                 + jsonArray (core::scaleSets(), [] (const core::ScaleSet& set)
                   {
                       const auto* style = core::findScaleStyle (set.styleKey);

                       return "{\"key\":" + quoted (set.key)
                            + ",\"name\":" + quoted (set.name)
                            + ",\"summary\":" + quoted (set.summary)
                            + ",\"style\":" + quoted (set.styleKey)
                            + ",\"scales\":"
                            + jsonArray (set.scales, [style] (const core::ScaleTask& task)
                              {
                                  return scaleTaskJson (task, style);
                              })
                            + "}";
                   })
                 + "}");
}

std::string drillAttempt (const char* symbol, const char* shapeKey, const char* midiNotesCsv,
                          int allowExtraExtensions, int reachSemitones, int anchorNote)
{
    const auto chord = ChordSymbol::parse (symbol != nullptr ? symbol : "");

    if (! chord.has_value())
        return hold (jsonError (std::string ("Not a chord symbol: ")
                                + (symbol != nullptr ? symbol : "")));

    const auto shape = practiseTypeFor (shapeKey);

    /*  No shape, no drill - the one input here that is refused rather than
        defaulted. "Play a Gm11" has no honest answer on its own, which is why
        `DrillTask::shape` is not optional; picking one on the page's behalf
        would be the app inventing the exercise it then marks. */
    if (! shape.has_value())
        return hold (jsonError (std::string ("Not a voicing shape: ")
                                + (shapeKey != nullptr ? shapeKey : "")));

    const auto task = taskFrom (*chord, *shape, allowExtraExtensions, reachSemitones, anchorNote);
    const auto played = Voicing::fromNotes (parseNoteList (midiNotesCsv != nullptr ? midiNotesCsv : ""));
    const auto reading = core::readDrill (task, played);

    const auto labels = [] (const std::vector<std::string>& of)
    {
        return jsonArray (of, [] (const std::string& label) { return quoted (label); });
    };

    /*  `met` is on the wire although it is `spellsTheChord && isTheShape`,
        because the page asks that question on every attempt and a shell
        recomputing a verdict is a shell with an opinion about it. The two
        halves cross as well, since they fail for different reasons and a
        player needs to know which. */
    return hold ("{\"ok\":true,\"met\":" + std::string (reading.met() ? "true" : "false")
                 + ",\"spellsTheChord\":" + (reading.spellsTheChord ? "true" : "false")
                 + ",\"isTheShape\":" + (reading.isTheShape ? "true" : "false")
                 + ",\"asked\":" + quoted (chord->toString())
                 + ",\"shape\":" + quoted (practiseTypeKey (task.shape))
                 + ",\"shapeName\":" + quoted (voicingTypeName (task.shape))
                 + ",\"reach\":" + std::to_string (task.reachSemitones)
                 + ",\"played\":" + quoted (reading.played)
                 + ",\"notes\":" + quoted (played.describe())
                 + ",\"summary\":" + quoted (reading.summary)
                 + ",\"score\":" + std::to_string (reading.score)
                 + ",\"said\":" + labels (reading.said)
                 + ",\"missing\":" + labels (reading.missing)
                 + ",\"extra\":" + labels (reading.extra)
                 + ",\"outside\":" + jsonArray (reading.outside, [] (int note)
                                                { return std::to_string (note); })
                 + ",\"examples\":" + jsonArray (reading.examples, voicingJson)
                 + "}");
}

std::string drillHints (const char* symbol, const char* shapeKey, const char* previousNotesCsv,
                        int allowExtraExtensions, int reachSemitones, int anchorNote, int most)
{
    const auto chord = ChordSymbol::parse (symbol != nullptr ? symbol : "");

    if (! chord.has_value())
        return hold (jsonError (std::string ("Not a chord symbol: ")
                                + (symbol != nullptr ? symbol : "")));

    const auto shape = practiseTypeFor (shapeKey);

    if (! shape.has_value())
        return hold (jsonError (std::string ("Not a voicing shape: ")
                                + (shapeKey != nullptr ? shapeKey : "")));

    const auto task = taskFrom (*chord, *shape, allowExtraExtensions, reachSemitones, anchorNote);
    const auto wanted = most > 0 ? std::min (most, 24) : 6;
    const auto previous = parseNoteList (previousNotesCsv != nullptr ? previousNotesCsv : "");

    const auto found = core::drillExamples (task, wanted, previous);

    /*  An empty list is a real answer and the page should say it plainly:
        nothing inside this reach, in this shape, satisfies this chord. It is
        also the answer `canBePlayed` would have given before the task was
        offered, so a shell seeing it on a task the menu handed over has found
        a disagreement worth reporting rather than an empty hint. */
    return hold ("{\"ok\":true,\"asked\":" + quoted (chord->toString())
                 + ",\"shape\":" + quoted (practiseTypeKey (task.shape))
                 + ",\"reach\":" + std::to_string (task.reachSemitones)
                 + ",\"voicings\":" + jsonArray (found, [] (const DrillHint& hint)
                   {
                       auto json = voicingJson (hint.voicing);

                       /*  A hint with somebody behind it says so, and one
                           without does not apologise: the search is where the
                           coverage is. The keys are absent rather than empty
                           when there is nobody, which is what lets a page
                           feature-detect the credit on the data - the call's
                           own name has not changed. */
                       if (hint.named != nullptr)
                           json.insert (json.size() - 1,
                                        ",\"name\":" + quoted (hint.named->name)
                                        + ",\"attribution\":" + quoted (hint.named->attribution)
                                        + ",\"credit\":" + quoted (hint.named->source)
                                        + ",\"solidity\":"
                                        + quoted (core::voicingSourceName (hint.named->solidity))
                                        + ",\"about\":" + quoted (hint.named->summary));

                       return json;
                   }) + "}");
}

std::string drillTransitions (const char* fromSymbol, const char* toSymbol, const char* styleKey)
{
    const auto from = ChordSymbol::parse (fromSymbol != nullptr ? fromSymbol : "");
    const auto to = ChordSymbol::parse (toSymbol != nullptr ? toSymbol : "");

    /*  Both chords are refused rather than defaulted, for the reason
        `drillAttempt` refuses a shape: "what goes before Cmaj7" has an answer,
        but "what goes between nothing and nothing" does not, and inventing
        either end would be the app making up the exercise it then teaches.
    */
    if (! from.has_value())
        return hold (jsonError (std::string ("Not a chord symbol: ")
                                + (fromSymbol != nullptr ? fromSymbol : "")));

    if (! to.has_value())
        return hold (jsonError (std::string ("Not a chord symbol: ")
                                + (toSymbol != nullptr ? toSymbol : "")));

    /*  `styleFrom` answers "all" and anything it has never heard of with
        nothing at all, which `transitionsBetween` reads as no filter. A key
        from a newer page therefore widens the list rather than emptying it -
        the rule the reharmoniser's own style menu already follows.
    */
    const auto style = core::styleFrom (styleKey != nullptr ? styleKey : "");
    const auto transitions = core::transitionsBetween (*from, *to, style);

    return hold ("{\"ok\":true,\"from\":" + quoted (from->toString())
                 + ",\"to\":" + quoted (to->toString())
                 + ",\"transitions\":"
                 + jsonArray (transitions, transitionJson) + "}");
}

std::string drillTransitionAttempt (const char* fromSymbol, const char* toSymbol,
                                    const char* styleKey, const char* playedSequence)
{
    const auto from = ChordSymbol::parse (fromSymbol != nullptr ? fromSymbol : "");
    const auto to = ChordSymbol::parse (toSymbol != nullptr ? toSymbol : "");

    if (! from.has_value())
        return hold (jsonError (std::string ("Not a chord symbol: ")
                                + (fromSymbol != nullptr ? fromSymbol : "")));

    if (! to.has_value())
        return hold (jsonError (std::string ("Not a chord symbol: ")
                                + (toSymbol != nullptr ? toSymbol : "")));

    const auto style = core::styleFrom (styleKey != nullptr ? styleKey : "");
    const auto played = parseVoicingSequence (playedSequence != nullptr ? playedSequence : "");
    const auto reading = core::recogniseTransition (*from, *to, played, style);

    /*  `recognised` and `named` are both on the wire although each is derivable
        from the array's length, for the reason `drillAttempt` puts `met` there:
        the page asks these on every attempt, and a shell recomputing a verdict
        is a shell with an opinion about it.

        **There is no score here and there must not be one.** A number needs a
        standard the player chose, and a style key is a filter on a vocabulary
        rather than a standard that states anything measurable. This is a
        naming, like `saysTheChord`.
    */
    return hold ("{\"ok\":true,\"from\":" + quoted (from->toString())
                 + ",\"to\":" + quoted (to->toString())
                 + ",\"chordsPlayed\":" + std::to_string (played.size())
                 + ",\"recognised\":" + (reading.recognised() ? "true" : "false")
                 + ",\"named\":" + (reading.named() ? "true" : "false")
                 /*  The one thing a shell may say when it cannot name the
                     device - see `TransitionReading`. */
                 + ",\"dominantArrived\":" + (reading.allLeadWithADominant ? "true" : "false")
                 + ",\"nearMiss\":" + quoted (reading.nearMiss)
                 + ",\"couldBe\":" + jsonArray (reading.couldBe, transitionJson) + "}");
}

/*  **One call, and it is both the mark and the answer.** Handed an empty run it
    comes back with every acceptable scale and `expectedNext` set to their
    tonics, which is exactly what *show me one* needs - so there is no second
    export and the hint cannot drift from the mark. That is the property `meets`
    already has in `Drill.h`, arrived at the same way.

    **No score, and there must not be one.** A task names a scale, so the notes
    are a standard the player chose and an accept is honest; nothing here states
    anything measurable about *how* it was played, so there is no number for one.
    `degreesPlayed` is a count of positions matched, which is the same kind of
    thing as `chordsPlayed` on the transition call.
*/
std::string drillScaleAttempt (const char* scaleName, int tonic, const char* chordSymbol,
                               const char* directionKey, const char* styleKey,
                               const char* playedMidiCsv)
{
    ScaleTask task;
    task.direction = scaleDirectionFrom (directionKey != nullptr ? directionKey : "");

    const std::string definitionName = scaleName != nullptr ? scaleName : "";
    const std::string symbol = chordSymbol != nullptr ? chordSymbol : "";

    /*  Exactly one prompt, refused rather than defaulted - the reason
        `drillTransitions` refuses a missing chord: "play a scale" with nothing
        said about which has no answer, and picking one would be the app making
        up the exercise it then marks.
    */
    if (! definitionName.empty())
    {
        const auto* definition = findScaleDefinition (definitionName);

        if (definition == nullptr)
            return hold (jsonError ("Not a scale: " + definitionName));

        task.scale = Scale { definition, toPitchClass (tonic) };
    }
    else if (! symbol.empty())
    {
        const auto chord = ChordSymbol::parse (symbol);

        if (! chord.has_value())
            return hold (jsonError ("Not a chord symbol: " + symbol));

        task.chord = chord;
    }
    else
    {
        return hold (jsonError ("A scale drill needs a scale or a chord to ask about"));
    }

    /*  An unknown style key widens rather than empties, which `findScaleStyle`
        does by returning null and `acceptableScalesFor` reads as no filter -
        the rule every other style menu on this wire follows.
    */
    const auto* style = findScaleStyle (styleKey != nullptr ? styleKey : "");
    const auto acceptable = acceptableScalesFor (task, style);
    const auto played = parseNoteList (playedMidiCsv != nullptr ? playedMidiCsv : "");
    const auto reading = readScaleAttempt (acceptable, played, task.direction);

    /*  **Asked, not sniffed.** This used to read `prompt().find('#')`, which is
        a guess about a display string; `ChordSymbol::accidental()` is the thing
        `toString` itself uses, so a chord spells its scales the way the player
        wrote it. A named-scale task has no chord and states no preference -
        its own spelling already governs, and a seven-note scale would ignore
        one anyway. */
    const auto preferred = task.chord.has_value()
                             ? std::optional<Accidental> (task.chord->accidental())
                             : std::optional<Accidental>();

    /*  The scale every note is named against: the one the reading leads with,
        which is what the sentence is about. A note is spelled by the scale it
        is being read against rather than by an accidental picked for the whole
        reply - see `Scale::spell`. */
    const Scale* against = ! reading.couldBe.empty() ? &reading.couldBe.front()
                         : (! acceptable.empty() ? &acceptable.front() : nullptr);

    const auto direction = task.direction;

    return hold ("{\"ok\":true,\"prompt\":" + quoted (task.prompt())
                 + ",\"direction\":" + quoted (scaleDirectionKey (direction))
                 + ",\"directionName\":" + quoted (scaleDirectionName (direction))
                 + ",\"notesPlayed\":" + std::to_string (played.size())
                 + ",\"degreesPlayed\":" + std::to_string (reading.degreesPlayed)
                 /*  **`complete` is reaching the end and `played` is the
                     accept**, and they are deliberately two keys rather than
                     one. A run that got through the shape with a wrong note in
                     it is worth telling a player about - it is further than
                     nothing - but it is not a performance of the scale, so the
                     shell must have both to say so without implying a pass. */
                 + ",\"complete\":" + (reading.complete ? "true" : "false")
                 + ",\"played\":" + (reading.played() ? "true" : "false")
                 + ",\"clean\":" + (reading.clean() ? "true" : "false")
                 + ",\"following\":" + (reading.following() ? "true" : "false")
                 + ",\"named\":" + (reading.named() ? "true" : "false")
                 /*  Every slip, not a count: the page marks the notes in the
                     run it drew, so it needs their indices, and the count is
                     the array's length. Bounded by the run the shell itself
                     sent, so there is nothing here to cap.

                     `inTheScale` is what lets a shell say *the right notes, out
                     of order* instead of *that note is not in this scale* -
                     `Scale::contains`' answer, carried rather than recomputed. */
                 + ",\"slips\":" + jsonArray (reading.slips,
                                              [against, preferred] (const ScaleSlip& slip)
                   {
                       /*  **The played note is named against the note it was
                           played instead of**, which is what makes a raised 4th
                           read `F#` rather than `Gb`: it is spelled from the F
                           the cycle wanted, not from an accidental chosen for
                           the whole reply. */
                       const auto playedName = against != nullptr
                           ? against->spell (slip.played, slip.expected)
                           : pitchClassName (slip.played,
                                             preferred.value_or (Accidental::flats));

                       const auto expectedName = against != nullptr
                           ? against->spell (slip.expected)
                           : pitchClassName (slip.expected,
                                             preferred.value_or (Accidental::flats));

                       return "{\"at\":" + std::to_string (slip.at)
                            + ",\"played\":" + std::to_string (slip.played)
                            + ",\"expected\":" + std::to_string (slip.expected)
                            + ",\"playedName\":" + quoted (playedName)
                            + ",\"expectedName\":" + quoted (expectedName)
                            + ",\"inTheScale\":" + (slip.inTheScale ? "true" : "false")
                            + "}";
                   })
                 + ",\"expectedNext\":" + jsonArray (reading.expectedNext,
                                                     [] (PitchClass pitchClass)
                   {
                       return std::to_string (pitchClass);
                   })
                 /*  Spelled by the scale rather than by a bare pitch class, so
                     the 6th of F# Locrian natural 2 comes back as `G#` and not
                     as the `Ab` a pitch-class name gives it. */
                 + ",\"expectedNames\":" + jsonArray (reading.expectedNext,
                                                      [against, preferred] (PitchClass pitchClass)
                   {
                       return quoted (against != nullptr
                                        ? against->spell (pitchClass)
                                        : pitchClassName (pitchClass,
                                                          preferred.value_or (Accidental::flats)));
                   })
                 /*  **Never trimmed to one.** Several scales genuinely fit a
                     chord, and until a run has gone far enough several still
                     follow it - `ScaleReading`'s own rule. */
                 + ",\"couldBe\":" + jsonArray (reading.couldBe,
                                                [preferred, direction] (const Scale& scale)
                   {
                       return scaleJson (scale, preferred, direction);
                   })
                 + ",\"offered\":" + std::to_string (acceptable.size()) + "}");
}

} // namespace jazz::api

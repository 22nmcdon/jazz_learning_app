#pragma once

#include <string>

namespace jazz::api
{

/** The engine's answers, as JSON - the one wire format both shells read.

    Every call takes plain strings and returns a JSON object as a std::string.
    On failure the object is {"ok":false,"error":"..."} rather than an
    exception or an empty string, so a caller in either shell can report what
    went wrong without knowing any C++ types.

    Nothing here decides any theory; it asks the Core Engine and writes down
    what it said. A shell adds a transport for these - Emscripten exports for
    the browser, JUCE native functions for the app - never a rule.
*/
std::string parseChart (const char* progressionText);
std::string scalesForChord (const char* symbol, const char* style);
std::string reharmonise (const char* progressionText, int measureIndex, int includeAdvanced, int includeRisky,
                         const char* styleKey);

/** Every reharmonisation vocabulary the engine offers, in menu order.

    The shells build their picker from this rather than holding a list of their
    own - which substitutions belong together is theory, and a second copy of it
    in a page is a second copy that goes stale.

    The first row is `all`, which filters nothing. It is in the engine's list
    rather than prepended by a shell, so there is one menu and one owner of it.
*/
std::string reharmStyles();

/** A played voicing read as a shape, and the quality of the chord it sits on.

    What a personal voicing library saves. The answer carries `qualities` -
    every key the engine uses - alongside the one this chord has, so a shell
    validating something out of its own store does not hold a list of eight.
    `compStyles()` sends the feels the same way and for the same reason.

    With no notes it answers the chord alone, which is what a page asks when it
    wants to know which saved shapes belong on the bar it just moved to.
*/
std::string voicingShape (const char* symbol, const char* midiNotesCsv);

/** A saved shape put back on a chord, in the register it was saved in. */
std::string voicingFromShape (const char* symbol, const char* offsetsCsv, int anchorNote);
/** A played voicing read against the chord the chart says.

    @param allowExtraExtensions  let a tension the symbol does not name count
                 as good colour - the chart's unwritten C13 under a written C7.
                 Zero reads the symbol as written, which is what chord practice
                 sends by default: somebody practising the chord in front of
                 them wants to be told when they played a different one. One
                 direction only; it never lets a voicing with *less* in it
                 pass, and a note outside the chord's scale is a problem in
                 either setting.

                 **The strict reading also narrows the examples**, because a
                 reading that suggested what it would reject would be the app
                 contradicting itself on one screen. Nothing surviving is the
                 honest answer and comes back as an empty list.

                 This is a new argument on a call whose *name* has not changed,
                 so the boot check cannot see it - an older engine ignores it
                 and reads permissively, which is what it always did.
    @param reachSemitones  the hand the verdict is about, clamped by
                 `reachFrom`; zero means the one the engine assumes.

                 **"That is two hands" is a fact about notes and a hand**, and
                 three of the shapes this names are named for how many hands
                 they take. The reach reached `classify` through a `DrillTask`
                 long before it reached here, so a drill said "two hands" about
                 the player's hands while the chart beside it said the same
                 words about an assumed ninth.

                 The boot check cannot see a new argument, and cannot see that
                 this call's *answer* now depends on one either - so the page
                 feature-detects the reach on the data, as the rule for a
                 change that adds no call requires. What an older **wasm**
                 engine does with a fifth argument was not tested here (this
                 container has no Emscripten), so the page treats a failed
                 probe and a ninth-shaped answer the same way: it withdraws
                 the claim its reach note makes. In the app it is an ordinary
                 defaulted argument and an older build simply reads for the
                 ninth.
*/
std::string analyseVoicing (const char* symbol, const char* midiNotesCsv, const char* practiseStyle,
                            int allowExtraExtensions, int reachSemitones = 0);
std::string importIRealPro (const char* text);

/** Writes the chart back out as an iReal Pro link.

    @param beats,beatUnit  the metre, because a progression text has none and
                 the chart this rebuilds would otherwise open in four. The
                 readers have always brought a time signature in; until this
                 was on the wire a waltz went out in four, which is the one way
                 a chart that left the engine and came back was not the chart
                 that left. Zero or less means "whatever the text implies",
                 which is what a shell that does not know its metre should
                 send and what an older one effectively sent.
*/
std::string exportIRealPro (const char* progressionText, const char* title, const char* composer,
                            const char* style, int beats, int beatUnit);
std::string chartFromPage (const char* tabSeparatedItems);
std::string reharmPlans (const char* progressionText);

/** Where @p symbol's guide tones are for a hand already holding @p midiNotesCsv.

    The 3rd and the 7th are what carry a progression - a chart is two lines
    moving a semitone at a time with the roots underneath - and that is the one
    thing a chord chart cannot show you. What a player needs to know about them
    is not where they are in the abstract but where they are *for the hand they
    have got*, which is why the notes go over with the chord: the answer for a
    rootless left hand at the bottom of the keyboard is an octave away from the
    answer for two hands in the middle of it, and both are right.

    Empty tones for an empty hand. See `core::voiceGuideTones`.
*/
std::string voicedGuideTones (const char* symbol, const char* midiNotesCsv);
std::string identifyChord (const char* midiNotesCsv);
std::string recogniseSubstitution (const char* progressionText, int measureIndex, const char* midiNotesCsv, int includeAdvanced);
std::string idiomaticVoicings (const char* symbol, int anchorNote, const char* practiseStyle, int rich);

/** The two-handed voicing a comping piano plays for @p symbol, having just
    played @p previousNotesCsv (empty for the first chord of a tune). */
std::string compingVoicing (const char* symbol, const char* previousNotesCsv);

/** Every comping style the engine knows, for a shell to build a menu from.

    Each one carries its whole self - the figure included - so a shell can
    draw a style and hand an edited one back. That is not a second opinion
    about placement: `compHit` and `compTake` still answer whether a hit is in
    style, and still nothing else does.

    Two fields are for a shell that stores a style rather than shows it.
    `ticksPerBeat` is the grid its ticks are counted on, so a stored style can
    tell that the grid itself moved rather than trusting a version number
    somebody has to remember to raise. `reference` is the same style as one
    line of text, ready to pass straight back as the @c styleRef below.
*/
std::string compStyles();

/** How the three calls below name a comping style.

    Either a **key** out of `compStyles()` - "charleston" - or a **description**
    of a style the engine has never seen, which is the string `compStyles()`
    hands back as `reference`:

    @verbatim
    custom:<feel>|<fewest>|<most>|<lowest>|<highest>|<variation>|<heldFor>|<slots>
        <slots> := <slot> (";" <slot>)*
        <slot>  := <beat>:<tick>:<weight>:<anticipates>:<heldFor>
    @endverbatim

    Flat text, not JSON, because that is the direction this wire runs: results
    are JSON because encoding them is the shell's business, inputs are
    delimited text because the engine has no JSON reader and must not grow one.

    `<feel>` is the word `compStyles()` writes ("eighths", "eighth-note
    triplets"). `<anticipates>` is 0 or 1, the way every other boolean on this
    wire crosses. An **empty** `<beat>` means *every* beat, which is how four
    to the bar is one slot rather than four; a negative one counts back from
    the end of the bar, which is what keeps "the and of the last beat" the
    same idea in three as in four. A `<heldFor>` of 0 on a slot means "ask the
    style". No key, name or summary: the engine needs none of the three to
    plan or to grade, so the grammar has no free text in it and needs no
    quoting. What a player calls their own style is the shell's business.

    **The two halves fail differently, on purpose.** An unknown *key* falls
    back to the first style, which is a promise `compStyleFor` makes: a shell
    asking for a style that has since been renamed should get comping in some
    style rather than silence. A malformed *description* is an error, because
    that is a broken message rather than a renamed style - falling back would
    comp four to the bar underneath someone who had just written their own
    figure, which is working-looking, wrong, and impossible to notice.
*/

/** What a comper plays over a range of bars, in a style, reproducibly.

    Positions come back as beat and tick, never as times: the shell owns the
    clock and turns one into the other.
*/
std::string compPlan (const char* progressionText, const char* styleRef,
                      int fromBar, int toBar, int seed);

/** A walking bass line over a range of bars, one note to the beat. Positions
    come back the same way a comp plan's do: a beat and a tick, never a time. */
std::string walkingBass (const char* progressionText, int fromBar, int toBar, int seed);

/** A line to play back, over the bars asked for.

    The counterpart to `walkingBass` one register up, and the thing solo
    practice could never do: read a line, yes - write one, no.

    `chosenScale` and `scaleStyle` are the same two a take is set up with
    (`soloSetBar`), and passing what the take will read against is what keeps
    the line's own colours and the reading's the same. A note comes back with
    the colour `LineAnalyzer` will give it, which is what lets a shell draw a
    written line in the same ink as a played one.

    **A line says what it drew on.** Part of it is quoted from a catalogue of
    documented devices rather than generated note by note, so each note carries
    the `lick` it came from (empty when generated) and the reply carries a
    `licks` array naming each one once - its name, who to credit, how solid the
    credit is, and how many notes it contributed. A shell can then say "that
    was the Barry Harris line" without holding a copy of the catalogue to look
    it up in, which is the drift `scaleStyles()` is on this wire to prevent.

    **This call gained no new name, so the boot check cannot see the change** -
    it tests that a call exists, never what shape its answer has. A shell that
    wants the attribution must therefore **feature-detect on the data**: offer
    it when the reply carries `licks`, exactly as the comping-style editor is
    offered only when `compStyles()`' answer carries a style's `slots`. An
    older cached engine simply sends no such key, and a page that checked for a
    name instead would show an empty credit line.

    A note also carries its `length` in ticks. A generated note is one step of
    the style's grid; a quoted one is the source's own rhythm, which is at
    least half of what makes a lick that lick.
*/
std::string improvisedLine (const char* progressionText, int fromBar, int toBar,
                            const char* chosenScale, const char* lineStyle, int seed);

/** One chord the player comped, read against the style they chose.

    Stateless, and on purpose. A comping hit has no window over it the way a
    solo note does - its slot, its register and what its notes said are all
    settled the instant it is struck, and nothing played afterwards revises any
    of them. So there is nothing here for a memory to hold, and the solo take
    stays the one stateful corner of this API.

    What that leaves the shell is a record of what was *played* - a bar, a
    position and some notes - which is the same class of thing as a list of held
    notes. Every verdict still comes from here.

    @param beat  negative when the shell has no clock and cannot say where the
                 hit fell, exactly as `soloPlayNote` means it. The notes and the
                 register still read; the placing does not.
    @param hitsAlreadyInBar  how many chords are already in this bar. A count,
                 not a judgement - the style decides what it means.
*/
std::string compHit (const char* progressionText, const char* styleRef,
                     int measureIndex, int beat, int tick,
                     const char* midiNotesCsv, int hitsAlreadyInBar);

/** A stretch of comping, read back against the style it was played in.

    @param hitsText  the hits, as "bar:beat:tick:note,note,note", separated by
                     ';' - one string because that is what this wire carries. A
                     beat of -1 is a hit with no clock behind it.
    @param fromBar,toBar  the bars the take covered, silent ones included: a bar
                     with no hits leaves no trace in @p hitsText, and a bar left
                     empty is exactly what a dense style's density reading is
                     about. A bar the take stopped part-way through belongs
                     outside this range.
*/
std::string compTake (const char* progressionText, const char* styleRef,
                      int fromBar, int toBar, const char* hitsText);

//==============================================================================
/** Solo practice: reading a line rather than a chord.

    These four are the one stateful corner of this API, and deliberately so. A
    take is a stream with a beginning and an end, and the alternative - having
    the shell send every note played so far on each new note - puts the take in
    the UI, which is where theory is not allowed to live. So the engine holds
    it: one `LineAnalyzer` for the one player this process has.

    Between them they are the whole of the mode:

      soloStartTake   arm. Anything from a previous take is dropped.
      soloSetBar      the bar being soloed over, and the scale to read against.
                      Called on arming and again on every move. Moving during a
                      take does not end it.
      soloPlayNote    one note, and whether it was struck with the one before
                      it - which is how a chord reaches the engine, one call
                      per note and no waiting for the rest of it. Read back
                      whether a take is running or not; counted only when one
                      is.
      soloEndTake     disarm, and hand back the take to read - including,
                      when the shell names a line style, where the take put
                      its notes against that style's own grid.

    A bar's own numbers come back from `soloSetBar`, because clicking a bar is
    how you ask for them.
*/
/** Every soloing vocabulary the engine offers, in menu order.

    The shells build their picker from this rather than holding a list of their
    own: which scales belong together is theory, and a second copy of it in a
    page is a second copy that goes stale.
*/
/** The grooves a tune can be played with, and the one this chart asks for.

    `forThisChart` is the key `grooveForStyleWord` reads out of the chart's
    style marking - "Medium Swing" gives swing, anything unrecognised gives
    even. A shell re-asks when the chart changes; the catalogue itself does not.

    A groove's `upbeatWhenSlow`/`upbeatWhenFast` are fractions of a beat, and
    the only non-integers on this wire. They say where a shell should *play* an
    upbeat eighth, never where the engine wrote one - the engine writes tick 12
    and always will.
*/
std::string grooves (const char* chartStyle);

/** The line styles a solo can be written and read in.

    The menu a shell builds its picker from, and - because a line style
    carries the scale vocabulary it draws on - the thing that replaced asking
    for a scale style separately. The bar dialog is still *read against* a
    scale style, but it sends a key into the engine rather than fetching the
    catalogue: `scalesForChord` resolves it there.
*/
std::string lineStyles();

/** Every scale style there is.

    **Not on the wire**, and that is the correction rather than an omission.
    It was exported and listed among the calls the page checks for at boot,
    and no shell has called it since a line style absorbed the scale style -
    a name in that list the page never asks for is the same shape of lie as an
    enum value no record carries. It is kept here because the catalogue is the
    engine's to state and a shell that wants the list should get it from here
    rather than keep a copy; re-exporting is three lines in
    `JazzWebBindings.cpp`, `build.sh` and `ENGINE_CALLS`.
*/
std::string scaleStyles();

std::string soloStartTake();

/** Moves the take to a bar and says what harmony is on it.

    @param symbol  the bar's chords, as `C6:0|A7:2` - each one a symbol, a
                   colon and the beat it arrives on, in order. A bare `Dm7` is
                   one chord from beat 0, which is every ordinary bar and is
                   what this argument used to be, so a shell that knows
                   nothing about the grammar still works.

                   Flat delimited text rather than JSON for the reason every
                   input on this wire is: the engine has no JSON reader and
                   must not grow one. `parseNoteList`, `readHit` and a
                   described comping style are the precedent.

                   **A bar with two chords is why this is not one symbol.**
                   `| C6 A7 |` is the last bar of a thousand standards, and a
                   take told only `C6` reads the notes from beat three on
                   against the wrong chord. Which chord a note is read against
                   needs the note's own position, so with no clock running the
                   bar's first chord is used - see `LineAnalyzer::setTarget`.

    The reply carries `"chords"`, how many the engine took. A shell can read
    that to tell this engine from one that only understands a bare symbol:
    an older one answers a delimited bar with `ok:false` naming the text it
    could not parse, which is the data to feature-detect on, since the call's
    *name* has not changed and the page's boot check cannot see this.
*/
std::string soloSetBar (int measureIndex, const char* symbol, const char* chosenScale,
                        const char* style, int beatsPerBar = 4);
/** @param beat  negative when the shell has no clock and cannot say where
                  the note fell - which is not the same as the downbeat. */
std::string soloPlayNote (int midiNote, int beat = -1, int tick = 0, int withPrevious = 0);
/** @param lineStyle  the `LineStyleDefinition::key` the player chose, which
                      is what the take's placement is read against. Empty, and
                      no placement comes back at all - not a nought, and not a
                      reading against whichever style happens to be first. A
                      number needs a standard the player picked; see
                      `LinePlacement.h`. */
std::string soloEndTake (const char* lineStyle = "");

/*  A practice record, read back.

    The engine gains no memory here and no clock. A history is data the shell
    hands over on every call - the way a chart's progression text is, and the way
    a comping style described rather than named is - and `today` is a number the
    shell computed from its own clock, like a `BarPosition`. Nothing is stored
    between calls, so both of these stay as testable as everything else here.

    The history crosses as **flat delimited text**, which is the direction this
    wire has always run: results are JSON because encoding them is the shell's
    business, inputs are text because the engine has no JSON reader and must not
    grow one. Five delimiters, none of which can occur inside a number, so the
    grammar needs no escaping and carries no free text at all:

    @verbatim
      <history> := <take> { "~" <take> }
      <take>    := <head> "|" [ <bars> ]
      <head>    := day : mode : tune : seconds : qualities : roots
                     : chordTones : scaleTones : approachTones : unresolved : outside
                     : leaps : leapsResolved : chordsPlayed
                     : onFigure : idiomatic : pushed : offStyle
      <bars>    := <bar> { ";" <bar> }
      <bar>     := index , chordTones , scaleTones , approachTones , unresolved , outside
    @endverbatim

    `mode` is 0 for soloing and 1 for comping. `tune` is a **number**, which is
    what keeps this free of quoting: what a player calls a tune is the page's
    business, exactly as what they call their own comping style is. `qualities`
    and `roots` are the bitmasks `jazz::core::qualityBit` and `rootBit` build,
    and a shell gets them from a take rather than working them out - which
    quality a symbol is is theory, and theory is the engine's.

    An empty history is a record with nothing in it, which is what a first visit
    hands over and is not an error. Anything else that does not parse **is** one:
    a shell's bug must not read back as a player who has not practised.

    Neither answer carries a score, and that is the point rather than an
    oversight. `LineStats::score()` calls itself a reading of a bar and not a
    grade for a player; the same number summed over weeks and drawn as a line is
    exactly the grade it refuses to be. The counts cross, the mark does not.
*/
std::string practiceReading (const char* history, int today);

/** One tune, read across every take over it.

    @param history  this tune's takes only. Filtering is the shell's job, since
                    a shell already knows which tune is which and an engine
                    given the whole record plus a tune number would be an engine
                    that had to be told what a tune is.
*/
std::string tuneProgress (const char* progressionText, const char* history, int today);

//==============================================================================
/*  Drills: practising a chord away from any chart.

    The app's other question. A chart asks "what would you play here"; a drill
    asks "play an Fm11 as a rootless left hand" - which is most of what
    practice actually is, and is the part that is decidable rather than a
    matter of taste. `docs/DRILLS.md` has the argument; `jazz/core/Drill.h` has
    the rule.

    Stateless, all three of them. A drill has nothing for a memory to hold: the
    task is in the question and the verdict is settled by the notes, so the solo
    take stays the one stateful corner of this API.

    @param reachSemitones  how far the player's hand stretches. Zero or less
                 means the hand the engine assumes (a 9th), which is what a
                 shell with no such setting sends. It is **clamped** to
                 something playable rather than refused - a preference with no
                 wrong answer, unlike a tick off the wire.
*/

/** Every drill set, with the tasks a hand of this size can actually play.

    A task left out is one no voicing within the reach satisfies, and leaving it
    out is the point: an exercise that cannot be done teaches a player that they
    cannot play. Each set carries `outOfReach`, how many of its tasks were
    dropped, so a shell can say why a set looks short instead of quietly
    showing a shorter one. A set whose every task was dropped still comes back,
    empty, because a menu wants to know the set exists and is out of reach.

    Each task carries its `shape` as the same key `drillAttempt` takes back, so
    a page never holds its own table of shape names - the drift every catalogue
    on this wire exists to prevent.
*/
std::string drillSets (int reachSemitones);

/** One attempt at one task.

    `met` is `spellsTheChord && isTheShape`, and all three cross because the two
    halves fail for different reasons: the notes can spell the chord in the
    wrong shape, or be the right shape and not spell the chord. `played` is what
    `ChordIdentifier` makes of the notes on their own - the player's own answer,
    before anything is said about what was wanted.

    @param shapeKey  one of `drillSets()`' task shapes. Unlike every other
                 input here it is **refused** rather than defaulted when it
                 names no shape: "play a Gm11" has no honest answer on its own,
                 so choosing a shape on the page's behalf would be the app
                 inventing the exercise it then marks.
    @param allowExtraExtensions  let tensions the symbol does not name count
                 anyway - the chart's unwritten C13 under a written C7. One
                 direction only: it never lets a chord with *less* in it pass.
*/
std::string drillAttempt (const char* symbol, const char* shapeKey, const char* midiNotesCsv,
                          int allowExtraExtensions, int reachSemitones, int anchorNote);

/** Voicings that would meet the task, best first - what "show me one" answers.

    Searched rather than looked up, which is the difference that matters:
    `idiomaticVoicings` has no 11th slot in any of its patterns, so it cannot
    offer an Fm11 with an 11th in it, and half of what it does offer fails a
    strict drill. These are filtered through the same rule the attempt is
    marked by, so the app cannot hand over a voicing and then mark it wrong.

    @param previousNotesCsv  the hand the player is coming from, when there is
                 one. Ranks by how little the hand moves, per voice.

    An empty `voicings` is a real answer - nothing in this reach, in this shape,
    satisfies this chord - and on a task `drillSets()` offered it is a
    disagreement worth reporting rather than an empty hint.
*/
std::string drillHints (const char* symbol, const char* shapeKey, const char* previousNotesCsv,
                        int allowExtraExtensions, int reachSemitones, int anchorNote, int most);

/** Every way of getting from one chord to another, as JSON.

    The drill frame's other question. The three calls above ask *play this
    chord in this shape*; this one asks **what goes between these two chords** -
    and the answer is a list to read rather than a verdict, because nothing here
    marks anything. See `docs/research/TRANSITIONS.md` for why the marking half
    is not simply the inverse of this one.

    @param fromSymbol  the chord being left. Several devices never consult it,
                 which is the research's own headline finding, but it is not
                 optional: the diminished passing chord is built from *its* root,
                 and nothing is offered twice when it is already there.
    @param toSymbol    the chord being reached.
    @param styleKey    a `reharmStyles()` key. **An unknown key widens rather
                 than empties**, the same way `Reharmonizer::Options::style`
                 treats one - so "all", and anything a newer page sends, gets
                 every device. This is deliberately the reharmoniser's style
                 list and not a second one.

    Each transition carries the chords it **inserts between** the two, which is
    an array and not a chord: a count of zero is a real answer, and the count is
    also what answers a player's *one chord or two* question. `voiceLeadingCost`
    is measured from the last insert into the target, never claimed by a device,
    for the reason `VoiceLeadingVerdict` already gives about smoothness being a
    fact about an instance.
*/
std::string drillTransitions (const char* fromSymbol, const char* toSymbol, const char* styleKey);

/** What the player put in the gap, named - as JSON.

    The marking half, and it is a **naming rather than a score**: a number needs
    a standard the player chose, and a style key is a filter on a vocabulary
    rather than a standard that states anything measurable. `saysTheChord` is
    the precedent, and the docs already say that is not a pass mark.

    @param playedSequence  the voicings put between the two chords, as flat
                 text - pipes between chords, commas within one:
                 `"58,62,65|60,64,67"`. Empty is a real answer rather than an
                 error, because *go straight there* is a device. **Which notes
                 belong to which chord is decided before this call**: segmenting
                 a performance is a judgement about *when*, and the engine has
                 no clock.

    `couldBe` is a **list and may hold several**, which is the point rather than
    a convenience. Some collisions cannot be resolved from the notes at all -
    the 3rd and b7 of the dominant a fifth above the target are the same two
    pitch classes as those of the dominant a semitone above it, for every
    target - so `named` is false and `dominantArrived` is what a shell may say
    instead. Picking one would be guessing, which is what `docs/HANDOFF.md`
    records `recogniseSubstitution` doing today.

    `nearMiss` is filled **only** when `couldBe` is empty. A voicing a semitone
    from one device is often exactly another device, so offering a near miss
    beside a match would correct a player who chose differently and correctly.
*/
std::string drillTransitionAttempt (const char* fromSymbol, const char* toSymbol,
                                    const char* styleKey, const char* playedSequence);

/** What a run of single notes read as, against the scale a drill asked for -
    as JSON. **Both the mark and the answer.**

    @param scaleName  a `scaleCatalogue()` definition name ("Dorian"), with
                 @p tonic as its pitch class. Empty to ask about @p chordSymbol
                 instead; **exactly one of the two**, which is `ScaleTask`'s own
                 rule, and neither is defaulted - "play a scale" with nothing
                 said about which has no answer.
    @param chordSymbol  a chord to find a scale for. Every scale the suggester
                 offers it passes, and the reading names the one that was
                 played.
    @param directionKey  "ascending", "descending" or "upanddown". The direction
                 is part of what was asked, so a task that asked for ascending
                 does not quietly accept a descending run.
    @param playedMidiCsv  every note struck since the attempt began, **in strike
                 order**, as `"62,64,65,67"`. Order is the whole point: D Dorian
                 and C Ionian are the same seven pitch classes, so a reading
                 that compared sets could not tell one mode from another.
                 Octaves are read and discarded - the same scale is the same
                 scale wherever the hand is.

    Handed an empty run it answers with every acceptable scale and
    `expectedNext` set to their tonics, which is what *show me one* needs. One
    call rather than two, so the scale the app shows you cannot differ from the
    one it marks you against.

    `couldBe` is a **list and may hold several**: until a run has gone far enough
    more than one scale still follows it, and on a chord-prompted task several
    fit for good. **There is no score**, for the reason
    `drillTransitionAttempt` gives - an accept is honest because the task named
    the scale, and nothing here states anything measurable about how it was
    played.

    **A wrong note does not end the run, and does not pass either.** It comes
    back in `slips` - where it was, what was struck, what the cycle still wants
    there, and whether the note is in the scale at all - and the cycle holds its
    position, so the next right note carries on and the player can finish the
    shape. `complete` can therefore arrive on a run that was not played
    cleanly, which is why **`played` is the accept and `complete` is not**: one
    says the shape was got through, the other says it was got through with only
    the right notes. A shell showing a tick reads `played`.
*/
std::string drillScaleAttempt (const char* scaleName, int tonic, const char* chordSymbol,
                               const char* directionKey, const char* styleKey,
                               const char* playedMidiCsv);

} // namespace jazz::api

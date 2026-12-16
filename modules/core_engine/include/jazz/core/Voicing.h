#pragma once

#include "jazz/core/ChordSymbol.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace jazz::core
{

/** A set of notes sounding together, however they were entered.

    Both the MIDI keyboard and the on-screen keyboard produce Voicings through
    VoicingCollector, so nothing downstream knows which one the player used.
*/
struct Voicing
{
    std::vector<int> midiNotes;  ///< sorted ascending, no duplicates

    static Voicing fromNotes (std::vector<int> notes);

    bool isEmpty() const noexcept    { return midiNotes.empty(); }
    std::size_t size() const noexcept { return midiNotes.size(); }

    int lowestNote() const;
    int highestNote() const;
    int spanInSemitones() const;

    std::uint16_t pitchClassMask() const;
    bool containsPitchClass (PitchClass pitchClass) const;

    /** The distinct pitch classes in the voicing, lowest note first. */
    std::vector<PitchClass> pitchClasses() const;

    /** MIDI notes sharing a pitch class with another note in the voicing. */
    std::vector<int> doubledNotes() const;

    /** "Eb3 G3 Bb3 D4" */
    std::string describe (Accidental accidental = Accidental::flats) const;
};

/** The hand every judgment in this engine assumed before one could be stated:
    a 9th, in semitones. A tenth is 16.

    Named once and shared, because it is the default in three places - the
    analyser's options, a drill's task and `VoicingSearch` - and three copies
    of a number is three chances to drift. A player's own reach replaces it;
    nothing reads differently until one is given.

    It is a **one-hand** span, which is the distinction `Voicing.cpp`'s
    `twoHandedReach` is on the other side of: that one is how wide a
    two-handed voicing is laid out, bounded by where the arms go rather than
    by how far a hand stretches, so it does not move with this. See
    `docs/DRILLS.md`.
*/
constexpr int oneHandByDefault = 14;

/** How a voicing is laid out on the keyboard. The analyser judges a voicing
    against the expectations of its own type: a rootless left-hand voicing is
    not missing its root, it is built that way.
*/
enum class VoicingType
{
    unknown,
    singleNote,
    shell,              ///< root + 3rd + 7th
    rootPosition,       ///< root in the bass, chord stacked above
    rootlessLeftHand,   ///< no root, one hand, below middle C
    twoHandedRootless,  ///< no root, spread across both hands
    solo,               ///< root and a partner in the left hand, colour in the right
    spread              ///< wide open voicing, root present
};

std::string voicingTypeName (VoicingType type);

/** How much colour a suggested voicing carries.

    The base shape of each type is the one it is defined by - a rootless left
    hand is 3-7-9 and 7-3-13, a two-handed voicing is 3-7 under 9-13. Asking for
    a rich voicing keeps that shape and opens it out with the tensions the symbol
    allows, which is where the alterations of a chord like G7alt actually sound.
*/
enum class VoicingDensity
{
    plain,
    rich
};

/** Builds idiomatic voicings for a chord - the "sentence starters" in the design
    doc, used both as suggestions and as the reference the analyser compares to.

    @param anchorNote  the lowest note the voicing may use. For a solo voicing
                       this is where the left hand starts, and it decides what
                       the left hand can safely play: see soloLeftHandPartner.
    @param reachSemitones  the hand these are for.

    **Why a generator needs to know the hand at all**, since a shape is a shape:
    because three of these shapes are named for how many hands they take, and
    `VoicingAnalyzer::classify` answers that question about the hand it is
    given. A two-handed rootless voicing built to sit a whole tone above the
    left hand spans about fifteen semitones, which is two hands for a ninth and
    **one** for a tenth - so for a player who declared a tenth the analyser read
    the generator's own two-handed voicing as a one-hand one. Measured, 15 of
    the 436 voicings this offers were marked the wrong shape at a declared 10th
    and 31 at a 12th, which is the app offering a voicing and then marking it
    wrong.

    So the shapes whose names are about hands are spaced to still read back as
    themselves for the hand asked about. It **defaults** to the one the engine
    has always assumed, and the band's unseeded `compingVoicing` does not pass
    one, so what a comper plays is unchanged - `Voicing.cpp`'s `twoHandedReach`
    is still a layout width and still does not move with the player.
*/
std::vector<Voicing> idiomaticVoicings (const ChordSymbol& chord,
                                        VoicingType type,
                                        int anchorNote = 53 /* F3 */,
                                        VoicingDensity density = VoicingDensity::plain,
                                        int reachSemitones = oneHandByDefault);

/** The voicing a comping piano plays for @p chord, having just played
    @p previousNotes.

    Two-handed rootless, because that is what a pianist comps behind a soloist
    with: no root to fight the bass, guide tones under colour. The shape comes
    from idiomaticVoicings like every other suggestion - what this adds is the
    choice *between* them and the register to put it in, made by voice leading
    rather than by a fixed anchor. Comping a tune at one anchor re-spells every
    chord from scratch and leaps a hand around the keyboard; a pianist moves as
    little as the next chord allows.

    @param previousNotes  the voicing just played, empty for the first chord of
                          a tune - which is what makes this a pure function of
                          the two rather than something with a memory.
*/
Voicing compingVoicing (const ChordSymbol& chord,
                        const std::vector<int>& previousNotes = {});

/** The same, kept inside a stated register.

    Two overloads rather than a defaulted pair, because the numbers belong to
    whoever asked. The window in the one above is where a comping voicing sits
    when nobody has said; a `CompStyleDefinition` is a style saying, and comping
    under a soloist and comping alone are genuinely different registers.

    This is what holds the generator to the same register the evaluator marks a
    player against. Without it the search reaches wherever the voice leading is
    cheapest - which was three semitones under Basie's own floor - and the app
    comps in a style it would then read as out of that style's register.

    A chord with nothing at all inside the window falls back to the best
    voicing outside it: a comp that goes silent is worse than a comp that
    stretches, and a style whose window has no room for a chord it will meet is
    a number that wants changing rather than a rule that wants bending.
*/
Voicing compingVoicing (const ChordSymbol& chord,
                        const std::vector<int>& previousNotes,
                        int lowestNote,
                        int highestNote);

/** The same, varied - which chord it picks depends on @p seed.

    Without this there is exactly one voicing per chord, for ever: the search
    takes the strict minimum and the minimum never moves, so Dm7 came out
    F3 C4 E4 B4 every time it appeared, in every chorus, in every tune. Nobody
    comps like that.

    Three things widen it, and they are deliberately not equal. The shapes
    themselves: the plain two-handed rootless pair is what the style *is*, the
    richer four-note pair with the tensions is nearly as ordinary, and the
    one-hand rootless shapes are thinner and come up a good deal less often. No
    shell, ever - a shell puts the root at the bottom, which is the one thing
    the evaluator calls a real comping fault in a player, and a band playing
    what the app marks you for is the sort of contradiction the style register
    already exists to avoid. And now and then the hands **reach**, taking a
    voicing in another part of the window rather than the nearest one - now and
    then rather than constantly, because a comper who moved register on every
    chord would be harder to follow than one who never did.

    Still a pure function of its arguments: the same seed gives the same
    voicing, which is what lets a plan be reproduced and a test pin one down.
*/
Voicing compingVoicing (const ChordSymbol& chord,
                        const std::vector<int>& previousNotes,
                        int lowestNote,
                        int highestNote,
                        std::uint32_t seed);

/** A voicing with the key taken out of it - what a player actually saves.

    **A shape is saved against a chord quality, not against a chord.** The
    alternative was tried on paper and does not work: saved against the literal
    symbol, a shape you found over Dm7 is invisible on Gm7, which makes a
    library useless in eleven keys out of twelve. Saved against a bar of a
    particular tune it is a fingering annotation rather than a vocabulary you
    carry between tunes. Offsets from the root transpose, which is already how
    `idiomaticVoicings` thinks - it stacks `{0, third, seventh}` at an anchor
    rather than moving absolute notes around.

    **The register is part of the shape**, which is the same argument
    `voiceGuideTones` makes about naming a guide tone versus voicing one: the
    same chord asked of a left hand low down and of two hands in the middle
    gives answers an octave apart, and the octave is the half a chart cannot
    give you. So a shape remembers where its lowest voice sat, and comes back
    there rather than wherever a default anchor would put it.
*/
struct VoicingShape
{
    ChordQuality quality {};   ///< what this is a shape *for*
    std::vector<int> offsets;  ///< semitones above the root, ascending, lowest first
    int anchorNote {};         ///< where the lowest voice sat when it was saved
};

/** Reads a played voicing as a shape: what it is, apart from the key it is in.

    The root is taken at or below the voicing's lowest note, so the offsets of a
    rootless voicing start above zero rather than going negative - F A C E over
    Dm7 is 3, 7, 10, 14 rather than a shape hanging under its own root.
*/
VoicingShape shapeOf (const Voicing& voicing, const ChordSymbol& chord);

/** Puts a shape back on a chord, in the register it was saved in.

    The root octave is the one that lands the shape's lowest voice nearest its
    anchor, so a shape saved under the left hand comes back under the left hand
    whatever key it is asked for. Nothing here checks that the quality matches -
    a caller offering a minor shape over a dominant chord is asking for
    something, and this answers rather than second-guesses.
*/
Voicing voicingFromShape (const ChordSymbol& chord, const VoicingShape& shape);

/** How to search for voicings rather than look them up.

    **Why a search at all**, measured rather than assumed: `idiomaticVoicings`
    is a whitelist of about a dozen slot patterns, and for Fm11 it can produce
    **24 distinct shapes, 11 of them inside a tenth** - 1,176 voicings that
    collapse to 24 because 98% of its output is one shape moved to another
    register. No pattern has an 11th slot at all, so it cannot offer an Fm11
    with an 11th in it. Meanwhile the rules the app already has accept **245**
    one-hand shapes of that chord and **20,866** across two hands. The rules
    were never the limit; nothing was asking them.

    So this enumerates and filters instead. `idiomaticVoicings` keeps its job -
    the short, curated answer to "show me one" - and this answers "show me the
    options", and is what tells a drill whether its task can be played at all.
*/
struct VoicingSearch
{
    /** The widest stretch one hand may be asked for, in semitones. A tenth is
        16; `twoHands` doubles what the whole voicing may span. */
    int reachSemitones { oneHandByDefault };

    /** Whether the voicing may be split across both hands. With one hand the
        whole voicing fits inside the reach; with two, each half does. */
    bool twoHands { false };

    int fewestNotes { 3 };
    int mostNotes { 5 };

    int lowestNote { 48 };    ///< C3
    int highestNote { 84 };   ///< C6

    /** How many to return, best first. The search finds thousands; nobody
        wants thousands. */
    int most { 12 };

    /** Rank by how little the hand moves from here, when given. The same
        per-voice measure `compingVoicing` ranks by, and for the same reason: a
        summed distance penalises a shape for having fewer notes. */
    std::vector<int> previousNotes {};

    /** Hold the quality bars that are judgments rather than facts.

        The facts - every note belongs to the chord, the guide tones are there,
        it fits the hand, nothing muddy low down - are always applied. These
        three are opinions about what makes a voicing *good*, and they are
        separable so that their effect can be measured rather than asserted:
        turning them on is what takes the honest count from thousands towards
        the few hundred a player would actually use.
    */
    bool avoidDoublings { true };
    bool avoidWideGaps { true };       ///< no hole bigger than an octave inside the voicing
    bool guideToneAtTheBottom { true };  ///< a 3rd or 7th underneath, for rootless shapes
};

/** Voicings of @p chord the rules accept, best first.

    Never more than `VoicingSearch::most`. Empty when the chord cannot be
    voiced inside the search at all, which is a real answer: it is what tells a
    drill that it is asking for something no hand can play.
*/
std::vector<Voicing> voicingsWithin (const ChordSymbol& chord, VoicingSearch search);

/** The same, of the voicings that also satisfy @p alsoWanted.

    The predicate is applied **before** the cap rather than by the caller
    afterwards, which is the whole reason it is here: `most` counts what comes
    back, so filtering a capped list can hand back nothing while a perfectly
    good answer sat one rank below the cut. A drill's hint is exactly that
    case - it wants the best few voicings that pass its own rule, not the few
    that pass it out of the twelve the search liked best.
*/
std::vector<Voicing> voicingsWithin (const ChordSymbol& chord, VoicingSearch search,
                                     const std::function<bool (const Voicing&)>& alsoWanted);

/** How many distinct shapes the search accepts, without building the list.

    For measuring the funnel - how far each quality bar actually prunes - which
    is the question "can rules get from thousands to hundreds" needs answering
    with a number rather than an opinion.
*/
std::size_t countVoicingsWithin (const ChordSymbol& chord, VoicingSearch search);

/** Whether *any* voicing the search accepts also satisfies @p alsoWanted.

    Stops at the first one, which is why it exists rather than callers sifting
    `voicingsWithin`'s answer: that list is ranked and capped at `most`, so
    "none of the twelve best qualify" is not the same answer as "none exists",
    and raising the cap until it is means building thousands of voicings in
    order to throw them away.

    This is the question a drill asks before it offers a task - *can this hand
    play this chord in this shape at all* - and asking it the other way round
    is how a practice app ends up setting an exercise nobody can do.
*/
bool anyVoicingWithin (const ChordSymbol& chord, VoicingSearch search,
                       const std::function<bool (const Voicing&)>& alsoWanted);

/** The register a shape belongs in - the lowest note it should reach for.

    A solo left hand lives an octave and a half below a rootless one, so handing
    every type the same anchor puts half of them in the wrong part of the
    keyboard. Callers that have no register in mind should ask for this one.
*/
int naturalAnchorFor (VoicingType type);

/** What the left hand plays above the root in a solo voicing, in semitones.

    Playing the root and the 7th together states the harmony on its own, which is
    why it is the first choice - but low down those two notes turn to mud, so the
    interval opens out as the root descends: the 7th down to about C3, the 5th
    below that, and nothing but the octave in the bottom register.
*/
int soloLeftHandPartner (const ChordSymbol& chord, int rootNote);

} // namespace jazz::core

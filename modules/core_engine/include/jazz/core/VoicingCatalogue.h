#pragma once

#include "jazz/core/ChordSymbol.h"
#include "jazz/core/Voicing.h"

#include <string>
#include <vector>

namespace jazz::core
{

/** Voicings with somebody behind them.

    **Why this exists, measured rather than assumed.** `idiomaticVoicings` is a
    whitelist of about a dozen slot patterns and `voicingsWithin` is a search;
    between them they can produce thousands of voicings of one chord that the
    rules accept - 2,001 for an Fm11 across two hands after every quality bar.
    `docs/DRILLS.md` has the funnel, and its conclusion: **pruning works and
    does not finish.** Ranking by what players actually play is frequency, and
    frequency is data rather than a rule, so more heuristics piled onto the
    cost function would be guesses wearing a number.

    This is the next step the plan named instead of a corpus: a short,
    **attributed** catalogue, on exactly the pattern `LickCatalogue.h` already
    holds for lines. A voicing here carries who to credit and how solid the
    credit is, so the app can say *"that is the So What chord"* the way the bar
    dialog says what a substitution is - rather than offering something good
    and being unable to say what it was.

    **It is deliberately small, and small is the honest state rather than a
    placeholder.** A statistical corpus's cost is not code but sourcing and
    provenance, and this repository has been bitten once already - see
    `assets/README.md` on the samples. So the bar for an entry here is a
    source somebody can check, and an entry nobody can check does not go in.
    It started at eight, and grows one verified entry at a time, the same way
    `docs/DRILLS.md`' list of commonly-omitted notes starts at three.

    **A voicing is held the way the personal library holds one** - a chord
    *quality* and semitone offsets from the root, plus the register the shape
    sat in. That is not a new idea here: `VoicingShape` already works this way,
    because offsets transpose and the register is part of the shape. The one
    difference is that the quality is **derived from an example symbol** rather
    than stated twice: `writtenFor` is parsed, and what it parses to is what
    this entry matches. One source of truth, and the cross-check below has a
    real chord to test against rather than a family.

    **Three tests hold an entry to what it claims**, and the exclusions are the
    interesting part: every entry's example symbol parses; every voicing spells
    the chord it was written for; and every one classifies as the shape it says
    it is. Nothing asserts that a voicing is *good*, because that is the
    judgment the catalogue exists to supply rather than to check.

    @see docs/DRILLS.md, LickCatalogue.h, VoicingShape
*/
enum class VoicingSource
{
    documentedDevice,  ///< a named practice: the So What chord, Barron's minor
    teachingSite,      ///< a lesson's worked example
    composite          ///< assembled from documented practice, not quoted
};

std::string voicingSourceName (VoicingSource source);

/** One named voicing. */
struct NamedVoicing
{
    std::string key;       ///< "V01", stable across versions; what a shell stores
    std::string name;      ///< "The So What chord"
    std::string summary;   ///< one line, for the dock

    /** Who to credit, as a player reads it. **Empty is not allowed** - a
        voicing with nobody behind it is a shape, and the engine has plenty of
        those already. The same rule `LickDefinition::attribution` states. */
    std::string attribution;

    /** Where to go and check. A recording, a book, a lesson. */
    std::string source;

    VoicingSource solidity {};

    /** An example symbol this is written over - "Cm11", "C13".

        **The quality it matches is parsed out of this**, so there is no second
        copy of it to drift. It is also what the cross-check analyses the
        voicing against, which a bare quality could not be: a quality is a
        family and "does this spell the chord" needs a chord. */
    std::string writtenFor;

    /** Semitones above the root, ascending. Not pitch classes: 15 is the 3rd
        of a minor chord an octave up, and an octave up is where it is. */
    std::vector<int> offsets;

    /** The lowest note of the shape as it is written here, so the register
        comes with it - the same reason `VoicingShape` carries an anchor.

        **Measured, not chosen by eye.** `voicingFromShape` walks octaves to
        land the shape's lowest voice nearest its anchor, so an anchor that is
        right for the symbol it was written over can still put the same shape
        in the mud in another key. Swept across all twelve roots: the rootless
        forms are muddy in six keys of twelve at an anchor of 51, and in none
        at 60. A test holds every entry to that. */
    int anchorNote { 60 };  ///< middle C

    /** How often it is drawn, 0-100. Weight decides the draw, never the cost -
        the rule `compingVoicing`'s shape weights already follow. */
    int weight { 100 };
};

/** Every named voicing there is, in catalogue order. */
const std::vector<NamedVoicing>& namedVoicings();

/** The ones written for @p chord's quality, realised on it.

    Matched on quality rather than on symbol, which is how a shape found over
    Dm7 comes back on every minor chord in every key - `voicingFromShape`'s own
    argument, and the personal library's. What a caller gets back is therefore
    a voicing of *this* chord in the register the shape was written in.

    **Unfiltered by whether the symbol names every note.** A So What chord over
    a plain Cm7 sounds an 11th the symbol does not name, and that is a reading
    for the caller to make with the player's own strictness setting - exactly
    as `readDrill` and `analyseVoicing` do. A catalogue that pre-judged it
    would be deciding how literally the chart is being read on the player's
    behalf.
*/
struct NamedVoicingMatch
{
    const NamedVoicing* named {};  ///< borrowed from the catalogue, which outlives every caller
    Voicing voicing;
};

std::vector<NamedVoicingMatch> namedVoicingsFor (const ChordSymbol& chord);

} // namespace jazz::core

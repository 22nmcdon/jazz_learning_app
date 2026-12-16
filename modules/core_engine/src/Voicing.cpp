#include "jazz/core/Voicing.h"

#include "jazz/core/ScaleSuggester.h"
#include "jazz/core/VoicingAnalyzer.h"   // the generator asks the analyser's own question

#include <algorithm>
#include <cstdlib>
#include <optional>

namespace jazz::core
{

Voicing Voicing::fromNotes (std::vector<int> notes)
{
    std::sort (notes.begin(), notes.end());
    notes.erase (std::unique (notes.begin(), notes.end()), notes.end());

    Voicing voicing;
    voicing.midiNotes = std::move (notes);
    return voicing;
}

int Voicing::lowestNote() const  { return midiNotes.empty() ? -1 : midiNotes.front(); }
int Voicing::highestNote() const { return midiNotes.empty() ? -1 : midiNotes.back(); }

int Voicing::spanInSemitones() const
{
    return midiNotes.empty() ? 0 : highestNote() - lowestNote();
}

std::uint16_t Voicing::pitchClassMask() const
{
    std::uint16_t mask = 0;

    for (auto note : midiNotes)
        mask |= static_cast<std::uint16_t> (1u << toPitchClass (note));

    return mask;
}

bool Voicing::containsPitchClass (PitchClass pitchClass) const
{
    return (pitchClassMask() & (1u << toPitchClass (pitchClass))) != 0;
}

std::vector<PitchClass> Voicing::pitchClasses() const
{
    std::vector<PitchClass> pitches;

    for (auto note : midiNotes)
    {
        const auto pitchClass = toPitchClass (note);

        if (std::find (pitches.begin(), pitches.end(), pitchClass) == pitches.end())
            pitches.push_back (pitchClass);
    }

    return pitches;
}

std::vector<int> Voicing::doubledNotes() const
{
    std::vector<int> doubled;

    for (std::size_t i = 0; i < midiNotes.size(); ++i)
        for (std::size_t j = i + 1; j < midiNotes.size(); ++j)
            if (toPitchClass (midiNotes[i]) == toPitchClass (midiNotes[j]))
                doubled.push_back (midiNotes[j]);

    return doubled;
}

std::string Voicing::describe (Accidental accidental) const
{
    std::string result;

    for (std::size_t i = 0; i < midiNotes.size(); ++i)
    {
        if (i > 0)
            result += " ";

        result += midiNoteName (midiNotes[i], accidental);
    }

    return result;
}

std::string voicingTypeName (VoicingType type)
{
    switch (type)
    {
        case VoicingType::singleNote:        return "single note";
        case VoicingType::shell:             return "shell voicing";
        case VoicingType::rootPosition:      return "root-position voicing";
        case VoicingType::rootlessLeftHand:  return "rootless left-hand voicing";
        case VoicingType::twoHandedRootless: return "two-handed rootless voicing";
        case VoicingType::solo:              return "solo voicing";
        case VoicingType::spread:            return "spread voicing";
        case VoicingType::unknown:           break;
    }

    return "voicing";
}

namespace
{
    bool has (const ChordSymbol& chord, Extension extension)
    {
        const auto& extensions = chord.extensions();
        return std::find (extensions.begin(), extensions.end(), extension) != extensions.end();
    }

    /** The notes the chord implies, as a pitch-class mask - or 0 for none.

        **The generator has to ask the same question the analyser asks.** A
        tension is only a tension *in* something: `VoicingAnalyzer` reads every
        note that is not a chord tone against the chord's primary scale and
        calls it outside if the scale does not have it. The generator used to
        pick its ninths and thirteenths from the symbol's extensions alone and
        never look at that scale, so the two disagreed - measured, 162 of 2088
        offered voicings failed the analyser's own `matchesChord`, across four
        chords. A `C+` was handed an A that is in neither the chord nor the
        whole-tone scale. `C7#9` and `C7b5` read against the altered scale and
        `Cm7b9` against C Phrygian, and all three were handed natural tensions
        none of those scales contains.

        **Built with the analyser's own options, not the defaults.** The mask
        has to be the same mask or this trades one disagreement for another;
        `ScaleSuggester::with (false, 1)` is what `VoicingAnalyzer` holds.
    */
    std::uint16_t scaleMaskFor (const ChordSymbol& chord)
    {
        const auto primary = ScaleSuggester { ScaleSuggester::with (false, 1) }
                                 .primarySuggestionFor (chord);

        return primary.scale.definition != nullptr ? primary.scale.pitchClassMask()
                                                   : std::uint16_t { 0 };
    }

    /*  The generator, with the chord's scale handed in rather than looked up.

        **`compingVoicing`'s search is why this exists.** Its sweep calls the
        generator once per anchor per shape - dozens of times for one chord -
        and the scale is the same every time, because the chord is. Measured on
        the seeded path the band actually uses, looking it up inside each call
        took one chord's voicing from 0.073 ms to 3.195 ms, a factor of 44. The
        band books a bar ahead and synchronously, so that is paid where a
        listener can hear it, and `docs/HANDOFF.md` already carries metronome
        jitter as an unexamined symptom.

        Asked once per search instead, it is 0.325 ms - and that is the floor
        rather than the old number: one catalogue walk costs about 0.25 ms, so
        the search itself is still the 0.073 ms it always was and everything
        above it is the single lookup. Four voicings a bar at 0.33 ms is nothing
        next to a bar; four at 3.2 ms is a tenth of a second of synchronous work
        per bar, which is why this is worth an overload.

        **There is no cheaper shortcut to take.** `primarySuggestionFor` ranks
        the whole catalogue and does *not* always return the canonical scale for
        the quality - a non-canonical scale rooted on the chord with no avoid
        notes can outscore it - so a lookup table here could disagree with the
        analyser, which is the one thing this whole mechanism exists to prevent.
        Caching would mean shared mutable state in a layer that has none.
    */
    std::vector<Voicing> voicingsFor (const ChordSymbol& chord, VoicingType type, int anchorNote,
                                      VoicingDensity density, std::uint16_t scaleMask,
                                      int reachSemitones = oneHandByDefault);

    /** Whether @p offset semitones above the root is a note the scale has.

        With no scale to judge against nothing is judged: a chord the suggester
        cannot place keeps whatever the symbol's own rules chose, which is the
        behaviour every offset here had before there was a mask at all.
    */
    bool inScale (std::uint16_t scaleMask, const ChordSymbol& chord, int offset)
    {
        if (scaleMask == 0)
            return true;

        return (scaleMask & static_cast<std::uint16_t> (1u << toPitchClass (chord.root() + offset))) != 0;
    }

    /** The first of @p candidates the scale has, or the first of them if none.

        The order is the preference: the plainest form of the tension first, so
        a chord whose scale holds the natural one is voiced exactly as it was
        before the scale was consulted.
    */
    int inScaleOrFirst (std::uint16_t scaleMask, const ChordSymbol& chord,
                        std::initializer_list<int> candidates)
    {
        for (auto candidate : candidates)
            if (inScale (scaleMask, chord, candidate))
                return candidate;

        return *candidates.begin();
    }

    /** The chord's own ninth: altered if the symbol says so, natural otherwise -
        and failing that, whichever ninth the chord's scale actually has.

        A `C7b5` reads against the altered scale, which has a flat and a sharp
        ninth and no natural one, so the natural ninth the symbol did not ask
        for and the scale does not hold becomes the flat ninth it does: `E Bb
        Db` rather than `E Bb D`, which is also the voicing a pianist plays.
    */
    int ninthOf (const ChordSymbol& chord, std::uint16_t scaleMask)
    {
        if (has (chord, Extension::flatNine))  return 1;
        if (has (chord, Extension::sharpNine)) return 3;

        return inScaleOrFirst (scaleMask, chord, { 2, 1, 3 });
    }

    /** The chord's fifth, wherever the symbol has moved it to. */
    int fifthOf (const ChordSymbol& chord)
    {
        if (has (chord, Extension::sharpFive) || chord.quality() == ChordQuality::augmented) return 8;
        if (has (chord, Extension::flatFive) || chord.quality() == ChordQuality::diminished
            || chord.quality() == ChordQuality::halfDiminished)                              return 6;
        return 7;
    }

    /** The chord's thirteenth - the tension a sixth above the root.

        A chord built on a flat fifth has no natural thirteenth to take, so it
        takes the flat thirteenth that its scale does have.
    */
    int thirteenthOf (const ChordSymbol& chord, std::uint16_t scaleMask)
    {
        if (has (chord, Extension::flatThirteen) || has (chord, Extension::sharpFive)) return 8;
        if (has (chord, Extension::thirteen) || has (chord, Extension::six))           return 9;

        if (chord.quality() == ChordQuality::halfDiminished
            || chord.quality() == ChordQuality::diminished
            || chord.quality() == ChordQuality::augmented
            || has (chord, Extension::flatFive))
            return 8;

        // A `C7#9` reads against the altered scale, which has no natural
        // thirteenth: the flat one it does have is what the symbol's own rules
        // above could not see, and `Bb E Ab` is the altered sound anyway.
        return inScaleOrFirst (scaleMask, chord, { 9, 8 });
    }

    int thirdOf (const ChordSymbol& chord)
    {
        if (chord.quality() == ChordQuality::suspended)
            return 5;

        return chord.hasMinorThird() ? 3 : 4;
    }

    int seventhOf (const ChordSymbol& chord)
    {
        switch (chord.seventh())
        {
            case SeventhType::major:      return 11;
            case SeventhType::minor:      return 10;
            case SeventhType::diminished: return 9;
            case SeventhType::none:       return 9;  // 6th chords: the 6 takes the slot
        }

        return 10;
    }

    /** Whether there is anything to put in a shape's seventh slot.

        `seventhOf` answers 9 for a chord with no seventh, which is right for a
        **6th** chord - its 6 is a real chord tone and takes the slot - and
        wrong for anything else with no seventh. A plain triad has neither, so
        the 9 it gets back is a 6th the chord does not contain: a shell of C
        came out `C E A`, which is a C6 voicing and not a C shell at all. It
        misclassified too, which is how it was found.

        Both halves of that matter and they are not the same complaint. Adding a
        6th to a triad is ordinary pianism where the slot is a **colour** slot -
        a rootless 3-6-9 over a bare C is exactly what a player does, and those
        shapes are left alone. It is only wrong where the slot is supposed to
        hold a *chord tone*: the shell, which is defined as root-3rd-7th, and
        root position's plain form.
    */
    bool hasASeventhSlot (const ChordSymbol& chord)
    {
        return chord.seventh() != SeventhType::none
            || has (chord, Extension::six)
            || has (chord, Extension::thirteen);
    }

    /** What goes in a shape's upper slot, where a chord may have nothing for it.

        Three cases, and the third is the one that needed the scale. A chord
        with a seventh puts its seventh there. A 6th chord puts its 6 there,
        which is a chord tone. **A triad puts a 6 there as colour** - the
        rootless 3-6-9 over a bare C is ordinary pianism and the reason
        `hasASeventhSlot` guards only the two shapes whose slot must hold a
        chord tone - but a colour is only a colour if the chord's own scale has
        it. Over a `C+` that 6 is an A, and the whole-tone scale a `C+` reads
        against has no A: there the slot holds **nothing**, and the shapes come
        back a note shorter rather than a note wrong.

        It does not reach for the flat 13 instead. Over an augmented chord that
        is the #5 the chord already has, and offering it as the upper slot is
        how an earlier attempt at this broke: `stack` put the duplicate an
        octave up and a `C+` root position came out twenty-eight semitones
        wide, which then read as a *solo* voicing. The reach invariant caught
        it, a long way from the mistake.
    */
    std::optional<int> upperSlotOf (const ChordSymbol& chord, std::uint16_t scaleMask)
    {
        if (chord.seventh() != SeventhType::none)
            return seventhOf (chord);

        if (has (chord, Extension::six) || has (chord, Extension::thirteen))
            return 9;

        if (inScale (scaleMask, chord, 9))
            return 9;

        return std::nullopt;
    }

    /** Drops the slots the chord had nothing to put in.

        So a shape writes what it wants - `{ 0, third, upper, ninth }` - and the
        upper slot simply vanishes where there is none, instead of every shape
        growing its own guard.
    */
    std::vector<int> present (std::initializer_list<std::optional<int>> offsets)
    {
        std::vector<int> kept;

        for (const auto& offset : offsets)
            if (offset.has_value())
                kept.push_back (*offset);

        return kept;
    }

    /** The one note a solo left hand puts above the root it is holding down. */
    int soloPartner (const ChordSymbol& chord, int rootNote, std::uint16_t scaleMask)
    {
        // A root and a seventh say the whole chord by themselves, so they are the
        // first choice - but the pair turns to mud low down, where the ear wants a
        // plain consonance instead. The interval opens out as the root descends.
        if (rootNote >= 48)                     // C3 and above: the seventh sounds
            if (const auto upper = upperSlotOf (chord, scaleMask))
                return *upper;

        if (rootNote >= 40)                     // E2 to B2: the fifth is still clear
            return fifthOf (chord);

        return semitonesPerOctave;              // below that, only the octave
    }

    /** Stacks the given root-relative offsets upwards, starting at @p anchorNote. */
    Voicing stack (const ChordSymbol& chord, const std::vector<int>& offsets, int anchorNote)
    {
        std::vector<int> notes;
        auto floorNote = anchorNote;

        for (auto offset : offsets)
        {
            const auto pitchClass = toPitchClass (chord.root() + offset);
            auto note = floorNote + toPitchClass (pitchClass - toPitchClass (floorNote));

            if (! notes.empty() && note <= notes.back())
                note += semitonesPerOctave;

            notes.push_back (note);
            floorNote = note;
        }

        return Voicing::fromNotes (std::move (notes));
    }

    /** Drops offsets that would sound a note the voicing already has.

        A 6th chord is why: its "seventh" slot and its thirteenth are the same
        note, so a shape asking for both would stack one on top of the other.
        Where that leaves a shape short, @p filler tops it back up.
    */
    std::vector<int> distinctOffsets (std::vector<int> offsets, int filler, std::size_t wanted)
    {
        std::vector<int> kept;

        const auto alreadyThere = [&kept] (int offset)
        {
            return std::any_of (kept.begin(), kept.end(), [offset] (int existing)
                                { return toPitchClass (existing) == toPitchClass (offset); });
        };

        for (auto offset : offsets)
            if (! alreadyThere (offset))
                kept.push_back (offset);

        if (kept.size() < wanted && ! alreadyThere (filler))
            kept.push_back (filler);

        return kept;
    }

    /** Where the chord's root falls at or above @p floorNote. */
    int rootAtOrAbove (const ChordSymbol& chord, int floorNote)
    {
        return floorNote + toPitchClass (chord.root() - toPitchClass (floorNote));
    }

    /** Two hands: the left plays @p leftHand, the right takes the nearest notes
        above it. Starting the right hand any higher than that pushes a colour
        tone sitting just above the left hand up a whole octave.
    */
    /** A lower group, an upper group placed from @p base up, as one voicing. */
    Voicing joined (const ChordSymbol& chord, const std::vector<int>& lower,
                    const std::vector<int>& upper, int anchorNote, int base)
    {
        const auto below = stack (chord, lower, anchorNote);
        const auto above = stack (chord, upper, base);

        auto notes = below.midiNotes;
        notes.insert (notes.end(), above.midiNotes.begin(), above.midiNotes.end());

        return Voicing::fromNotes (std::move (notes));
    }

    /** The same, with the upper group lifted until the whole voicing reads back
        as the shape it is being built for.

        **This asks `classify` rather than repeating its arithmetic**, for the
        reason `scaleMaskFor` above asks the suggester: a generator that keeps
        its own copy of the analyser's rule is a generator that can disagree
        with it, and these two disagreeing is the one failure the whole
        mechanism exists to prevent. Lifting one semitone at a time rather than
        calculating a distance, because `stack` rounds each note up to the next
        of its pitch class - raising the floor by five can move the stack by
        nothing at all and then by an octave, so the distance is not arithmetic.

        If nothing in two octaves reads back right, the unlifted shape is
        returned: a voicing the player might not get credit for beats no
        voicing at all, and the example filter in `VoicingAnalyzer` is what
        stops it being offered under a name it does not answer to. */
    Voicing spacedForTheHand (const ChordSymbol& chord, const std::vector<int>& lower,
                              const std::vector<int>& upper, int anchorNote, int base,
                              VoicingType shape, int reachSemitones)
    {
        auto unlifted = joined (chord, lower, upper, anchorNote, base);

        if (VoicingAnalyzer::classify (unlifted, chord, reachSemitones) == shape)
            return unlifted;

        for (auto lift = 1; lift <= 2 * semitonesPerOctave; ++lift)
        {
            auto candidate = joined (chord, lower, upper, anchorNote, base + lift);

            if (VoicingAnalyzer::classify (candidate, chord, reachSemitones) == shape)
                return candidate;
        }

        return unlifted;
    }

    Voicing twoHanded (const ChordSymbol& chord, const std::vector<int>& leftHand,
                       const std::vector<int>& rightHand, int anchorNote,
                       int reachSemitones)
    {
        /*  A whole tone above the left hand is where the right hand goes, and
            for the hand the engine assumes that is already two hands' worth -
            these shapes span fifteen semitones and up. For a bigger hand it is
            not, so the right hand goes further up until it is. The *internal*
            span of each hand is untouched by a lift, which is what keeps "no
            suggested voicing asks for a stretch no hand has" true. */
        const auto left = stack (chord, leftHand, anchorNote);

        return spacedForTheHand (chord, leftHand, rightHand, anchorNote,
                                 left.highestNote() + 2,
                                 VoicingType::twoHandedRootless, reachSemitones);
    }

    /** The root low, a partner the register can carry above it, and the colour
        in the right hand.
    */
    Voicing solo (const ChordSymbol& chord, int partner,
                  const std::vector<int>& rightHand, int anchorNote)
    {
        const auto root = rootAtOrAbove (chord, anchorNote);
        const auto left = root + partner;
        const auto right = stack (chord, rightHand, left + 2);

        std::vector<int> notes { root, left };
        notes.insert (notes.end(), right.midiNotes.begin(), right.midiNotes.end());

        return Voicing::fromNotes (std::move (notes));
    }

    /** One hand per octave: the root alone at the bottom, the rest well above
        it, which is what makes a voicing read as open rather than as a block.
    */
    Voicing spreadVoicing (const ChordSymbol& chord, const std::vector<int>& upper,
                           int anchorNote, int reachSemitones)
    {
        //  An octave and a tone up is what makes this read as open rather than
        //  as a block, and for a big enough hand it stops being enough - the
        //  same lift as the two-handed shape, for the same reason.
        const auto root = rootAtOrAbove (chord, anchorNote);

        return spacedForTheHand (chord, { 0 }, upper, root,
                                 root + semitonesPerOctave + 2,
                                 VoicingType::spread, reachSemitones);
    }
}

namespace
{
    /*  The window a comping left hand lives in. Low enough to sit under a
        soloist, high enough to stay off the bass; a voicing free to wander
        outside it would climb a little with every chord that leads upwards and
        end the tune somewhere nobody comps. */
    constexpr int lowestCompAnchor = 45;    // A2
    constexpr int highestCompAnchor = 57;   // A3

    /*  How far above its anchor a two-handed voicing reaches. The anchor is the
        bottom note, so the window a caller states is about the whole voicing
        while the sweep is about its foot - and the default window has to be the
        anchors opened out by this much, or bounding the sweep by it would
        quietly narrow what this function has always returned. */
    constexpr int twoHandedReach = 24;

    /** How far the hands travel between two voicings.

        Measured both ways round - every note of each one to the nearest note of
        the other - so that a voicing is not made to look close merely by having
        fewer notes to account for.
    */
    int voiceLeadingDistance (const std::vector<int>& from, const std::vector<int>& to)
    {
        if (from.empty() || to.empty())
            return 0;

        const auto nearest = [] (const std::vector<int>& notes, int note)
        {
            auto best = std::abs (notes.front() - note);

            for (auto other : notes)
                best = std::min (best, std::abs (other - note));

            return best;
        };

        auto total = 0;

        for (auto note : to)   total += nearest (from, note);
        for (auto note : from) total += nearest (to, note);

        return total;
    }
}

Voicing compingVoicing (const ChordSymbol& chord, const std::vector<int>& previousNotes)
{
    return compingVoicing (chord, previousNotes, lowestCompAnchor,
                           highestCompAnchor + twoHandedReach);
}

namespace
{
    /** The shapes a comper reaches for, and how readily.

        Weighted rather than equal, because they are not equally ordinary. The
        plain two-handed rootless pair is what comping *is* and carries no
        penalty at all; the richer four-note pair says the same thing with the
        tensions in and is nearly as everyday; the one-hand rootless shapes are
        thinner, and a comper who played them as often as the others would
        sound like one who had run out of right hand.

        No shell. A shell puts the root at the bottom, and the root under a
        voicing is the one thing the evaluator calls a real comping fault in a
        player - the bass is already playing that note. A band playing what the
        app marks you for is the contradiction the style register exists to
        avoid, pointed at the shape instead of the octave.
    */
    struct CompShape
    {
        VoicingType type;
        VoicingDensity density;
        int weight;        ///< 100 is the house shape; lower comes up less
    };

    const std::vector<CompShape>& compShapes()
    {
        static const std::vector<CompShape> shapes {
            { VoicingType::twoHandedRootless, VoicingDensity::plain, 100 },
            { VoicingType::twoHandedRootless, VoicingDensity::rich,   80 },
            { VoicingType::rootlessLeftHand,  VoicingDensity::rich,   34 },
            { VoicingType::rootlessLeftHand,  VoicingDensity::plain,  20 }
        };

        return shapes;
    }

    /*  How far from the best a candidate may be and still be worth choosing
        between. Wide enough that a chord usually has several answers, narrow
        enough that none of them is a bad one: this picks among voicings that
        were nearly as good, never between a good one and a poor one. */
    constexpr int compSpread = 26;

    /*  How often the hands move to another part of the window instead of
        taking the nearest voicing, out of 100. Now and then rather than
        constantly - a comper who changed register on every chord would be
        harder to follow than one who never did. */
    constexpr int reachChance = 18;

    /*  And how far such a move may go. A pianist reaching for a new register
        moves a fifth or an octave; anything past that is not reaching, it is
        re-spelling the chord from scratch, which is the thing the plan is
        built in one pass to avoid. */
    constexpr int furthestReach = 12;

    /** How far the hands travel, *per voice*, scaled to keep whole numbers.

        An average rather than the sum `voiceLeadingDistance` gives, because the
        sum grows with how many notes are being counted: a three-note voicing
        compared against a four-note one has every note of the four to account
        for and only three to account for them with, so it scores worse for
        being smaller. That made the thinner shapes unreachable for a reason
        that had nothing to do with how they sound - they were never once
        chosen until this was an average.
    */
    int travelPerVoice (const std::vector<int>& from, const std::vector<int>& to)
    {
        if (from.empty() || to.empty())
            return 0;

        return voiceLeadingDistance (from, to) * 16
                 / static_cast<int> (from.size() + to.size());
    }

    /** The same mixer the comp generator uses, so one seed means one thing. */
    std::uint32_t mixSeed (std::uint32_t seed, std::uint32_t salt)
    {
        auto x = seed + 0x9e3779b9u * (salt + 1u);

        x ^= x >> 16;
        x *= 0x7feb352du;
        x ^= x >> 15;
        x *= 0x846ca68bu;
        x ^= x >> 16;

        return x;
    }

    int rollOf (std::uint32_t seed, std::uint32_t salt)
    {
        return static_cast<int> (mixSeed (seed, salt) % 100u);
    }
}

namespace
{
    /** The search both overloads run, varied or not.

        `vary` is the line between two different questions. "What would a comper
        play here" has one answer and should keep having it: it is what
        `Show me a comp` shows, what a bar sounds when you land on it with no
        clock running, and the Dm7 into G7 the README walks through note by
        note. "What does the band play over this chorus" is the other, and a
        band that answered it identically every time was the thing this was
        opened up to fix.
    */
    Voicing searchCompingVoicing (const ChordSymbol& chord, const std::vector<int>& previousNotes,
                                  int lowestNote, int highestNote,
                                  bool vary, std::uint32_t seed)
    {
        const auto home = std::max (lowestNote,
                                    std::min (highestNote,
                                              naturalAnchorFor (VoicingType::twoHandedRootless)));

        //  One chord, so one scale: see `voicingsFor`.
        const auto scaleMask = scaleMaskFor (chord);

        // Nothing to lead from: the shape the suggester offers first, where it
        // naturally sits. That is the voicing the rest of the app would show for
        // this chord, and a tune should start on it rather than on whatever the
        // search happened to like.
        if (previousNotes.empty())
        {
            const auto opening = voicingsFor (chord, VoicingType::twoHandedRootless, home,
                                              VoicingDensity::plain, scaleMask);

            for (const auto& candidate : opening)
                if (! candidate.isEmpty()
                      && candidate.lowestNote() >= lowestNote
                      && candidate.highestNote() <= highestNote)
                    return candidate;

            return opening.empty() ? Voicing{} : opening.front();
        }

        /*  Now and then the hands move somewhere else in the window instead of
            taking the nearest thing - now and then rather than constantly,
            because a comper who changed register on every chord would be harder
            to follow than one who never did.

            Both halves are needed. Moving the tie-break alone moved nothing:
            the travel term is several times its size, so the nearest voicing
            went on winning and the reach never once reached. Reaching has to
            cost the voice leading its grip as well. */
        const auto reaching = vary && rollOf (seed, 7) < reachChance;
        const auto span = std::max (1, highestNote - twoHandedReach - lowestNote + 1);

        const auto pullTowards = reaching
            ? lowestNote + static_cast<int> (mixSeed (seed, 8)
                                               % static_cast<std::uint32_t> (span))
            : home;

        const auto leadWeight = reaching ? 1 : 3;

        /*  Nothing travels further than a hand reasonably reaches, reaching or
            not. Past that it is not a move, it is the chord being spelled from
            scratch - which is what planning in one pass exists to avoid. */
        const auto anchoredAt = *std::min_element (previousNotes.begin(), previousNotes.end());

        struct Candidate { Voicing voicing; int cost; int weight; };

        std::vector<Candidate> shortlist;

        Voicing best;
        Voicing bestOutside;
        auto bestCost = 0;
        auto bestOutsideCost = 0;

        /*  The sweep is the window's, not this file's - so a style that comps
            higher searches higher. It stops `twoHandedReach` below the ceiling
            because an anchor is a voicing's *bottom* note and one anchored any
            higher cannot fit under it anyway; sweeping to the ceiling would
            only generate candidates the filter below throws away. */
        for (auto anchor = lowestNote; anchor <= highestNote - twoHandedReach; ++anchor)
        {
            for (const auto& shape : compShapes())
            {
                // Unvaried, the house shape is the only shape there is.
                if (! vary && ! (shape.type == VoicingType::twoHandedRootless
                                   && shape.density == VoicingDensity::plain))
                    continue;

                for (const auto& candidate : voicingsFor (chord, shape.type, anchor,
                                                          shape.density, scaleMask))
                {
                    if (candidate.isEmpty())
                        continue;

                    if (vary && std::abs (candidate.lowestNote() - anchoredAt) > furthestReach)
                        continue;

                    /*  The tie-break keeps a hand near where it belongs. Without
                        it two voicings the same distance away are decided by
                        loop order, and the one at the edge of the window wins as
                        often as not.

                        The shape's weight is deliberately not in here. Folded
                        into the cost it rules a shape out rather than making it
                        rarer, and what is wanted is a thin voicing now and then
                        - not one only when it is the best move on the board by a
                        distance. It decides the draw below instead. */
                    const auto cost = travelPerVoice (previousNotes, candidate.midiNotes) * leadWeight
                                        + std::abs (candidate.lowestNote() - pullTowards) * 2;

                    const auto inside = candidate.lowestNote() >= lowestNote
                                          && candidate.highestNote() <= highestNote;

                    if (inside)
                    {
                        shortlist.push_back ({ candidate, cost, shape.weight });

                        if (best.isEmpty() || cost < bestCost)
                        {
                            best = candidate;
                            bestCost = cost;
                        }
                    }
                    else if (bestOutside.isEmpty() || cost < bestOutsideCost)
                    {
                        bestOutside = candidate;
                        bestOutsideCost = cost;
                    }
                }
            }
        }

        if (best.isEmpty())
            return bestOutside;

        if (! vary)
            return best;

        /*  Among the ones that were nearly as good, never between a good one and
            a poor one: the spread is what makes this a choice rather than a
            gamble. Duplicates go first - the same notes reached from two anchors
            is one voicing offered twice, and it would weight itself. */
        std::vector<Candidate> nearlyAsGood;

        for (const auto& candidate : shortlist)
        {
            if (candidate.cost > bestCost + compSpread)
                continue;

            const auto already = std::any_of (nearlyAsGood.begin(), nearlyAsGood.end(),
                                              [&candidate] (const Candidate& taken)
                                              { return taken.voicing.midiNotes
                                                         == candidate.voicing.midiNotes; });

            if (! already)
                nearlyAsGood.push_back (candidate);
        }

        if (nearlyAsGood.empty())
            return best;

        /*  Drawn by weight, so the house shape comes up most often and a thin one
            comes up now and then. A straight draw would make every shortlisted
            shape equally likely, which is a different instrument. */
        auto total = 0;

        for (const auto& candidate : nearlyAsGood)
            total += candidate.weight;

        auto ticket = static_cast<int> (mixSeed (seed, 9)
                                          % static_cast<std::uint32_t> (std::max (1, total)));

        for (const auto& candidate : nearlyAsGood)
        {
            ticket -= candidate.weight;

            if (ticket < 0)
                return candidate.voicing;
        }

        return nearlyAsGood.front().voicing;
    }
}

Voicing compingVoicing (const ChordSymbol& chord, const std::vector<int>& previousNotes,
                        int lowestNote, int highestNote)
{
    return searchCompingVoicing (chord, previousNotes, lowestNote, highestNote, false, 0);
}

Voicing compingVoicing (const ChordSymbol& chord, const std::vector<int>& previousNotes,
                        int lowestNote, int highestNote, std::uint32_t seed)
{
    return searchCompingVoicing (chord, previousNotes, lowestNote, highestNote, true, seed);
}

VoicingShape shapeOf (const Voicing& voicing, const ChordSymbol& chord)
{
    VoicingShape shape;
    shape.quality = chord.quality();

    if (voicing.isEmpty())
        return shape;

    const auto lowest = voicing.lowestNote();
    shape.anchorNote = lowest;

    /*  The root at or below the lowest note, so the offsets are never negative.
        A rootless voicing then reads as a shape sitting above a root that is
        not played, which is what it is - rather than as one hanging under it. */
    auto rootNote = lowest - toPitchClass (lowest - chord.root());

    for (const auto note : voicing.midiNotes)
        shape.offsets.push_back (note - rootNote);

    return shape;
}

Voicing voicingFromShape (const ChordSymbol& chord, const VoicingShape& shape)
{
    if (shape.offsets.empty())
        return {};

    /*  Every octave of the root is a candidate; the one that lands the lowest
        voice nearest where it was saved wins. Walked rather than divided,
        because the arithmetic that "obviously" works is off by an octave
        whenever the root's pitch class sits above the anchor's. */
    auto bestRoot = toPitchClass (chord.root());
    auto bestDistance = std::abs (bestRoot + shape.offsets.front() - shape.anchorNote);

    for (auto root = toPitchClass (chord.root()); root < 128; root += 12)
    {
        const auto distance = std::abs (root + shape.offsets.front() - shape.anchorNote);

        if (distance < bestDistance)
        {
            bestDistance = distance;
            bestRoot = root;
        }
    }

    std::vector<int> notes;

    for (const auto offset : shape.offsets)
        notes.push_back (bestRoot + offset);

    return Voicing::fromNotes (std::move (notes));
}

int naturalAnchorFor (VoicingType type)
{
    switch (type)
    {
        case VoicingType::solo:
        case VoicingType::spread:            return 40;   // E2: the left hand holds the bass
        case VoicingType::shell:
        case VoicingType::rootPosition:
        case VoicingType::twoHandedRootless: return 48;   // C3: the root or the guide tones
        case VoicingType::rootlessLeftHand:
        case VoicingType::singleNote:
        case VoicingType::unknown:           break;
    }

    return 53;   // F3: where a rootless left hand sits under a soloist
}

int soloLeftHandPartner (const ChordSymbol& chord, int rootNote)
{
    return soloPartner (chord, rootNote, scaleMaskFor (chord));
}

std::vector<Voicing> idiomaticVoicings (const ChordSymbol& chord, VoicingType type,
                                        int anchorNote, VoicingDensity density,
                                        int reachSemitones)
{
    // The one thing here that is not a comparison of integers, so every caller
    // that asks for the same chord twice should hand it in instead - see
    // `voicingsFor`, which is the overload `compingVoicing`'s sweep uses.
    return voicingsFor (chord, type, anchorNote, density, scaleMaskFor (chord), reachSemitones);
}

namespace
{
std::vector<Voicing> voicingsFor (const ChordSymbol& chord, VoicingType type,
                                  int anchorNote, VoicingDensity density, std::uint16_t scaleMask,
                                  int reachSemitones)
{
    const auto third = thirdOf (chord);
    const auto upper = upperSlotOf (chord, scaleMask);
    const auto ninth = ninthOf (chord, scaleMask);
    const auto fifth = fifthOf (chord);
    const auto thirteenth = thirteenthOf (chord, scaleMask);
    const auto rich = density == VoicingDensity::rich;

    std::vector<Voicing> voicings;

    // A 6th chord's seventh slot and its thirteenth are the same note, so the
    // shapes that ask for both fall back on the ninth for the colour.
    const auto rootless = [&] (std::initializer_list<std::optional<int>> offsets, std::size_t wanted)
    {
        return stack (chord, distinctOffsets (present (offsets), ninth, wanted), anchorNote);
    };

    switch (type)
    {
        case VoicingType::shell:
            // A shell is the root and the two guide tones. There is no third
            // note to add without it stopping being a shell, and no tension to
            // swap in without losing one of the two notes that make it work, so
            // this is the one shape with no richer form: asking for colour here
            // gets the same two shells back.
            //
            // **A chord with no seventh and no sixth has no shell**, and none
            // is offered rather than one built from a note it does not have.
            // An empty answer is a real one here: a shape a chord cannot be
            // voiced in is not the same as a chord with no voicings.
            if (! hasASeventhSlot (chord))
                break;

            voicings.push_back (stack (chord, present ({ 0, third, upper }), anchorNote));
            voicings.push_back (stack (chord, present ({ 0, upper, third }), anchorNote));
            break;

        case VoicingType::rootPosition:
            if (rich)
            {
                // Still the root in the bass with the chord above it, but the
                // tensions take the places the plain tones were holding.
                // The fifth steps into the upper slot rather than being left to
                // `distinctOffsets`' filler, which appends: with the slot simply
                // dropped, a `C+` came out C3 E3 D4 Ab4 - the #5 above the ninth,
                // twenty semitones wide, and read as a *spread* voicing. Root
                // position's shape is low-to-high chord tones, so a gap in the
                // middle of it has to be filled where the gap is.
                voicings.push_back (stack (chord, distinctOffsets ({ 0, third, upper.value_or (fifth), ninth }, fifth, 4), anchorNote));
                voicings.push_back (stack (chord, present ({ 0, fifth, upper, third }), anchorNote));
                break;
            }

            //  Root position's slots are chord tones, so the seventh is left
            //  out rather than invented when the chord has none - a plain
            //  triad is the root, the 3rd and the 5th. The ninth in the second
            //  form is deliberate colour and stays either way.
            if (! hasASeventhSlot (chord))
            {
                voicings.push_back (stack (chord, { 0, third, fifth }, anchorNote));
                voicings.push_back (stack (chord, { 0, third, fifth, ninth }, anchorNote));
                break;
            }

            voicings.push_back (stack (chord, present ({ 0, third, fifth, upper }), anchorNote));
            voicings.push_back (stack (chord, present ({ 0, third, fifth, upper, ninth }), anchorNote));
            break;

        case VoicingType::spread:
            if (rich)
            {
                voicings.push_back (spreadVoicing (chord, distinctOffsets (present ({ upper, third, thirteenth, ninth }), fifth, 4), anchorNote, reachSemitones));
                voicings.push_back (spreadVoicing (chord, present ({ third, upper, ninth, fifth }), anchorNote, reachSemitones));
                break;
            }

            voicings.push_back (spreadVoicing (chord, distinctOffsets (present ({ upper, third, fifth }), fifth, 3), anchorNote, reachSemitones));
            voicings.push_back (spreadVoicing (chord, distinctOffsets (present ({ third, upper, ninth }), fifth, 3), anchorNote, reachSemitones));
            break;

        case VoicingType::rootlessLeftHand:
        case VoicingType::unknown:
        case VoicingType::singleNote:
            if (rich)
            {
                // A fourth note of colour, placed so the whole shape still sits
                // under one hand: the thirteenth goes below the seventh rather
                // than on top of the ninth, where it would put the voicing out
                // of reach.
                voicings.push_back (rootless ({ third, thirteenth, upper, ninth }, 4));
                voicings.push_back (rootless ({ upper, ninth, third, thirteenth }, 4));
                break;
            }

            // The two shapes every other rootless voicing is built from: the A
            // form up from the 3rd, the B form up from the 7th.
            //
            // **A rootless shape's empty slot is filled, not dropped.** With no
            // root in the voicing there are only three notes to begin with, so
            // the A form of a `C+` came back `E D` - two notes, and silent about
            // the one interval that makes the chord augmented. The fifth steps
            // into the slot's own place, which here is the #5 itself. Measured,
            // the augmented triad is the only chord in the catalogue that
            // reaches this, in all twelve keys.
            //
            // The B form needs no such help: its slot is the *bottom* of the
            // stack, so dropping it leaves the shape standing and the filler
            // lands where it should.
            voicings.push_back (rootless ({ third, upper.value_or (fifth), ninth }, 3));
            voicings.push_back (rootless ({ upper, third, thirteenth }, 3));
            break;

        case VoicingType::twoHandedRootless:
            // Guide tones in the left hand, colour in the right.
            if (rich)
            {
                voicings.push_back (twoHanded (chord, distinctOffsets (present ({ third, upper }), fifth, 2), distinctOffsets ({ ninth, third, thirteenth }, fifth, 3), anchorNote, reachSemitones));
                voicings.push_back (twoHanded (chord, distinctOffsets (present ({ upper, third }), fifth, 2), distinctOffsets ({ thirteenth, ninth, fifth }, third, 3), anchorNote, reachSemitones));
                break;
            }

            voicings.push_back (twoHanded (chord, distinctOffsets (present ({ third, upper }), fifth, 2), distinctOffsets ({ ninth, thirteenth }, fifth, 2), anchorNote, reachSemitones));
            voicings.push_back (twoHanded (chord, distinctOffsets (present ({ upper, third }), fifth, 2), distinctOffsets ({ thirteenth, ninth }, fifth, 2), anchorNote, reachSemitones));
            break;

        case VoicingType::solo:
        {
            // Playing alone, nobody else is holding the root down, so the left
            // hand has to - with a partner the register can carry. Then the
            // right hand says what the left could not: the guide tone it is
            // missing first, and the colour above that.
            const auto rootNote = rootAtOrAbove (chord, anchorNote);
            const auto partner = soloPartner (chord, rootNote, scaleMask);
            const auto leftHandSaidTheSeventh = upper.has_value()
                                             && toPitchClass (partner) == toPitchClass (*upper);

            const auto colour = leftHandSaidTheSeventh
                              ? distinctOffsets ({ third, thirteenth, ninth }, fifth, 3)
                              : distinctOffsets (present ({ third, upper, ninth }), fifth, 3);

            // The other way round: the left hand states the root as a bare
            // octave, which is safe in any register, and hands the seventh over
            // to the right along with the rest of the colour.
            const auto octaveColour = distinctOffsets (present ({ third, upper, ninth }), fifth, 3);

            if (rich)
            {
                // The 3rd is the note worth doubling here: it lands a tone or
                // so above the ninth, where the right hand can still reach it,
                // and doubling it is how a solo player fills the space the
                // missing bass player leaves.
                auto fuller = colour;
                fuller.push_back (third);

                auto fullerOctave = octaveColour;
                fullerOctave.push_back (third);

                voicings.push_back (solo (chord, partner, fuller, anchorNote));
                voicings.push_back (solo (chord, semitonesPerOctave, fullerOctave, anchorNote));
                break;
            }

            voicings.push_back (solo (chord, partner, colour, anchorNote));
            voicings.push_back (solo (chord, semitonesPerOctave, octaveColour, anchorNote));
            break;
        }
    }

    return voicings;
}
} // namespace

//==============================================================================
namespace
{
    /*  The search's own rules, kept cheap on purpose.

        `VoicingAnalyzer::analyse` is the richer judge and is not called here:
        it works out a scale suggestion per voicing, and the search looks at
        tens of thousands. Everything below is a comparison of integers, so the
        whole sweep runs in the time one `analyse` would take.

        That is a division of labour rather than a second opinion. These decide
        *whether a voicing is worth offering*; the analyser decides *what to say
        about one a player actually played*, which is a different question
        asked far less often.
    */

    /** Below this, a third or closer turns to mud - the analyser's own
        `lowIntervalLimit` default, and the same number for the same reason. */
    constexpr int muddyBelow = 53;   // F3

    bool everyNoteBelongs (const ChordSymbol& chord, const Voicing& voicing)
    {
        for (auto note : voicing.midiNotes)
            if (! chord.containsPitchClass (toPitchClass (note)))
                return false;

        return true;
    }

    bool guideTonesPresent (const ChordSymbol& chord, const Voicing& voicing)
    {
        /*  **One exception, and the search needs it as much as the reader
            does.** On a dominant 11th the natural 11th stands in for the major
            3rd - they are a minor 9th apart - so demanding the 3rd here meant
            every *searched* voicing of a `C11` contained both, and the app
            would have offered a voicing and said in the same breath that it
            clashes. `VoicingAnalyzer` makes that finding; this is the half that
            stops the search walking into it.

            Only dominant 11ths widen, which is why the funnel counts in
            `docs/DRILLS.md` do not move: an `Fm11`'s third is a whole tone from
            its 11th and stays required. */
        const auto standsIn = chord.eleventhStandsInForTheThird()
                           && voicing.containsPitchClass (toPitchClass (chord.root() + 5));

        for (const auto& tone : chord.guideTones())
        {
            if (standsIn && tone.role == ChordToneRole::third)
                continue;

            if (! voicing.containsPitchClass (toPitchClass (chord.root() + tone.semitones)))
                return false;
        }

        return true;
    }

    bool muddyAtTheBottom (const Voicing& voicing)
    {
        for (std::size_t i = 1; i < voicing.midiNotes.size(); ++i)
            if (voicing.midiNotes[i] < muddyBelow
                && voicing.midiNotes[i] - voicing.midiNotes[i - 1] <= 4)
                return true;

        return false;
    }

    bool fitsTheHands (const Voicing& voicing, const VoicingSearch& search)
    {
        const auto span = voicing.spanInSemitones();

        if (! search.twoHands)
            return span <= search.reachSemitones;

        /*  Two hands: the voicing is split at its widest gap, and each side has
            to fall under one hand. That is where a player's hands actually go -
            the hole in the middle is the gap between them. */
        if (voicing.size() < 2)
            return span <= search.reachSemitones;

        auto widest = 0;
        auto at = std::size_t { 1 };

        for (std::size_t i = 1; i < voicing.midiNotes.size(); ++i)
        {
            const auto gap = voicing.midiNotes[i] - voicing.midiNotes[i - 1];

            if (gap > widest)
            {
                widest = gap;
                at = i;
            }
        }

        const auto lower = voicing.midiNotes[at - 1] - voicing.midiNotes.front();
        const auto upper = voicing.highestNote() - voicing.midiNotes[at];

        return lower <= search.reachSemitones && upper <= search.reachSemitones;
    }

    bool hasAWideGap (const Voicing& voicing, bool twoHands)
    {
        auto wide = 0;

        for (std::size_t i = 1; i < voicing.midiNotes.size(); ++i)
            if (voicing.midiNotes[i] - voicing.midiNotes[i - 1] > semitonesPerOctave)
                ++wide;

        //  With two hands, one such gap is where the hands part company.
        return wide > (twoHands ? 1 : 0);
    }

    bool aGuideToneIsLowest (const ChordSymbol& chord, const Voicing& voicing)
    {
        if (voicing.isEmpty())
            return false;

        const auto lowest = toPitchClass (voicing.lowestNote());

        for (const auto& tone : chord.guideTones())
            if (toPitchClass (chord.root() + tone.semitones) == lowest)
                return true;

        return false;
    }

    /** Accepted or not - the facts first, then whichever opinions are on. */
    /*  **The 3rd and the 11th of a dominant 11th, close enough to clash.**

        A fact rather than one of the opinions below, and the reason is the
        promise the whole hint path rests on: the app must never offer a voicing
        and then remark on it. `VoicingAnalyzer` now says that these two a
        semitone or a minor 9th apart clash, so a search that suggested one
        would be contradicting the reader in the same breath - the same failure
        `readDrill` filters `idiomaticVoicings` to avoid.

        The player may still *play* it, and the reader still accepts it: "it is
        not technically wrong and there are some cases where it can work well."
        What this says is only that the app will not propose it. The threshold
        is the finding's own, so the two cannot disagree about which voicings
        they are talking about.
    */
    bool clashingThirdAndEleventh (const ChordSymbol& chord, const Voicing& voicing)
    {
        if (! chord.eleventhStandsInForTheThird())
            return false;

        const auto thirdClass = toPitchClass (chord.root() + chord.thirdSemitones());
        const auto eleventhClass = toPitchClass (chord.root() + 5);

        for (auto low : voicing.midiNotes)
            for (auto high : voicing.midiNotes)
            {
                if (toPitchClass (low) != thirdClass || toPitchClass (high) != eleventhClass)
                    continue;

                const auto apart = high - low;

                if (apart == 1 || apart == semitonesPerOctave + 1)
                    return true;
            }

        return false;
    }

    bool searchAccepts (const ChordSymbol& chord, const Voicing& voicing,
                        const VoicingSearch& search)
    {
        if (! everyNoteBelongs (chord, voicing))      return false;
        if (! guideTonesPresent (chord, voicing))     return false;
        if (! fitsTheHands (voicing, search))         return false;
        if (muddyAtTheBottom (voicing))               return false;
        if (clashingThirdAndEleventh (chord, voicing)) return false;

        if (search.avoidDoublings && ! voicing.doubledNotes().empty())
            return false;

        /*  A hole bigger than an octave is a hole inside *one hand*. Two hands
            need a gap between them by definition, so the rule is applied to
            each half rather than to the whole - it was rejecting 8,500
            perfectly ordinary two-handed voicings for having hands. */
        if (search.avoidWideGaps && hasAWideGap (voicing, search.twoHands))
            return false;

        /*  A rootless voicing with the root underneath is a rooted voicing, and
            the shape players reach for puts a guide tone there instead. Only
            asked of voicings that leave the root out - with the root present it
            belongs at the bottom, which is the opposite rule. */
        if (search.guideToneAtTheBottom
            && ! voicing.containsPitchClass (chord.root())
            && ! aGuideToneIsLowest (chord, voicing))
            return false;

        return true;
    }

    /** Lower is better. Nothing here rejects; this only orders. */
    int searchCost (const ChordSymbol& chord, const Voicing& voicing,
                    const VoicingSearch& search)
    {
        auto cost = 0;

        //  Tight intervals anywhere are worth a little; low down they are
        //  already refused outright above.
        for (std::size_t i = 1; i < voicing.midiNotes.size(); ++i)
        {
            const auto gap = voicing.midiNotes[i] - voicing.midiNotes[i - 1];

            if (gap <= 2)
                cost += 3;
            else if (gap > 9)
                cost += 2;
        }

        //  How far the hand moves, per voice rather than summed - a summed
        //  distance penalises a shape for having fewer notes, which is the
        //  mistake `compingVoicing` records having made.
        if (! search.previousNotes.empty())
        {
            auto travel = 0;

            for (auto note : voicing.midiNotes)
            {
                auto nearest = semitonesPerOctave * 8;

                for (auto was : search.previousNotes)
                    nearest = std::min (nearest, std::abs (note - was));

                travel += nearest;
            }

            cost += travel / static_cast<int> (voicing.size());
        }

        /*  **Stacked in thirds from the bottom costs, and that is the one
            piece of taste in here.** It is the textbook spelling of a chord and
            nine times in ten not how a pianist voices one - close-position
            thirds are what rootless and quartal shapes exist to get away from.

            An earlier version of this function rewarded a *fuller* voicing
            instead, on the theory that more of the chord is easier to hear.
            That was wrong and the measurement said so: it put five-note
            close-position stacks at the top of the list, which is exactly the
            voicing this now penalises.

            It is deliberately the only opinion about *ordering* here. Ranking
            by what players actually play is not something rules can do - see
            the note in `docs/DRILLS.md` - and more heuristics piled up here
            would be guesses wearing a number. */
        auto allThirds = voicing.size() >= 3;

        for (std::size_t i = 1; i < voicing.midiNotes.size() && allThirds; ++i)
        {
            const auto gap = voicing.midiNotes[i] - voicing.midiNotes[i - 1];
            allThirds = gap == 3 || gap == 4;
        }

        if (allThirds)
            cost += 6;

        (void) chord;
        return cost;
    }

    /** Walks every voicing of @p chord inside @p search, calling @p visit.

        @p visit returns whether to carry on, so a caller that only wants to
        know whether *one* voicing exists stops at it rather than enumerating
        half a million note sets to answer yes.
    */
    template <typename Fn>
    void sweepVoicings (const ChordSymbol& chord, const VoicingSearch& search, Fn&& visit)
    {
        std::vector<int> available;

        for (auto note = search.lowestNote; note <= search.highestNote; ++note)
            if (chord.containsPitchClass (toPitchClass (note)))
                available.push_back (note);

        const auto count = available.size();

        if (count == 0 || count > 32)
            return;

        const auto fewest = std::max (1, search.fewestNotes);
        const auto most = std::min (search.mostNotes, static_cast<int> (count));

        for (std::uint32_t mask = 1; mask < (1u << count); ++mask)
        {
            const auto bits = __builtin_popcount (mask);

            if (bits < fewest || bits > most)
                continue;

            std::vector<int> notes;
            notes.reserve (static_cast<std::size_t> (bits));

            for (std::size_t i = 0; i < count; ++i)
                if (mask & (1u << i))
                    notes.push_back (available[i]);

            //  Cheapest rejection first, before a Voicing is even built.
            if (notes.back() - notes.front() > search.reachSemitones * (search.twoHands ? 3 : 1))
                continue;

            if (! visit (Voicing::fromNotes (std::move (notes))))
                return;
        }
    }
}

std::vector<Voicing> voicingsWithin (const ChordSymbol& chord, VoicingSearch search)
{
    return voicingsWithin (chord, std::move (search), {});
}

std::vector<Voicing> voicingsWithin (const ChordSymbol& chord, VoicingSearch search,
                                     const std::function<bool (const Voicing&)>& alsoWanted)
{
    std::vector<std::pair<int, Voicing>> kept;

    sweepVoicings (chord, search, [&] (Voicing voicing)
    {
        if (searchAccepts (chord, voicing, search) && (! alsoWanted || alsoWanted (voicing)))
            kept.push_back ({ searchCost (chord, voicing, search), std::move (voicing) });

        return true;
    });

    std::stable_sort (kept.begin(), kept.end(),
                      [] (const auto& a, const auto& b) { return a.first < b.first; });

    std::vector<Voicing> best;
    const auto wanted = static_cast<std::size_t> (std::max (0, search.most));

    for (auto& entry : kept)
    {
        if (best.size() >= wanted)
            break;

        best.push_back (std::move (entry.second));
    }

    return best;
}

std::size_t countVoicingsWithin (const ChordSymbol& chord, VoicingSearch search)
{
    std::size_t accepted = 0;

    sweepVoicings (chord, search, [&] (const Voicing& voicing)
    {
        if (searchAccepts (chord, voicing, search))
            ++accepted;

        return true;
    });

    return accepted;
}

bool anyVoicingWithin (const ChordSymbol& chord, VoicingSearch search,
                       const std::function<bool (const Voicing&)>& alsoWanted)
{
    auto found = false;

    sweepVoicings (chord, search, [&] (const Voicing& voicing)
    {
        if (searchAccepts (chord, voicing, search) && (! alsoWanted || alsoWanted (voicing)))
            found = true;

        return ! found;
    });

    return found;
}

} // namespace jazz::core

#include "jazz/core/Transitions.h"

#include "jazz/core/VoicingAnalyzer.h"

#include <algorithm>

namespace jazz::core
{

namespace
{
    /*  Chord builders, local on purpose. `Reharmonizer.cpp` has its own set in
        its own anonymous namespace, and these are one-line wrappers over
        `ChordSymbol::build` rather than rules - which is the line `src/Wire.h`
        already draws: a helper one domain uses stays beside the call that wants
        it, and only what two callers in two files need gets shared.
    */
    ChordSymbol dominant (PitchClass root, std::vector<Extension> extensions = {})
    {
        return ChordSymbol::build (root, ChordQuality::dominant, SeventhType::minor,
                                   std::move (extensions));
    }

    ChordSymbol minorSeventh (PitchClass root)
    {
        return ChordSymbol::build (root, ChordQuality::minor, SeventhType::minor);
    }

    /*  Spelled sharp, because every diminished chord here is reached by a bass
        rising into its target - the same reason `Reharmonizer.cpp` gives for
        C#dim7 between Cmaj7 and Dm7 rather than Dbdim7.
    */
    ChordSymbol diminishedSeventh (PitchClass root)
    {
        return ChordSymbol::build (root, ChordQuality::diminished, SeventhType::diminished)
            .withAccidental (Accidental::sharps);
    }

    ChordSymbol majorTriad (PitchClass root)
    {
        return ChordSymbol::build (root, ChordQuality::major, SeventhType::none);
    }

    /*  The two chords in the middle of the augmented line cliche, and the only
        place in this file that needs either. The 5th is raised, then it becomes
        a 6th, which is why the first is a quality and the second an extension:
        `C+` is a chord whose fifth has moved, `C6` is a major triad with a note
        added on top.
    */
    ChordSymbol augmentedTriad (PitchClass root)
    {
        return ChordSymbol::build (root, ChordQuality::augmented, SeventhType::none);
    }

    ChordSymbol majorSixth (PitchClass root)
    {
        return ChordSymbol::build (root, ChordQuality::major, SeventhType::none,
                                   { Extension::six });
    }

    /*  A ninth on the minor, which is what separates gospel's ii from bebop's -
        see the 2-5 into the four below. */
    ChordSymbol minorNinth (PitchClass root)
    {
        return ChordSymbol::build (root, ChordQuality::minor, SeventhType::minor,
                                   { Extension::nine });
    }

    ChordSymbol suspendedNinth (PitchClass root)
    {
        return ChordSymbol::build (root, ChordQuality::suspended, SeventhType::minor,
                                   { Extension::nine });
    }

    /** Ordering within a family: the further out, the further down. */
    int difficultyRank (SubstitutionDifficulty difficulty)
    {
        switch (difficulty)
        {
            case SubstitutionDifficulty::safe:     return 0;
            case SubstitutionDifficulty::advanced: return 1;
            case SubstitutionDifficulty::risky:    return 2;
        }

        return 3;
    }

    bool isMajorish (const ChordSymbol& chord)
    {
        return chord.quality() == ChordQuality::major;
    }

    /*  **Sharing a root is not being the same chord**, and conflating the two
        was a real bug rather than a near miss: it suppressed the V in front of
        `Gm11 -> Cmaj7`, where going Gm11 - G7 - Cmaj7 is an ordinary move and
        one of the more useful things to show a player.

        So "do not offer what is already there" compares the root *and* the
        quality. `Reharmonizer.cpp`'s own version of this guard is root-only,
        which is defensible there because the bar's chord is the one being
        replaced; here both chords stay, so the test has to be stricter.
    */
    bool alreadyThere (const ChordSymbol& from, const ChordSymbol& candidate)
    {
        return from.root() == candidate.root() && from.quality() == candidate.quality();
    }

    /*  The interval from one root up to the other, 0-11. Every predicate in
        this file is stated as an offset from the *target's* root, because that
        is what the research found most devices actually key on.
    */
    int upFrom (const ChordSymbol& from, const ChordSymbol& to)
    {
        return static_cast<int> (toPitchClass (to.root() - from.root()));
    }
}

std::string Transition::insertText() const
{
    std::string text;

    for (std::size_t i = 0; i < inserts.size(); ++i)
    {
        if (i > 0)
            text += " ";

        text += inserts[i].toString();
    }

    return text;
}

std::string diminishedRelationName (DiminishedRelation relation)
{
    switch (relation)
    {
        case DiminishedRelation::commonTone:     return "Common-tone diminished";
        case DiminishedRelation::upperNeighbour: return "Upper neighbour or descending passing";
        case DiminishedRelation::dominantFamily: break;
    }

    return "Leading-tone diminished";
}

DiminishedRelation diminishedRelationTo (PitchClass diminishedRoot, PitchClass targetRoot)
{
    /*  The whole theorem, in one expression. A diminished seventh's four roots
        are all congruent mod 3, so the collection is identified by that residue
        alone - which is why this takes a root and not a chord. T-1, T and T+1
        are three consecutive residues, so exactly one of them lands in any
        given collection.
    */
    const auto collection = static_cast<int> (diminishedRoot) % 3;
    const auto target = static_cast<int> (targetRoot) % 3;

    if (collection == target)
        return DiminishedRelation::commonTone;

    // ((T - 1) - root) % 3 == 0 means the collection holds the leading tone.
    if (((target - collection) + 3) % 3 == 1)
        return DiminishedRelation::dominantFamily;

    return DiminishedRelation::upperNeighbour;
}

bool canBeApproached (const ChordSymbol& chord)
{
    switch (chord.quality())
    {
        case ChordQuality::major:
        case ChordQuality::minor:
        case ChordQuality::dominant:
        case ChordQuality::suspended:
        case ChordQuality::minorMajor:
            return true;

        case ChordQuality::halfDiminished:
        case ChordQuality::diminished:
        case ChordQuality::augmented:
            return false;
    }

    return false;
}

std::vector<Transition> transitionsBetween (const ChordSymbol& from, const ChordSymbol& to,
                                            std::optional<ReharmStyle> style)
{
    std::vector<Transition> transitions;

    const auto add = [&transitions, &from, &to] (Transition transition)
    {
        /*  Measured, never claimed - see the comment on the field. The cost of
            an empty insert is the cost of the move the player was given.
        */
        transition.voiceLeadingCost = transition.inserts.empty()
                                        ? voiceLeadingCost (from, to)
                                        : voiceLeadingCost (transition.inserts.back(), to);

        transitions.push_back (std::move (transition));
    };

    const auto target = to.root();
    const auto fifthAbove = toPitchClass (target + 7);
    const auto approachable = canBeApproached (to);
    const auto theV = dominant (fifthAbove);

    if (approachable && ! alreadyThere (from, theV))
    {
        add ({ "Secondary dominant",
               { theV },
               "The dominant of where you are going. Its 3rd and 7th are the two notes that "
               "pull hardest into " + to.toString() + ", which is why this is the plainest "
               "answer and the one to know first.",
               SubstitutionDifficulty::safe,
               ReharmStyle::common,
               SubstitutionFamily::dominantFunction });
    }

    /*  **The altered V into a minor target, which is the project owner's own
        answer to `Gm11 -> Fm11` and the reason this device is here at all.**

        Measured rather than taken on trust: over an Fm11 target, `C7#9#5` is
        {C, E, Ab, Bb, Eb}, and four of those five - C, Ab, Bb, Eb - are already
        tones of the target. The only foreign note is the 3rd, and it sits a
        semitone from two target tones. The rule generalises because the two
        alterations are chosen *as* the target's own notes: #5 is the target's
        b3 and #9 is its b7. A flat 9th would be the target's b6, which a minor
        11th does not contain, which is why this is #9#5 and not b9.

        Minor targets only, for that reason. Gospel pedagogy overstates it as
        "altered dominants resolve to minor chords" - plainly false, since
        altered dominants into major tonics are everywhere in bebop - so what is
        encoded is the narrow structural claim and not the teaching one. See
        `docs/research/TRANSITIONS.md` part two.
    */
    if (to.quality() == ChordQuality::minor && ! alreadyThere (from, theV))
    {
        add ({ "Altered dominant",
               { dominant (fifthAbove, { Extension::sharpNine, Extension::sharpFive }) },
               "The same V, with the two alterations that are already notes of "
                   + to.toString() + " - the #5 is its 3rd and the #9 is its 7th. Four of the "
                     "five notes are shared, so the hand barely moves.",
               SubstitutionDifficulty::advanced,
               ReharmStyle::bebop,
               SubstitutionFamily::dominantFunction });
    }

    const auto theTwo = minorSeventh (toPitchClass (target + 2));

    if (approachable && ! alreadyThere (from, theTwo))
    {
        add ({ "Its ii-V",
               { theTwo, theV },
               "The target's own ii-V. Two chords instead of one buys the 7th-to-3rd chain "
               "across both root motions, which is what a bebop line walks down.",
               SubstitutionDifficulty::safe,
               ReharmStyle::bebop,
               SubstitutionFamily::dominantFunction });
    }

    if (approachable)
    {
        const auto semitoneAbove = toPitchClass (target + 1);

        add ({ "Chromatic approach dominant",
               { dominant (semitoneAbove, { Extension::sharpEleven }) },
               "A dominant a semitone above slides down into " + to.toString()
                   + ". These are the same notes as the tritone substitute of its V - the two "
                     "share a tritone - so the device has both names and only the bass tells "
                     "them apart.",
               SubstitutionDifficulty::advanced,
               ReharmStyle::bebop,
               SubstitutionFamily::passingChord });

        add ({ "Tritone ii-V",
               { minorSeventh (toPitchClass (target + 8)), dominant (semitoneAbove) },
               "The whole ii-V a tritone from the target's own, so the bass walks down a "
               "semitone into " + to.toString() + " instead of falling a fifth.",
               SubstitutionDifficulty::advanced,
               ReharmStyle::bebop,
               SubstitutionFamily::dominantFunction });

        /*  **Not the tritone ii-V above, and the two are easy to confuse.**
            That one is the ii-V *of* the chord a semitone above the target -
            m7 at +8 with its dominant at +1. This is the whole ii-V bodily
            transposed a semitone up from the target's own, so both chords slide
            down a semitone together: m7 at +1 with its dominant at +6.

            It came here from `Reharmonizer::substitutionsFor`, which had it and
            this file did not - the merge that made the two agree ran in both
            directions. */
        add ({ "Chromatic ii-V approach",
               { minorSeventh (semitoneAbove), dominant (toPitchClass (target + 6)) },
               "The target's own ii-V, moved up a semitone, so both chords slide down together "
               "into " + to.toString() + " instead of resolving to it.",
               SubstitutionDifficulty::advanced,
               ReharmStyle::bebop,
               SubstitutionFamily::passingChord });

        add ({ diminishedRelationName (DiminishedRelation::dominantFamily),
               { diminishedSeventh (toPitchClass (target + 11)) },
               "The diminished seventh built on the note below " + to.toString()
                   + ". It is a rootless dominant with a flat 9th, so it pulls the same way "
                     "while keeping the line stepwise.",
               SubstitutionDifficulty::safe,
               ReharmStyle::common,
               SubstitutionFamily::passingChord });
    }

    /*  **The backdoor needs a major target**, which is not a preference: the b7
        of the backdoor dominant falls to the target's 3rd, and into a minor
        chord that note is already the b3. The research confirms the restriction
        and `Reharmonizer.cpp` has had it as `isMajorish (*next)` all along; what
        it declined was calling the minor version a backdoor at all.
    */
    if (isMajorish (to))
    {
        const auto toneBelow = toPitchClass (target + 10);

        add ({ "Backdoor dominant",
               { dominant (toneBelow) },
               "Approaches from a whole tone below instead of from its own V. The b7 of this "
               "chord falls a semitone to the 3rd of " + to.toString() + ".",
               SubstitutionDifficulty::advanced,
               ReharmStyle::bebop,
               SubstitutionFamily::dominantFunction });

        add ({ "Backdoor ii-V",
               { minorSeventh (toPitchClass (target + 5)), dominant (toneBelow) },
               "The backdoor with its own minor iv in front of it, borrowed from the parallel "
               "minor. This is the cell in Lady Bird and Stella by Starlight.",
               SubstitutionDifficulty::advanced,
               ReharmStyle::bebop,
               SubstitutionFamily::modalInterchange });
    }

    /*  The one device whose insert is computed from `from` rather than from the
        target - which is why its predicate is about the pair and not about the
        target's quality.
    */
    if (upFrom (from, to) == 2)
    {
        add ({ "Diminished passing chord",
               { diminishedSeventh (toPitchClass (from.root() + 1)) },
               "The roots are a whole tone apart, so a diminished seventh between them walks "
               "the bass chromatically. It shares four notes with the secondary dominant, so "
               "it pulls the same way.",
               SubstitutionDifficulty::safe,
               ReharmStyle::bebop,
               SubstitutionFamily::passingChord });
    }

    /*  **Nothing at all is an answer**, and this is the device that proves
        `inserts` had to be a list rather than a chord. Tadd Dameron's turnaround
        goes straight from one major 7th to another a minor third away; the
        shared tone carries it and anything inserted gets in the way.
    */
    const auto mediant = upFrom (from, to);

    if (isMajorish (from) && isMajorish (to) && (mediant == 3 || mediant == 8))
    {
        add ({ "Go straight there",
               {},
               "A chromatic mediant: the roots are a minor third apart and the chords share a "
               "note, which is enough to carry the move on its own. This is the Lady Bird "
               "turnaround, and putting a chord in the gap is what spoils it.",
               SubstitutionDifficulty::safe,
               ReharmStyle::bebop,
               SubstitutionFamily::chromaticMediant });
    }

    //==========================================================================
    /*  **Gospel**, the second vocabulary, and all six come from
        `docs/research/TRANSITIONS.md` - part one's style section writes each one
        out and part two says which is irreducible and which is the minimum
        insert. Every offset below was checked against the research's own worked
        example before it was written here.

        **Four of the six are gated on the root interval**, which is what keeps
        them out of bars they have nothing to say about: the two walk-ups and
        the line cliche want the bass rising a fourth into the target, and the
        sharp-four return wants a fourth above it. Only the two below are
        target-anchored.
    */
    if (approachable)
    {
        /*  **Gospel's 2-5, which is not bebop's.** The same *shape* as
            `Its ii-V` above and deliberately a separate rule rather than a
            retag, because the chords differ: the ii takes a 9th and the
            dominant takes b9 and b13. The research writes it
            `C13 -> Gm9 -> C7(b9,b13) -> Fmaj9`, and Griggs' own phrasing is
            that a 2-5-1 into any tone of the scale gives you passing chords to
            that tone.

            A later reader will reasonably want to merge this with `Its ii-V`.
            What it shares is the root motion; what it does not share is a
            single chord, which is the same relationship `Tritone ii-V` and
            `Chromatic ii-V approach` already have to each other. */
        add ({ "The 2-5 into the four",
               { minorNinth (toPitchClass (target + 2)),
                 dominant (fifthAbove, { Extension::flatNine, Extension::flatThirteen }) },
               "Tonicise the target with its own 2-5, and colour the dominant - the b9 and b13 "
               "are what make it gospel rather than bebop, where the same two roots take plain "
               "chords.",
               SubstitutionDifficulty::advanced,
               ReharmStyle::gospel,
               SubstitutionFamily::dominantFunction });

        /*  Part two's canonical two-chord form for gospel: suspend, then alter.
            The suspension delays the 3rd and the alteration arrives late, which
            is Lins' trick one style over and the reason this is two chords
            rather than one dominant with everything on it. */
        add ({ "Suspend it, then alter it",
               { suspendedNinth (fifthAbove),
                 dominant (fifthAbove, { Extension::sharpNine, Extension::flatThirteen }) },
               "One dominant twice: the 4th holds the 3rd back, then the alterations land. The "
               "root never moves, so all the motion is inside the chord.",
               SubstitutionDifficulty::advanced,
               ReharmStyle::gospel,
               SubstitutionFamily::dominantFunction });
    }

    /*  **The bass rises a fourth into the target**, which is the gate all three
        of these share and the reason they are not offered everywhere. The
        research's examples are I to IV; the structural content is the bass
        walking up a fourth, so it holds wherever that interval does.
    */
    if (upFrom (from, to) == 5 && isMajorish (to))
    {
        /*  **The walk-up, and part two calls it irreducible** - "needs at least
            three bass steps", so one inverted triad is not a walk-up and this
            cannot be reduced to a single insert the way the others can. The
            research's own form is `C -> Bb/D -> C/E -> Fmaj7`: the bass climbs
            1-2-3-4 while the hand plays inverted triads above it. */
        add ({ "The walk-up",
               { majorTriad (toPitchClass (target + 5)).overBass (toPitchClass (target + 9)),
                 majorTriad (toPitchClass (target + 7)).overBass (toPitchClass (target + 11)) },
               "The bass climbs a fourth into " + to.toString()
                   + " while the hand plays triads over it. Two chords is the fewest this works "
                     "with - one inverted triad is not a walk-up.",
               SubstitutionDifficulty::safe,
               ReharmStyle::gospel,
               SubstitutionFamily::bassMotion });

        /*  The same bass line with a diminished seventh on each passing note -
            "each diminished chord is a dominant in disguise", which is why this
            pulls harder than the triads do. */
        add ({ "The diminished walk-up",
               { diminishedSeventh (toPitchClass (target + 9)),
                 diminishedSeventh (toPitchClass (target + 11)) },
               "The same climb, with a diminished seventh on each step. Every one of them is a "
               "dominant in disguise, so the line pulls where the plain triads only walk.",
               SubstitutionDifficulty::safe,
               ReharmStyle::gospel,
               SubstitutionFamily::passingChord });

        /*  **The augmented line cliche, and one of only two devices in this
            file whose chords are built from `from`.** The research writes it
            `C -> C+ -> C6 -> C7 -> F`: the 5th climbs G-G#-A-Bb over a bass
            that never moves, and by the end the chord has become the dominant
            of where you are going.

            Fifteen of the seventeen are anchored on the *target* - `target +
            5`, `target + 9` and so on - because that is what the research
            found most of them key on. This one cannot be: the whole figure
            sits on the chord you are leaving, and what makes it a line is that
            its root does not move. So it is built on `from.root()`, which only
            the diminished passing chord does besides. Plenty of *gates* read
            `from` - `upFrom` and `alreadyThere` both do - but that is asking
            where you are coming from, not spelling a chord out of it.

            `isMajorish (from)` as well as the gate's own `isMajorish (to)`:
            the line starts by raising a *major* triad's fifth, and a minor or
            dominant chord has no such fifth to raise.

            **It was absent until the voicing generator could voice an
            augmented triad.** `idiomaticVoicings (G+, rootlessLeftHand)`
            offered `B3 E4 A4` - an E in neither G augmented nor the whole-tone
            scale - so the round trip rejected it, as it should. The generator
            asks the chord's own scale for the form of a tension now, so `G+`
            comes back `B Eb A` and the device round trips. */
        if (isMajorish (from))
            add ({ "The augmented line",
                   { augmentedTriad (from.root()),
                     majorSixth (from.root()),
                     dominant (from.root()) },
                   "The 5th climbs a semitone at a time over a bass that never moves, and by the "
                   "last step the chord has turned into the dominant of " + to.toString() + ".",
                   SubstitutionDifficulty::safe,
                   ReharmStyle::gospel,
                   //  **Not `bassMotion`**, which this sits next to and reads
                   //  like: that family is "same harmony, different note
                   //  underneath", and here the bass is the one thing that does
                   //  not move. These are chords inserted on the way, which is
                   //  `passingChord`'s own wording.
                   SubstitutionFamily::passingChord });
    }

    /*  **Coming back the other way**, from a fourth above - the research's
        `F -> F#dim7 -> C/G -> G7 -> C`. The diminished chord is spelled sharp
        because the bass is rising into the target's own 5th, which is what
        `diminishedSeventh` here already does.
    */
    if (upFrom (from, to) == 7 && isMajorish (to))
    {
        add ({ "The sharp-four return",
               { diminishedSeventh (toPitchClass (target + 6)),
                 majorTriad (target).overBass (fifthAbove),
                 dominant (fifthAbove) },
               "Walks back up out of the four: a diminished seventh, then the target over its "
               "own 5th, then the dominant. The bass rises a semitone and then sits.",
               SubstitutionDifficulty::advanced,
               ReharmStyle::gospel,
               SubstitutionFamily::passingChord });
    }

    /*  **`common` survives every filter**, which is not a detail: it means
        *belongs to no particular vocabulary, offer it whatever was asked for*,
        and `Reharmonizer.cpp` has always filtered this way. Dropping it instead
        took the plain V out of a bebop set - so `Dm7 -> Cmaj7` led with a
        tritone ii-V and never mentioned G7, which is the one answer a player
        needs first. Measured on the set, not reasoned about.
    */
    if (style.has_value())
    {
        const auto wanted = *style;

        transitions.erase (std::remove_if (transitions.begin(), transitions.end(),
                                           [wanted] (const Transition& transition)
                                           {
                                               return transition.style != wanted
                                                   && transition.style != ReharmStyle::common;
                                           }),
                           transitions.end());
    }

    /*  Grouped by family, nearest the original harmony first, so the list reads
        as a path from safe ground outwards rather than a flat pile of options -
        the same ordering `substitutionsFor` uses, and a display convention
        rather than a tie-break. See the header.
    */
    std::stable_sort (transitions.begin(), transitions.end(),
                      [] (const Transition& a, const Transition& b)
                      {
                          if (a.family != b.family)
                              return a.family < b.family;

                          if (a.difficulty != b.difficulty)
                              return difficultyRank (a.difficulty) < difficultyRank (b.difficulty);

                          return a.voiceLeadingCost < b.voiceLeadingCost;
                      });

    return transitions;
}

namespace
{
    /*  **One reader of "do these notes say this chord", and it is not here.**
        `VoicingAnalyzer` answers it everywhere else in the app, so recognition
        asks it rather than comparing pitch-class sets itself - otherwise a
        chord that counts in a drill could fail to count in a transition, which
        is the same class of bug as the app teaching a figure and then marking
        a player for playing it.

        Read permissively, which is the engine's own default and the right
        reading for recognition: somebody voicing G7 with a 9th in it has still
        played G7, and a strict reading would refuse the voicings players
        actually use. `includeExamples` is off because only the verdict matters.
    */
    bool saysTheChord (const Voicing& voicing, const ChordSymbol& chord)
    {
        VoicingAnalyzer::Options options;
        options.includeExamples = false;

        return VoicingAnalyzer { options }.analyse (voicing, chord).matchesChord;
    }

    /** The pitch classes a voicing sounds, each once, ascending. */
    std::vector<int> pitchClassesOf (const Voicing& voicing)
    {
        std::vector<int> classes;

        for (const auto note : voicing.midiNotes)
        {
            const auto pitch = static_cast<int> (toPitchClass (note));

            if (std::find (classes.begin(), classes.end(), pitch) == classes.end())
                classes.push_back (pitch);
        }

        std::sort (classes.begin(), classes.end());

        return classes;
    }

    /*  How far one voicing is from spelling a chord, as the smallest edit that
        would get it there - and **only ever consulted when nothing matched**,
        per the rule on `TransitionReading::nearMiss`.

        Deliberately a short list of cases rather than a general edit distance:
        the point is to produce the sentence a teacher would say, and "your bass
        is a step high" is useful where "distance 2" is not.
    */
    std::string missedBy (const Voicing& voicing, const ChordSymbol& chord)
    {
        const auto played = pitchClassesOf (voicing);
        const auto wanted = [&chord]
        {
            std::vector<int> classes;

            for (auto pitch = 0; pitch < 12; ++pitch)
                if ((chord.pitchClassMask() & (1u << pitch)) != 0)
                    classes.push_back (pitch);

            return classes;
        }();

        std::vector<int> extra;
        std::vector<int> missing;

        for (const auto pitch : played)
            if (std::find (wanted.begin(), wanted.end(), pitch) == wanted.end())
                extra.push_back (pitch);

        for (const auto pitch : wanted)
            if (std::find (played.begin(), played.end(), pitch) == played.end())
                missing.push_back (pitch);

        /*  Right notes, wrong note underneath. Reported first because the bass
            is what resolves most collisions, and because it is the one case
            where the player has the chord and not the voicing. */
        if (extra.empty() && missing.empty())
            return "the right notes for " + chord.toString()
                 + ", but not with that note underneath";

        //  One note out of place, which is the commonest real slip.
        if (extra.size() == 1 && missing.size() == 1)
        {
            const auto gap = std::min (((extra.front() - missing.front()) + 12) % 12,
                                       ((missing.front() - extra.front()) + 12) % 12);

            if (gap == 1)
                return "one note a semitone off " + chord.toString();

            return "one note away from " + chord.toString();
        }

        if (extra.empty() && missing.size() == 1)
            return "one note short of " + chord.toString();

        if (missing.empty() && extra.size() == 1)
            return "one note more than " + chord.toString();

        return "";
    }

    /*  A pair from two symbols. A symbol in this file that will not parse is a
        typo here rather than anything a caller did, so it comes out as a pair
        of the chord it could read - and the test that every pair's chords
        round-trip is what catches it.
    */
    TransitionTask pair (const std::string& from, const std::string& to)
    {
        TransitionTask task;

        if (const auto parsed = ChordSymbol::parse (from))
            task.from = *parsed;

        if (const auto parsed = ChordSymbol::parse (to))
            task.to = *parsed;

        return task;
    }
}

TransitionReading recogniseTransition (const ChordSymbol& from, const ChordSymbol& to,
                                       const std::vector<Voicing>& played,
                                       std::optional<ReharmStyle> style)
{
    TransitionReading reading;

    const auto candidates = transitionsBetween (from, to, style);

    for (const auto& candidate : candidates)
    {
        if (candidate.inserts.size() != played.size())
            continue;

        auto spellsAll = true;

        for (std::size_t i = 0; i < played.size(); ++i)
            if (! saysTheChord (played[i], candidate.inserts[i]))
                spellsAll = false;

        if (spellsAll)
            reading.couldBe.push_back (candidate);
    }

    /*  **Every survivor, and the function when they all share one.** Two
        devices spelling the same notes is the normal case rather than the
        exception - a rootless shell is the V and its tritone substitute at once
        - so what a shell can say with certainty is that a dominant arrived,
        never which one.
    */
    if (! reading.couldBe.empty())
    {
        reading.allLeadWithADominant =
            std::all_of (reading.couldBe.begin(), reading.couldBe.end(),
                         [] (const Transition& transition)
                         {
                             if (transition.inserts.empty())
                                 return false;

                             const auto quality = transition.inserts.back().quality();

                             /*  A diminished seventh counts: it is a rootless
                                 dominant with a flat 9th, which is why
                                 `diminishedRelationTo` calls its first case the
                                 dominant family. A suspended chord counts only
                                 with a flat 7th under it, the same test
                                 `Reharmonizer.cpp`'s own `isDominant` makes. */
                             return quality == ChordQuality::dominant
                                 || quality == ChordQuality::diminished
                                 || (quality == ChordQuality::suspended
                                     && transition.inserts.back().seventh() == SeventhType::minor);
                         });

        return reading;
    }

    /*  Nothing matched, so and only so, look for what was nearly right. The
        guard is the rule rather than an optimisation - see the field's comment,
        and the counterexample behind it.

        Only single-chord devices are compared, because "one note off, in the
        second of two chords" is a sentence nobody wants and the shell has the
        sequence if it ever does.
    */
    if (played.size() == 1)
    {
        for (const auto& candidate : candidates)
        {
            if (candidate.inserts.size() != 1)
                continue;

            const auto missed = missedBy (played.front(), candidate.inserts.front());

            if (! missed.empty())
            {
                reading.nearMiss = candidate.name + " - " + missed;
                break;
            }
        }
    }

    return reading;
}

const std::vector<TransitionSet>& transitionSets()
{
    static const std::vector<TransitionSet> catalogue = []
    {
        std::vector<TransitionSet> built;

        /*  **One set, and the pairs are chosen so that each puts a different
            device in front of the player** rather than to cover the keys. The
            devices are the engine's; what this list decides is which questions
            are worth being asked, which is the same judgement `drillSets()`
            makes about chords.

            Bebop first because it is the one style where the research, the
            sourcing and the existing reharmoniser rules all agree - see
            `docs/research/TRANSITIONS.md`.
        */
        TransitionSet bebop;

        bebop.key = "bebop-transitions";
        bebop.name = "Bebop transitions";
        bebop.summary = "Two chords, and the ways a bebop player gets across. "
                        "Nothing is marked here - work it out, then see what the engine knows.";
        bebop.styleKey = "bebop";
        bebop.pairs = {
            //  The ii to the I, where the V is the whole answer.
            pair ("Dm7", "Cmaj7"),

            //  Not the ii, and the V still belongs between. This is the pair
            //  that caught the root-versus-quality bug in `alreadyThere`.
            pair ("Gm7", "Cmaj7"),

            //  A whole tone apart, so the diminished passing chord appears.
            pair ("Cmaj7", "Dm7"),

            //  Up a minor third between two major 7ths: Tadd Dameron's
            //  turnaround, where going straight there is the answer and
            //  anything inserted spoils it.
            pair ("Cmaj7", "Ebmaj7"),

            //  A major target a fifth up, so the backdoor is on offer beside
            //  the V - the two ways into a tonic.
            pair ("Fmaj7", "Cmaj7"),

            //  A minor target, which is where the altered dominant appears.
            pair ("Am7", "Dm7"),

            //  The pair this feature was specified with, and the owner's own
            //  answer to it is one of the devices offered.
            pair ("Gm11", "Fm11")
        };

        built.push_back (std::move (bebop));

        /*  **Gospel, and its pairs are chosen by what they reach.** Four of its
            six devices are gated on the root interval - the two walk-ups and
            the line cliche want the bass rising a fourth into the target, the
            sharp-four return wants a fourth above - so a set of ii-V-I pairs
            would reach only two of them and call it a vocabulary. That is the
            hole `ReharmonizerTests`' "every style in the menu has rules behind
            it" exists to catch, one level up.

            So: the first two pairs are I to IV and IV to I, which is what the
            research's whole gospel section is about, and the rest reach the
            target-anchored two over different qualities.
        */
        TransitionSet gospel;

        gospel.key = "gospel-transitions";
        gospel.name = "Gospel transitions";
        gospel.summary = "Walk-ups, passing diminished chords and a 2-5 into the four. "
                         "Nothing is marked here - work it out, then see what the engine knows.";
        gospel.styleKey = "gospel";
        gospel.pairs = {
            //  I to IV, which the research's seven-step ladder is entirely
            //  about: both walk-ups and the line cliche live here.
            pair ("Cmaj7", "Fmaj7"),

            //  And back out of the four, which is the sharp-four return.
            pair ("Fmaj7", "Cmaj7"),

            //  A fourth up from a dominant rather than a major chord - the same
            //  walk-up, since the gate is the bass interval and not the quality
            //  of what you are leaving.
            pair ("G7", "Cmaj7"),

            //  Minor targets, where only the target-anchored two apply and the
            //  dominant takes its alterations.
            pair ("Cmaj7", "Dm7"),
            pair ("Cmaj7", "Am7")
        };

        built.push_back (std::move (gospel));

        return built;
    }();

    return catalogue;
}

} // namespace jazz::core

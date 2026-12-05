#include "jazz/core/Transitions.h"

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

        return built;
    }();

    return catalogue;
}

} // namespace jazz::core

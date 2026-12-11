#include "TestFramework.h"
#include "jazz/core/Transitions.h"

#include <algorithm>
#include <set>
#include <string>

using namespace jazz::core;

namespace
{
    ChordSymbol chordFrom (const std::string& text)
    {
        const auto chord = ChordSymbol::parse (text);
        CHECK (chord.has_value());
        return *chord;
    }

    const Transition* find (const std::vector<Transition>& transitions, const std::string& name)
    {
        const auto found = std::find_if (transitions.begin(), transitions.end(),
                                         [&name] (const Transition& transition)
                                         {
                                             return transition.name == name;
                                         });

        return found == transitions.end() ? nullptr : &*found;
    }

    std::vector<Transition> between (const std::string& from, const std::string& to,
                                     std::optional<ReharmStyle> style = std::nullopt)
    {
        return transitionsBetween (chordFrom (from), chordFrom (to), style);
    }

    /** Semitones from @p to's root up to @p chord's root, 0-11. */
    int offsetFromTarget (const ChordSymbol& chord, const ChordSymbol& to)
    {
        return static_cast<int> (toPitchClass (chord.root() - to.root()));
    }
}

TEST ("transitions: diminished partition is exhaustive and exclusive")
{
    /*  The theorem the header claims, checked rather than asserted: for every
        target and every collection, exactly one of T-1, T, T+1 is in that
        collection, and `diminishedRelationTo` names which.

        This is the only honest way to hold a claim of the form "exactly one,
        always" - there are 144 pairs and they all have to agree.
    */
    for (auto target = 0; target < 12; ++target)
    {
        for (auto root = 0; root < 12; ++root)
        {
            // The four roots of this collection, independent of the function.
            std::set<int> collection;

            for (auto step = 0; step < 4; ++step)
                collection.insert ((root + 3 * step) % 12);

            const auto holdsLeadingTone = collection.count (((target - 1) + 12) % 12) > 0;
            const auto holdsTarget      = collection.count (target) > 0;
            const auto holdsUpper       = collection.count ((target + 1) % 12) > 0;

            // Exactly one relation, every time. This is the partition itself.
            CHECK (static_cast<int> (holdsLeadingTone)
                       + static_cast<int> (holdsTarget)
                       + static_cast<int> (holdsUpper)
                   == 1);

            const auto relation = diminishedRelationTo (toPitchClass (root), toPitchClass (target));

            if (holdsLeadingTone)
                CHECK (relation == DiminishedRelation::dominantFamily);
            else if (holdsTarget)
                CHECK (relation == DiminishedRelation::commonTone);
            else
                CHECK (relation == DiminishedRelation::upperNeighbour);
        }
    }
}

TEST ("transitions: all four spellings of one diminished agree")
{
    /*  Why the function takes a root and not a chord: Bdim7, Ddim7, Fdim7 and
        Abdim7 are one collection, so they must give one answer. If this ever
        fails, something is reading the root as a root rather than as a member.
    */
    for (auto target = 0; target < 12; ++target)
    {
        const auto first = diminishedRelationTo (toPitchClass (11), toPitchClass (target));

        for (auto step = 1; step < 4; ++step)
            CHECK (diminishedRelationTo (toPitchClass (11 + 3 * step), toPitchClass (target))
                   == first);
    }
}

TEST ("transitions: common tone diminished is not the dominant family")
{
    // Pardo & Birmingham's unsolved case, from the research: a Cdim7 before C
    // holds the target's own root, so it is not a rootless dominant into it.
    CHECK (diminishedRelationTo (toPitchClass (0), toPitchClass (0))
           == DiminishedRelation::commonTone);

    // Bdim7 into C is the leading-tone chord, which is the dominant family.
    CHECK (diminishedRelationTo (toPitchClass (11), toPitchClass (0))
           == DiminishedRelation::dominantFamily);

    // Dbdim7 into C sits a semitone above it.
    CHECK (diminishedRelationTo (toPitchClass (1), toPitchClass (0))
           == DiminishedRelation::upperNeighbour);
}

TEST ("transitions: secondary dominant is anchored on the target")
{
    /*  The research's headline structural finding: most inserts ignore the
        first chord entirely. So the same V is offered into Cmaj7 whatever
        precedes it.
    */
    for (const auto* source : { "Gm11", "Ebmaj7", "F#7", "Bm7b5" })
    {
        const auto options = between (source, "Cmaj7");
        const auto* secondary = find (options, "Secondary dominant");

        CHECK (secondary != nullptr);
        CHECK (secondary->inserts.size() == 1);
        CHECK (offsetFromTarget (secondary->inserts.front(), chordFrom ("Cmaj7")) == 7);
    }
}

TEST ("transitions: no v in front of a chord that is already its own v")
{
    // G7 -> Cmaj7 already has the V. Offering another G7 is noise.
    const auto options = between ("G7", "Cmaj7");

    CHECK (find (options, "Secondary dominant") == nullptr);

    // But the ii-V is still worth having, since the ii is new.
    CHECK (find (options, "Its ii-V") != nullptr);

    // And from somewhere else, the V comes back.
    CHECK (find (between ("Ebmaj7", "Cmaj7"), "Secondary dominant") != nullptr);
}

TEST ("transitions: the backdoor needs a major target")
{
    /*  The predicate the engine has had all along as `isMajorish (*next)` and
        that the research independently confirmed. Encoded here as the reason
        rather than as a preference: the b7 of the backdoor dominant falls to
        the target's 3rd, which in a minor chord is already its b3.
    */
    const auto intoMajor = between ("Gm7", "Cmaj7");

    const auto* backdoor = find (intoMajor, "Backdoor dominant");
    CHECK (backdoor != nullptr);
    CHECK (offsetFromTarget (backdoor->inserts.front(), chordFrom ("Cmaj7")) == 10);
    CHECK (find (intoMajor, "Backdoor ii-V") != nullptr);

    const auto intoMinor = between ("Gm7", "Cm7");
    CHECK (find (intoMinor, "Backdoor dominant") == nullptr);
    CHECK (find (intoMinor, "Backdoor ii-V") == nullptr);

    const auto intoDominant = between ("Gm7", "C7");
    CHECK (find (intoDominant, "Backdoor dominant") == nullptr);
}

TEST ("transitions: the diminished passing chord needs a whole tone")
{
    /*  The one device computed from the *source* root, so it is also the one
        whose predicate is about the pair. Cmaj7 -> Dm7 is a whole tone, so the
        chord between them is built on C#.
    */
    const auto stepwise = between ("Cmaj7", "Dm7");
    const auto* passing = find (stepwise, "Diminished passing chord");

    CHECK (passing != nullptr);
    CHECK (passing->inserts.size() == 1);
    CHECK (passing->inserts.front().root() == toPitchClass (1));

    // Spelled sharp, because the bass is rising into the target.
    CHECK (passing->inserts.front().toString() == "C#dim7");

    // A leap is not a whole tone, and neither is a semitone.
    CHECK (find (between ("Cmaj7", "Fmaj7"), "Diminished passing chord") == nullptr);
    CHECK (find (between ("Cmaj7", "Dbmaj7"), "Diminished passing chord") == nullptr);
}

TEST ("transitions: a diminished quality target is not approached")
{
    /*  The taxonomy decision the research left open, pinned. A diminished or
        augmented target is not tonicised, so nothing dominant-functioning is
        offered into it - but a *sus* and a *minor-major* target are ordinary
        targets, which is the half that had no predicate at all in either
        report.
    */
    CHECK (canBeApproached (chordFrom ("Cmaj7")));
    CHECK (canBeApproached (chordFrom ("Cm7")));
    CHECK (canBeApproached (chordFrom ("C13")));
    CHECK (canBeApproached (chordFrom ("C7sus4")));
    CHECK (canBeApproached (chordFrom ("CmMaj7")));

    CHECK (! canBeApproached (chordFrom ("Cdim7")));
    CHECK (! canBeApproached (chordFrom ("Cm7b5")));
    CHECK (! canBeApproached (chordFrom ("C+")));

    CHECK (find (between ("Gm7", "Cdim7"), "Secondary dominant") == nullptr);
    CHECK (find (between ("Gm7", "C+"), "Secondary dominant") == nullptr);

    // A sus target gets the ordinary approaches. This is the case both reports
    // left undefined and that `G13sus4` makes common.
    const auto intoSus = between ("Dm11", "G13sus4");
    CHECK (find (intoSus, "Secondary dominant") != nullptr);
    CHECK (find (intoSus, "Chromatic approach dominant") != nullptr);
}

TEST ("transitions: the altered dominant is offered into a minor target")
{
    /*  The project owner's own answer to Gm11 -> Fm11, which is why this device
        is in the engine at all. The claim to pin is not that it sounds good -
        that is theirs - but that the engine offers exactly the chord they play,
        and offers it only where the structural argument holds.
    */
    const auto options = between ("Gm11", "Fm11");
    const auto* altered = find (options, "Altered dominant");

    CHECK (altered != nullptr);
    CHECK (altered->inserts.size() == 1);

    const auto& insert = altered->inserts.front();
    CHECK (offsetFromTarget (insert, chordFrom ("Fm11")) == 7);
    CHECK (insert.quality() == ChordQuality::dominant);
    const auto& extensions = insert.extensions();
    const auto names = [&extensions] (Extension wanted)
    {
        return std::find (extensions.begin(), extensions.end(), wanted) != extensions.end();
    };

    CHECK (names (Extension::sharpNine));
    CHECK (names (Extension::sharpFive));

    /*  The structural reason, measured: four of the insert's five notes are
        already tones of the target. If this ever drops below four, the
        justification in the source comment has stopped being true.
    */
    const auto targetMask = chordFrom ("Fm11").pitchClassMask();
    const auto insertMask = insert.pitchClassMask();
    auto shared = 0;

    for (auto pitch = 0; pitch < 12; ++pitch)
        if ((targetMask & (1u << pitch)) != 0 && (insertMask & (1u << pitch)) != 0)
            ++shared;

    CHECK (shared == 4);

    // Minor targets only. A major target takes a plain V, not this.
    CHECK (find (between ("Gm11", "Fmaj7"), "Altered dominant") == nullptr);
    CHECK (find (between ("Gm11", "F7"), "Altered dominant") == nullptr);
}

TEST ("transitions: nothing is an answer")
{
    /*  Why `inserts` is a list and not a chord. Dameron's turnaround goes
        straight from one major 7th to another a minor third away.
    */
    const auto upAMinorThird = between ("Cmaj7", "Ebmaj7");
    const auto* direct = find (upAMinorThird, "Go straight there");

    CHECK (direct != nullptr);
    CHECK (direct->inserts.empty());
    CHECK (direct->insertText().empty());

    // Down a major third is the same relation the other way: Cmaj7 -> Abmaj7.
    CHECK (find (between ("Cmaj7", "Abmaj7"), "Go straight there") != nullptr);

    // A fifth is not a chromatic mediant, and neither chord may be minor.
    CHECK (find (between ("Cmaj7", "Gmaj7"), "Go straight there") == nullptr);
    CHECK (find (between ("Cm7", "Ebmaj7"), "Go straight there") == nullptr);
}

TEST ("transitions: every insert is a chord that round trips")
{
    /*  The catalogue invariant, applied here: anything the engine offers has to
        be a chord a shell can print and parse back. A device that emits a
        symbol the parser cannot read would reach the page as a blank.
    */
    const std::vector<std::string> symbols { "Cmaj7", "Cm7", "C7", "Cm7b5", "Cdim7", "C+",
                                             "C7sus4", "CmMaj7", "Gm11", "Fm11", "Ebmaj7",
                                             "Dm7", "F#7" };

    for (const auto& from : symbols)
    {
        for (const auto& to : symbols)
        {
            for (const auto& transition : between (from, to))
            {
                for (const auto& insert : transition.inserts)
                {
                    const auto printed = insert.toString();
                    CHECK (! printed.empty());

                    const auto reparsed = ChordSymbol::parse (printed);
                    CHECK (reparsed.has_value());
                    CHECK (reparsed->root() == insert.root());
                    CHECK (reparsed->quality() == insert.quality());
                }
            }
        }
    }
}

TEST ("transitions: no device is offered where its own predicate fails")
{
    /*  The second house invariant: the app must never offer something it would
        then refuse. Swept over every ordered pair of qualities, this asserts
        that each device's insert actually sits where the device claims.
    */
    const std::vector<std::string> qualities { "Cmaj7", "Cm7", "C7", "Cm7b5", "Cdim7", "C+",
                                              "C7sus4", "CmMaj7" };
    const std::vector<std::string> roots { "C", "Eb", "F#", "A" };

    for (const auto& quality : qualities)
    {
        for (const auto& root : roots)
        {
            const auto target = root + quality.substr (1);
            const auto to = ChordSymbol::parse (target);

            if (! to.has_value())
                continue;

            for (const auto& transition : transitionsBetween (chordFrom ("Gm7"), *to))
            {
                if (transition.name == "Secondary dominant" || transition.name == "Altered dominant")
                    CHECK (offsetFromTarget (transition.inserts.front(), *to) == 7);

                if (transition.name == "Backdoor dominant")
                {
                    CHECK (to->quality() == ChordQuality::major);
                    CHECK (offsetFromTarget (transition.inserts.front(), *to) == 10);
                }

                if (transition.name == "Chromatic approach dominant")
                    CHECK (offsetFromTarget (transition.inserts.front(), *to) == 1);

                if (transition.name == "Its ii-V" || transition.name == "Tritone ii-V")
                    CHECK (transition.inserts.size() == 2);

                // Nothing dominant-functioning reaches a target that cannot be
                // approached at all.
                if (! transition.inserts.empty() && transition.name != "Diminished passing chord")
                    CHECK (canBeApproached (*to) || to->quality() == ChordQuality::major);
            }
        }
    }
}

TEST ("transitions: style filters without emptying the list")
{
    const auto everything = between ("Gm7", "Cmaj7");
    const auto bebop = between ("Gm7", "Cmaj7", ReharmStyle::bebop);
    const auto modal = between ("Gm7", "Cmaj7", ReharmStyle::modal);

    CHECK (! everything.empty());
    CHECK (! bebop.empty());
    CHECK (! modal.empty());

    /*  **`common` is never filtered out**, whatever vocabulary was asked for -
        it means "belongs to no particular one", which `Reharmonizer.h`
        documents and `Reharmonizer.cpp` has always implemented. Getting this
        wrong took the plain V out of the bebop set, so both halves are pinned:
        the plainest device survives every filter...
    */
    CHECK (find (bebop, "Secondary dominant") != nullptr);
    CHECK (find (modal, "Secondary dominant") != nullptr);

    //  ...and nothing of another vocabulary gets through.
    for (const auto& transition : bebop)
        CHECK (transition.style == ReharmStyle::bebop
               || transition.style == ReharmStyle::common);

    /*  Nothing here is tagged modal, so asking for modal is the narrowest this
        can get: the common devices and nothing else. That it is not *empty* is
        the point of the rule.
    */
    for (const auto& transition : modal)
        CHECK (transition.style == ReharmStyle::common);

    CHECK (modal.size() < everything.size());
    CHECK (find (modal, "Backdoor ii-V") == nullptr);
}

TEST ("transitions: are ordered nearest the original harmony first")
{
    const auto options = between ("Gm7", "Cmaj7");

    CHECK (options.size() > 2);

    for (std::size_t i = 1; i < options.size(); ++i)
        CHECK (! (options[i].family < options[i - 1].family));
}

TEST ("transitions: voice leading cost is measured for every option")
{
    /*  The field exists so that nothing has to *claim* smoothness. What is
        pinned here is only that it was computed from the last insert into the
        target, which is what makes it a fact about this instance.
    */
    const auto to = chordFrom ("Cmaj7");

    for (const auto& transition : transitionsBetween (chordFrom ("Gm7"), to))
    {
        CHECK (transition.voiceLeadingCost >= 0);

        if (! transition.inserts.empty())
            CHECK (transition.voiceLeadingCost == voiceLeadingCost (transition.inserts.back(), to));
    }
}

TEST ("transitions: every pair in every set is one the engine can answer")
{
    /*  The invariant that matches the drill frame's own: a task nobody can do
        is worse than no task. Here that means a pair the engine has nothing to
        say about - two chords put on the stand with an empty answer behind
        them, which reads as a bug and is a content mistake.
    */
    CHECK (! transitionSets().empty());

    for (const auto& set : transitionSets())
    {
        CHECK (! set.key.empty());
        CHECK (! set.name.empty());
        CHECK (! set.summary.empty());
        CHECK (! set.pairs.empty());

        // The style a set is answered in has to be one the engine offers, or
        // the menu names a vocabulary that filters to nothing.
        const auto& styles = reharmStyles();
        const auto known = std::find_if (styles.begin(), styles.end(),
                                         [&set] (const ReharmStyleDefinition& style)
                                         {
                                             return style.key == set.styleKey;
                                         });

        CHECK (known != styles.end());

        const auto style = styleFrom (set.styleKey);

        for (const auto& task : set.pairs)
        {
            /*  A symbol mistyped in the catalogue parses as something else or
                not at all, and either way the pair stops being the question it
                was meant to be. Round-tripping both ends catches it.
            */
            const auto fromText = task.from.toString();
            const auto toText = task.to.toString();

            CHECK (! fromText.empty());
            CHECK (! toText.empty());
            CHECK (ChordSymbol::parse (fromText).has_value());
            CHECK (ChordSymbol::parse (toText).has_value());

            // The pair is not the same chord twice, which would have nothing
            // to cross.
            CHECK (! (task.from.root() == task.to.root()
                      && task.from.quality() == task.to.quality()));

            // And the set's own style has something to say about it, which is
            // the invariant proper - filtered, because that is how the page
            // will ask.
            CHECK (! transitionsBetween (task.from, task.to, style).empty());
        }
    }
}

TEST ("transitions: every device the engine knows is reachable from the catalogue")
{
    /*  A content invariant rather than a correctness one, and the same shape as
        `CLAUDE.md`'s rule about an enum value no record carries: a device the
        catalogue can never put in front of anybody is a device nobody will see,
        so either the set wants another pair or the device wants removing.

        The universe is swept rather than typed, so adding a device to
        `transitionsBetween` makes this fail until a pair reaches it - which is
        the reminder, not a chore.
    */
    const std::vector<std::string> qualities { "maj7", "m7", "7", "m7b5", "dim7", "+",
                                               "7sus4", "mMaj7", "11", "m11" };
    const std::vector<std::string> roots { "C", "Db", "D", "Eb", "E", "F",
                                           "Gb", "G", "Ab", "A", "Bb", "B" };
    std::set<std::string> everyDevice;

    for (const auto& fromQuality : qualities)
    {
        for (const auto& toQuality : qualities)
        {
            for (const auto& root : roots)
            {
                const auto from = ChordSymbol::parse ("C" + fromQuality);
                const auto to = ChordSymbol::parse (root + toQuality);

                if (! from.has_value() || ! to.has_value())
                    continue;

                for (const auto& transition : transitionsBetween (*from, *to))
                    everyDevice.insert (transition.name);
            }
        }
    }

    CHECK (everyDevice.size() == 17);

    std::set<std::string> reachable;

    for (const auto& set : transitionSets())
        for (const auto& task : set.pairs)
            for (const auto& transition : transitionsBetween (task.from, task.to,
                                                              styleFrom (set.styleKey)))
                reachable.insert (transition.name);

    for (const auto& device : everyDevice)
        if (reachable.count (device) == 0)
            CHECK_EQ (device, std::string ("reachable from some pair in the catalogue"));

    CHECK (reachable.size() == everyDevice.size());
}

TEST ("transitions: the plainest answer leads, whatever the pair")
{
    /*  Pedagogy pinned as a property. The ordering is family-then-difficulty,
        and the secondary dominant is the safest member of the nearest family,
        so it should open every pair that can take one. Getting the style filter
        wrong hid exactly this: `Dm7 -> Cmaj7` led with a tritone ii-V and never
        mentioned G7 at all.
    */
    for (const auto& set : transitionSets())
    {
        for (const auto& task : set.pairs)
        {
            const auto options = transitionsBetween (task.from, task.to,
                                                     styleFrom (set.styleKey));

            CHECK (! options.empty());

            /*  **Unless the pair already starts on that V**, which the gospel
                set's `G7 -> Cmaj7` does: `alreadyThere` suppresses a chord that
                is already under the player's hands, so the plainest answer is
                not on offer and something else leads. The test's premise held
                only while every set's pairs began somewhere else - a pair, not
                the rule, is what changed.
            */
            const auto startsOnTheV = task.from.root() == toPitchClass (task.to.root() + 7)
                                   && task.from.quality() == ChordQuality::dominant;

            if (canBeApproached (task.to) && ! startsOnTheV)
                CHECK_EQ (options.front().name, std::string ("Secondary dominant"));
        }
    }
}

TEST ("transitions: every device played back exactly reads as itself")
{
    /*  **The invariant that carries recognition**, and the same shape as the
        two the project already holds for this risk: `LineWriterTests` asserts
        every note reads back as the colour it was written as, and `DrillTests`
        that every example passes the task it was offered for. Both exist
        because the app teaching a thing and then marking a player for doing it
        is the failure worth engineering against.

        Here: take each device, voice its inserts the way a comper would, hand
        them back, and the device has to be among the answers. If this ever
        fails the app is offering a move it would not then recognise.
    */
    const std::vector<std::string> froms { "Dm7", "Gm7", "Cmaj7", "Fmaj7", "Am7", "Gm11", "C7" };
    const std::vector<std::string> tos { "Cmaj7", "Dm7", "Fm11", "Ebmaj7", "G13sus4", "Bb7" };
    auto checked = 0;

    for (const auto& fromText : froms)
    {
        for (const auto& toText : tos)
        {
            const auto from = chordFrom (fromText);
            const auto to = chordFrom (toText);

            for (const auto& device : transitionsBetween (from, to))
            {
                /*  Voiced as a comper would, chord by chord, each moving from
                    the last - which is what makes the sequence a plausible
                    performance rather than a pile of root positions. */
                std::vector<Voicing> played;
                std::vector<int> previous;

                for (const auto& insert : device.inserts)
                {
                    const auto voicing = compingVoicing (insert, previous);
                    played.push_back (voicing);
                    previous = voicing.midiNotes;
                }

                const auto reading = recogniseTransition (from, to, played);

                /*  The device has to be in there. It need not be *alone* - a
                    collision is the normal case and the next test is about
                    exactly that - so this asserts membership, never identity.
                */
                const auto found = std::find_if (reading.couldBe.begin(), reading.couldBe.end(),
                                                 [&device] (const Transition& candidate)
                                                 {
                                                     return candidate.name == device.name;
                                                 });

                if (found == reading.couldBe.end())
                    CHECK_EQ (fromText + " -> " + toText + ": " + device.name
                                  + " (" + device.insertText() + ")",
                              std::string ("recognised as itself"));

                CHECK (found != reading.couldBe.end());
                CHECK (reading.recognised());

                //  And nothing is called a near miss while something matched.
                CHECK (reading.nearMiss.empty());

                ++checked;
            }
        }
    }

    //  The sweep has to have done some work, or a silent change to the
    //  catalogue could make this test vacuous.
    CHECK (checked > 100);
}

TEST ("transitions: a rootless shell is the V and its tritone sub, and both are named")
{
    /*  The collision written down as a fixture rather than swept, so the
        expected answer is visible. `docs/research/TRANSITIONS.md` part three:
        the 3rd and b7 of the dominant a fifth above a target are the same two
        pitch classes as those of the dominant a semitone above it, for every
        target. Proven over all twelve above; this is what it costs in practice.

        F and B, into Cmaj7. That is G7's 3rd and 7th, and also Db7's - its own
        3rd is F and its b7 is Cb, which is B. Nothing about the target can
        separate them, so naming one would be picking.
    */
    const auto to = chordFrom ("Cmaj7");
    const auto shell = Voicing::fromNotes ({ 53, 59 });   // F3 B3
    const auto reading = recogniseTransition (chordFrom ("Dm7"), to, { shell });

    CHECK (reading.recognised());

    //  Both survive, so the reading must not claim to have named anything.
    CHECK (! reading.named());
    CHECK (reading.couldBe.size() >= 2);

    const auto has = [&reading] (const std::string& name)
    {
        return std::any_of (reading.couldBe.begin(), reading.couldBe.end(),
                            [&name] (const Transition& transition)
                            {
                                return transition.name == name;
                            });
    };

    CHECK (has ("Secondary dominant"));
    CHECK (has ("Chromatic approach dominant"));

    /*  What a shell *can* say with certainty, and it is a function rather than
        a family: these two are tagged `dominantFunction` and `passingChord`,
        so a shared-family test would be false here - exactly where the claim
        is most useful. Both arrive on a dominant, which is the sentence part
        three licenses, so the page can say "a dominant into Cmaj7" and stop.
    */
    CHECK (reading.allLeadWithADominant);

    //  And no near miss, because this matched.
    CHECK (reading.nearMiss.empty());
}

TEST ("transitions: nothing matched says what was nearly right, and only then")
{
    const auto from = chordFrom ("Dm7");
    const auto to = chordFrom ("Cmaj7");

    /*  G7 with its 3rd a semitone low is G minor, which spells no device into
        Cmaj7 - so this is the near-miss branch, and the sentence names the
        device it was close to.
    */
    const auto wrong = Voicing::fromNotes ({ 55, 58, 62, 65 });   // G Bb D F
    const auto reading = recogniseTransition (from, to, { wrong });

    CHECK (! reading.recognised());
    CHECK (! reading.nearMiss.empty());

    /*  And the guard that matters: a near miss is never offered alongside a
        match. The right G7 matches, so its reading is silent about misses -
        asserted in the round trip above for every device, and here for the one
        case the two tests share.
    */
    const auto right = Voicing::fromNotes ({ 55, 59, 62, 65 });   // G B D F
    const auto matched = recogniseTransition (from, to, { right });

    CHECK (matched.recognised());
    CHECK (matched.nearMiss.empty());

    //  Nothing played at all is not a near miss either - "Go straight there"
    //  is a device with no inserts, so an empty sequence is a real answer.
    const auto nothing = recogniseTransition (chordFrom ("Cmaj7"), chordFrom ("Ebmaj7"), {});

    CHECK (nothing.recognised());
    CHECK (nothing.named());
    CHECK_EQ (nothing.couldBe.front().name, std::string ("Go straight there"));
}

TEST ("transitions: gospel's walk-up spells the bass line out, and only where it fits")
{
    /*  The research's own example, pinned as a fixture rather than swept:
        `C -> Bb/D -> C/E -> Fmaj7`. The **bass notes** are the point - a
        walk-up is a bass device, so asserting the roots alone would pass on a
        voicing that walks nowhere.
    */
    const auto to = chordFrom ("Fmaj7");
    const auto options = transitionsBetween (chordFrom ("Cmaj7"), to, ReharmStyle::gospel);
    const auto* walkUp = find (options, "The walk-up");

    CHECK (walkUp != nullptr);
    CHECK_EQ (walkUp->insertText(), std::string ("Bb/D C/E"));

    //  Two inserts is the fewest it works with - part two calls it irreducible
    //  because one inverted triad is not a walk-up.
    CHECK (walkUp->inserts.size() == 2);

    //  And the bass climbs: D, E, then the target's own F.
    CHECK (walkUp->inserts.front().bass().has_value());
    CHECK (walkUp->inserts.back().bass().has_value());
    CHECK_EQ (static_cast<int> (*walkUp->inserts.front().bass()), 2);   // D
    CHECK_EQ (static_cast<int> (*walkUp->inserts.back().bass()), 4);    // E

    //  The diminished variant walks the same two bass notes.
    const auto* diminished = find (options, "The diminished walk-up");

    CHECK (diminished != nullptr);
    CHECK_EQ (diminished->insertText(), std::string ("Ddim7 Edim7"));

    /*  **Gated on the bass rising a fourth**, so neither is offered where it
        would not walk. Into a target a fifth away the interval is 7, not 5.
    */
    const auto wrongInterval = transitionsBetween (chordFrom ("Cmaj7"), chordFrom ("Gmaj7"),
                                                   ReharmStyle::gospel);

    CHECK (find (wrongInterval, "The walk-up") == nullptr);
    CHECK (find (wrongInterval, "The diminished walk-up") == nullptr);

    //  And not into a minor target, where the inverted major triads would
    //  fight the target's own 3rd.
    const auto intoMinor = transitionsBetween (chordFrom ("Cmaj7"), chordFrom ("Fm7"),
                                               ReharmStyle::gospel);

    CHECK (find (intoMinor, "The walk-up") == nullptr);
}

TEST ("transitions: the sharp-four return comes back out of the four")
{
    //  The research's `F -> F#dim7 -> C/G -> G7 -> C`, and the only device here
    //  with three inserts.
    const auto options = transitionsBetween (chordFrom ("Fmaj7"), chordFrom ("Cmaj7"),
                                             ReharmStyle::gospel);
    const auto* returning = find (options, "The sharp-four return");

    CHECK (returning != nullptr);
    CHECK (returning->inserts.size() == 3);
    CHECK_EQ (returning->insertText(), std::string ("F#dim7 C/G G7"));

    /*  Spelled sharp, not flat: the bass is rising into the target's own 5th,
        which is the same reason the diminished passing chord is spelled that
        way. `Gbdim7` would be the same four notes and the wrong story. */
    CHECK (returning->inserts.front().toString().find ('#') != std::string::npos);

    //  The middle chord is the target over its own 5th, which is what makes
    //  this a return rather than an approach.
    CHECK (returning->inserts[1].bass().has_value());
    CHECK_EQ (static_cast<int> (*returning->inserts[1].bass()), 7);   // G under a C

    //  Gated the other way from the walk-ups: a fourth *above*, not below.
    CHECK (find (transitionsBetween (chordFrom ("Cmaj7"), chordFrom ("Fmaj7"),
                                     ReharmStyle::gospel),
                 "The sharp-four return") == nullptr);
}

TEST ("transitions: gospel's 2-5 is not bebop's, and both are offered")
{
    /*  The owner's call: a shared device gets its own named rule per
        vocabulary rather than one rule retagged. What makes that honest rather
        than duplication is that the chords differ - so this test is the one
        that would catch somebody later "simplifying" them into one.
    */
    const auto from = chordFrom ("Cmaj7");
    const auto to = chordFrom ("Fmaj7");
    const auto everything = transitionsBetween (from, to);

    const auto* bebop = find (everything, "Its ii-V");
    const auto* gospel = find (everything, "The 2-5 into the four");

    CHECK (bebop != nullptr);
    CHECK (gospel != nullptr);

    //  Same two roots, so the same shape...
    CHECK (bebop->inserts.size() == 2 && gospel->inserts.size() == 2);
    CHECK (bebop->inserts.front().root() == gospel->inserts.front().root());
    CHECK (bebop->inserts.back().root() == gospel->inserts.back().root());

    //  ...and not the same chords, which is the whole point.
    CHECK_EQ (bebop->insertText(), std::string ("Gm7 C7"));
    CHECK_EQ (gospel->insertText(), std::string ("Gm9 C7b9b13"));
    CHECK (bebop->style == ReharmStyle::bebop);
    CHECK (gospel->style == ReharmStyle::gospel);

    //  A dominant carrying b9 and b13 is what the difficulty enum calls an
    //  altered dominant, so it is advanced where the plain one is safe.
    CHECK (gospel->difficulty == SubstitutionDifficulty::advanced);

    //  Each vocabulary sees its own and not the other's.
    CHECK (find (transitionsBetween (from, to, ReharmStyle::gospel), "Its ii-V") == nullptr);
    CHECK (find (transitionsBetween (from, to, ReharmStyle::bebop),
                 "The 2-5 into the four") == nullptr);
}

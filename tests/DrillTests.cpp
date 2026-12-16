#include "TestFramework.h"
#include "jazz/core/Drill.h"

#include <algorithm>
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

    DrillTask taskFor (const std::string& symbol, VoicingType shape,
                       bool allowExtras = false)
    {
        DrillTask task;
        task.chord = chordFrom (symbol);
        task.shape = shape;
        task.allowExtraExtensions = allowExtras;
        return task;
    }

    bool mentions (const DrillReading& reading, const std::string& label)
    {
        return std::find (reading.missing.begin(), reading.missing.end(), label)
               != reading.missing.end();
    }

    /*  The other list, and it needs its own reader: `missing` is what the
        symbol asked for and did not get, `extra` is what arrived uninvited.
        They fail for different reasons and a row that asserted on the wrong one
        would pass for the wrong reason. */
    bool mentionsExtra (const DrillReading& reading, const std::string& label)
    {
        return std::find (reading.extra.begin(), reading.extra.end(), label)
               != reading.extra.end();
    }

    /*  Gm11 is G Bb D F A C. The notes used below, so the voicings read as
        music rather than as numbers:
            G3 55   Bb3 58   C4 60   D4 62   F4 65   A4 69   C5 72   */
    const DrillReading read (const std::string& symbol, VoicingType shape,
                             std::vector<int> notes, bool allowExtras = false)
    {
        return readDrill (taskFor (symbol, shape, allowExtras),
                          Voicing::fromNotes (std::move (notes)));
    }
}

//==============================================================================
/*  **The counterexample list.** One row per voicing somebody has actually
    played, with what it is and why it reads the way it does.

    It exists because the rule above it was got wrong three times in one
    sitting, and every wrong version died to a voicing produced from memory in
    seconds rather than to anything a sweep found. A sweep proves the rule is
    consistent with the generator; only a player proves it is consistent with
    the music. Each future disagreement adds a row here rather than a rewrite.
*/
TEST ("the counterexamples: voicings a player named, and what they read as")
{
    //  3-7-11, awkward to play and definitely real. This is the one that killed
    //  the version of the rule that read the generator's slot patterns as the
    //  pass mark - no shape pattern has an 11th in it, so B flat - F - C was
    //  rejected while being a voicing somebody plays.
    CHECK (read ("Gm11", VoicingType::rootlessLeftHand, { 58, 65, 72 }).met());

    //  The same voicing with the 7th underneath, which is how the other hand
    //  shape of it falls: 7-3-11.
    CHECK (read ("Gm11", VoicingType::rootlessLeftHand, { 53, 58, 60 }).met());

    //  3-7-9, the A form, and what `idiomaticVoicings` offers first. The rule
    //  that demanded every named tone rejected this one - the app's own
    //  suggestion - which is how that version was caught.
    CHECK (read ("Gm11", VoicingType::rootlessLeftHand, { 58, 65, 69 }).met());
}

TEST ("the counterexamples: two-handed Fm11 voicings, as played")
{
    /*  Four spread voicings of Fm11 played at a piano and written down. They
        matter because the first sweep that produced a count was scoped to 3-5
        notes inside a tenth, and every one of these is six to ten notes across
        two hands - so none of them was in it, and the number it produced was
        answering a narrower question than it looked like.

        Each is judged in the shape it classifies as, which is what a drill on
        that shape would have asked for.
    */
    const auto inItsOwnShape = [] (const std::string& symbol, std::vector<int> notes,
                                   bool allowExtras = false)
    {
        const auto chord = chordFrom (symbol);
        const auto voicing = Voicing::fromNotes (std::move (notes));

        DrillTask task;
        task.chord = chord;
        task.shape = VoicingAnalyzer::classify (voicing, chord);
        task.allowExtraExtensions = allowExtras;

        return readDrill (task, voicing);
    };

    //  F C G Ab Bb Eb G - a wide solo voicing with the 3rd in it.
    CHECK (inItsOwnShape ("Fm11", { 41, 48, 55, 56, 58, 63, 67 }).met());

    //  F Eb G Ab Bb C - much less of a spread, root position.
    CHECK (inItsOwnShape ("Fm11", { 41, 51, 55, 56, 58, 60 }).met());

    //  F Bb Ab C Eb C Eb G Bb C - ten notes, 43 semitones.
    CHECK (inItsOwnShape ("Fm11", { 41, 46, 56, 60, 63, 72, 75, 79, 82, 84 }).met());

    /*  **The quartal one, and the reason the looseness setting covers
        omissions.** F C G Bb Eb G Bb has no Ab: it is exactly F9sus4, and Fm11
        without its 3rd. Strictly it is not the chord that was asked for, and
        `ChordIdentifier` says so with no prompting. Loosely it is one of the
        commonest ways to voice an m11, because the 11th stands in for the 3rd.

        Both readings are true, so the app gives both: the setting decides
        whether it counts, and the sentence says what it also reads as either
        way. */
    const auto strictly = inItsOwnShape ("Fm11", { 41, 48, 55, 58, 63, 67, 70 });

    CHECK (! strictly.met());
    CHECK (mentions (strictly, "b3"));

    const auto loosely = inItsOwnShape ("Fm11", { 41, 48, 55, 58, 63, 67, 70 }, true);

    CHECK (loosely.met());
    CHECK (loosely.summary.find ("No 3rd") != std::string::npos);
}

TEST ("the 3rd goes only where an 11th takes its place")
{
    /*  The omission list is deliberately short. Loosening lets the 3rd go on a
        chord that names an 11th - where it is standard - and nowhere else, so
        a Gm7 missing its 3rd is still a Gm7 missing its 3rd.

        What is commonly omitted, per quality, wants researching rather than
        guessing. This is the line as it stands, and the counterexamples above
        are how it moves. */
    //  Bb F A over Gm7 with no 3rd would be... the 3rd of Gm7 *is* Bb, so drop
    //  it: D F A is 5-b7-9, no third, on a chord that names no 11th.
    CHECK (! read ("Gm7", VoicingType::rootlessLeftHand, { 62, 65, 69 }, true).met());

    //  And a Gm7 on a Gm11 drill still fails loosely: dropping every tension
    //  the symbol names is not an omission convention.
    CHECK (! read ("Gm11", VoicingType::rootlessLeftHand, { 58, 62, 65 }, true).met());
}

TEST ("a drill asks for the chord that is written, not the one nearby")
{
    //  A Gm7 is not a Gm11: 3-5-7 sounds no tension at all, and the missing
    //  tension is missing information rather than a matter of taste.
    const auto asGm7 = read ("Gm11", VoicingType::rootlessLeftHand, { 58, 62, 65 });

    CHECK (! asGm7.met());
    CHECK (! asGm7.spellsTheChord);
    CHECK (asGm7.isTheShape);              // the shape was right; the chord was not
    CHECK (mentions (asGm7, "9"));
    CHECK (mentions (asGm7, "11"));
}

TEST ("and not the one with more in it, until extensions are allowed")
{
    //  3-7-9 over a Gm7 drill: the 9th is a tension Gm7 does not name.
    const auto strict = read ("Gm7", VoicingType::rootlessLeftHand, { 58, 65, 69 });

    CHECK (! strict.met());
    CHECK (! strict.extra.empty());

    const auto loosened = read ("Gm7", VoicingType::rootlessLeftHand, { 58, 65, 69 }, true);

    CHECK (loosened.met());
}

TEST ("the loosening goes one way only")
{
    /*  Allowing extensions must never let a chord with *less* in it count. A
        Gm7 over a Gm11 drill is still a Gm7 however the box is set, because
        what is wrong with it is an absence. */
    CHECK (! read ("Gm11", VoicingType::rootlessLeftHand, { 58, 62, 65 }, true).met());
}

TEST ("the right chord in the wrong shape is said to be exactly that")
{
    //  G Bb D F A C - a textbook Gm11 stacked in thirds from the root, which
    //  spells the chord perfectly and is not how anybody voices it.
    const auto stacked = read ("Gm11", VoicingType::rootlessLeftHand,
                               { 55, 58, 62, 65, 69, 72 });

    CHECK (stacked.spellsTheChord);        // every note of it is in the chord
    CHECK (! stacked.isTheShape);          // but the root is underneath
    CHECK (! stacked.met());
    CHECK (stacked.summary.find ("rootless") != std::string::npos);
}

TEST ("an altered chord wants its alteration, not any old tension")
{
    //  G7#9 is G B D F A#. The #9 is the whole point of the symbol.
    CHECK (read ("G7#9", VoicingType::rootlessLeftHand, { 59, 65, 70 }).met());

    //  The same shape with a natural 9th is a G9, and the A is a tension G7#9
    //  does not name.
    const auto natural = read ("G7#9", VoicingType::rootlessLeftHand, { 59, 65, 69 });

    CHECK (! natural.met());
}

TEST ("an altered fifth is required where a natural one is not")
{
    /*  The engine's `essential` flag draws this line, not a list here: a
        natural 5th is the first note out of any voicing and says nothing the
        root does not, while an altered one is what the symbol exists for. */
    auto hasFifth = [] (const std::string& symbol)
    {
        for (const auto& tone : chordFrom (symbol).chordTones())
            if (tone.role == ChordToneRole::fifth)
                return tone.essential;

        return false;
    };

    CHECK (hasFifth ("C7#9#5"));     // required
    CHECK (! hasFifth ("Gm11"));     // filler
}

TEST ("nothing played is the question, not a failure")
{
    const auto quiet = read ("Gm11", VoicingType::rootlessLeftHand, {});

    CHECK (! quiet.met());
    CHECK (quiet.missing.empty());
    CHECK (quiet.summary.find ("Gm11") != std::string::npos);
}

TEST ("a reading names what was played before it says what was wanted")
{
    //  The player's own answer first: somebody who meant a Gm9 should be told
    //  they played a Gm9, not only that something is missing from a Gm11.
    const auto reading = read ("Gm11", VoicingType::rootlessLeftHand, { 58, 62, 65 });

    CHECK (! reading.played.empty());
}

//==============================================================================
TEST ("every drill set is filled in, and every task carries a real chord")
{
    CHECK (! drillSets().empty());

    for (const auto& set : drillSets())
    {
        CHECK (! set.key.empty());
        CHECK (! set.name.empty());
        CHECK (! set.summary.empty());
        CHECK (! set.tasks.empty());

        for (const auto& task : set.tasks)
        {
            //  A symbol that would not parse comes out as the default-constructed
            //  chord, so this is what catches a typo in the catalogue.
            CHECK (! task.chord.toString().empty());
            CHECK (task.chord.chordTones().size() >= 3);
        }
    }
}

TEST ("a drill set key nobody has puts a drill up anyway")
{
    CHECK_EQ (drillSetFor ("no-such-set").key, drillSets().front().key);
    CHECK_EQ (drillSetFor (drillSets().back().key).key, drillSets().back().key);
}

TEST ("every example a reading offers passes the task it was offered for")
{
    /*  The invariant that would have caught the first version of this rule
        before a sweep did: the app must never hand a player a voicing and then
        mark it wrong. Every example a failing reading suggests is run back
        through the same task it was suggested for.

        This is the drill's half of the promise `VoicingAnalyzerTests` makes
        about `idiomaticVoicings` classifying as the type it was offered for.
    */
    const char* symbols[] = { "Gm7", "Gm9", "Gm11", "Cmaj7", "C6", "G7", "G7#9",
                              "Gm7b5", "GmMaj7", "G7sus4" };
    const VoicingType shapes[] = { VoicingType::rootlessLeftHand,
                                   VoicingType::twoHandedRootless,
                                   VoicingType::rootPosition };

    auto offered = 0;

    for (const auto* symbol : symbols)
        for (auto shape : shapes)
        {
            const auto task = taskFor (symbol, shape);

            //  A deliberately poor attempt, to make the reading offer examples.
            const auto reading = readDrill (task, Voicing::fromNotes ({ 60 }));

            for (const auto& example : reading.examples)
            {
                ++offered;
                CHECK (readDrill (task, example).met());
            }
        }

    //  And it was not vacuous: examples really were offered.
    CHECK (offered > 0);
}

//==============================================================================
TEST ("every task in every set is satisfiable by the hand it names")
{
    /*  The drill's other half of the same promise: not only must an offered
        example pass, a task must be *possible* before it is set at all. A
        player handed an exercise no hand of theirs can do concludes they cannot
        play, when the truth is that nobody with that hand can.
    */
    for (const auto& set : drillSets())
        for (const auto& task : set.tasks)
            CHECK (canBePlayed (task));
}

TEST ("a bigger hand never takes a task away from a smaller one")
{
    /*  The same promise over the thing that decides it, and as a *relation*
        rather than a count, because "every task is possible" is false at a
        declared fourth and should be: a hand too small for a shape is answered
        by not setting the task at all. What must never happen is the other
        direction - a task a smaller hand can do that a bigger hand cannot.

        Asking at the default reach only is how exactly that stayed in the sets:
        `Bb11` as a solo voicing was impossible for a hand declaring more than a
        20, because the five-semitone allowance made `classify` read the offered
        shape as root position once the hand was wide enough, and then nothing
        satisfied the task. One task of 68, invisible to the row above, and at a
        setting the picker does not list but `reachFrom` clamps to - which is
        the reason to sweep the clamped range rather than the five on the menu.
    */
    for (const auto& set : drillSets())
        for (auto task : set.tasks)
        {
            auto possibleYet = false;

            for (auto reach = 5; reach <= 24; ++reach)
            {
                task.reachSemitones = reach;
                const auto possible = canBePlayed (task);

                if (possibleYet)
                    CHECK (possible);

                possibleYet = possibleYet || possible;
            }
        }
}

TEST ("a task no hand of that size can play is not offered")
{
    /*  Measured, because a filter that never fires is indistinguishable from
        one that is not wired up. Sweeping the reach from three semitones:

            reach  3  4  5  6  7 ... 16
            ii-V-I 0  0  0  4 12 ... 12     (rootless, three or four notes)
            11ths  0  0  4  4  4 ...  4
            two-handed altered           8 at every reach

        Two things that read as odd and are not. The minor 11ths survive a
        smaller hand than the ii-V-I does, because `Bb-F-C` over Gm11 fits
        inside a fifth while a rootless Dm7 has its guide tones further apart.
        And the two-handed set survives everything, because with two hands each
        half only has to hold two notes - the reach is a *one-hand* span, and
        splitting at the widest gap is exactly what two hands do.
    */
    const auto& set = drillSetFor ("rootless-ii-v-i");

    CHECK (tasksWithin (set, 4).empty());
    CHECK_EQ (tasksWithin (set, 7).size(), set.tasks.size());
    CHECK_EQ (tasksWithin (set, oneHandByDefault).size(), set.tasks.size());

    //  A tenth takes nothing away that a ninth could play.
    CHECK (tasksWithin (set, 16).size() >= tasksWithin (set, oneHandByDefault).size());
}

TEST ("a reach the catalogue cannot reject still hides nothing")
{
    /*  The honest statement of what this setting buys *today*: on the three
        sets written so far, every real hand - an octave and up - can play
        every task, so the filter costs nothing and hides nothing. It is here
        for the catalogue to come and for the wide shapes, and saying so is
        better than a claim nobody can check.
    */
    for (const auto& set : drillSets())
        for (auto reach : { 12, 14, 16, 19 })
            CHECK_EQ (tasksWithin (set, reach).size(), set.tasks.size());
}

TEST ("the reach reaches the reading, not only the offer")
{
    /*  Bb3 D4 F4 A4 is Gm11 without its root, four notes inside eleven
        semitones. Whether that is one hand or two is a question about the
        hand, and the drill's verdict has to follow it: asked for as a rootless
        left hand it is met by a player who can span eleven semitones and is
        the wrong shape for one who cannot. */
    auto task = taskFor ("Gm11", VoicingType::rootlessLeftHand);
    const auto voicing = Voicing::fromNotes ({ 58, 62, 65, 69 });

    task.reachSemitones = 10;
    CHECK (! readDrill (task, voicing).isTheShape);

    task.reachSemitones = 12;
    CHECK (readDrill (task, voicing).isTheShape);
}

//==============================================================================
TEST ("every hint meets the task it was offered for")
{
    /*  The same promise as the examples a reading carries, made about the
        other source of them. `readDrill` filters `idiomaticVoicings`; this
        searches instead, and both go through `meets` so there is one rule and
        the app cannot hand a player a voicing it would then mark wrong.
    */
    auto offered = 0;

    for (const auto& set : drillSets())
        for (const auto& task : set.tasks)
        {
            const auto hints = drillExamples (task, 4);

            //  Every task is satisfiable, so every task has something to show.
            CHECK (! hints.empty());

            for (const auto& hint : hints)
            {
                ++offered;
                CHECK (readDrill (task, hint.voicing).met());
            }
        }

    CHECK (offered > 50);
}

TEST ("a hint can carry an 11th, which no slot pattern can")
{
    /*  The gap `voicingsWithin` was built to close, now reaching a player: no
        pattern in `idiomaticVoicings` has a place for an 11th, so the curated
        answer to "show me one" cannot show an Fm11 with one in it. Measured
        here: eight of the best twelve hints carry it.
    */
    auto task = taskFor ("Fm11", VoicingType::rootlessLeftHand);
    const auto eleventh = toPitchClass (task.chord.root() + 5);

    auto withIt = 0;

    for (const auto& hint : drillExamples (task, 12))
        if (hint.voicing.containsPitchClass (eleventh))
            ++withIt;

    CHECK (withIt > 0);
}

TEST ("a hint knows where the hand is coming from")
{
    /*  Ranked by travel per voice when the previous hand is given, which is
        what makes a hint usable in the middle of a set rather than only at the
        start of one. The nearest hint to a hand already in the lower register
        has to be lower than the nearest to one up an octave.

        **Asked of the searched hints, not the first one**, and that is the
        catalogue's doing rather than slack: a named voicing leads because of
        what it is, and reordering Kenny Barron's minor by where the hand
        happens to be would be ranking a credit by convenience. This test was
        written before the catalogue and failed the moment it landed, which is
        how the distinction got stated.
    */
    const auto task = taskFor ("Gm11", VoicingType::rootlessLeftHand);

    const auto firstSearched = [] (const std::vector<DrillHint>& hints)
    {
        for (const auto& hint : hints)
            if (hint.named == nullptr)
                return hint.voicing.lowestNote();

        return 0;
    };

    const auto fromLow = drillExamples (task, 6, { 53, 57, 60 });
    const auto fromHigh = drillExamples (task, 6, { 65, 69, 72 });

    CHECK (firstSearched (fromLow) > 0);
    CHECK (firstSearched (fromHigh) > 0);
    CHECK (firstSearched (fromLow) < firstSearched (fromHigh));
}

TEST ("a named voicing leads, and is not exempt from the rule")
{
    /*  Both halves of what the catalogue is for. A Gm11 has the rootless A
        form written for it - 3-5-7-9, every note a tension that symbol names -
        so the first hint is named and the player can be told whose it is.

        And the other half: a Dm7 does *not* name the 9th, so the same A form
        fails a strict Dm7 drill and is not offered for it. A catalogue that
        led regardless would be the app handing over a voicing and then marking
        it wrong, which is the one thing it must never do.
    */
    const auto gm11 = drillExamples (taskFor ("Gm11", VoicingType::rootlessLeftHand), 4);

    CHECK (! gm11.empty());
    CHECK (gm11.front().named != nullptr);

    if (gm11.front().named != nullptr)
    {
        CHECK (! gm11.front().named->attribution.empty());
        CHECK (readDrill (taskFor ("Gm11", VoicingType::rootlessLeftHand),
                          gm11.front().voicing).met());
    }

    for (const auto& hint : drillExamples (taskFor ("Dm7", VoicingType::rootlessLeftHand), 6))
        if (hint.named != nullptr)
            CHECK (readDrill (taskFor ("Dm7", VoicingType::rootlessLeftHand),
                              hint.voicing).met());

    //  Loosened, the same form is welcome again - one direction only, as ever.
    auto loose = taskFor ("Dm7", VoicingType::rootlessLeftHand, true);
    auto named = 0;

    for (const auto& hint : drillExamples (loose, 6))
        named += hint.named != nullptr;

    CHECK (named > 0);
}

//==============================================================================
/*  **The dominant-11 rows, and the hole they opened.**

    More counterexamples from the piano, and the reason the rule above them
    changed: on a chord whose major 3rd sits a minor 9th under its natural 11th,
    the 3rd is not played. The player, on `C11`: *"probably 99% of the time, the
    3rd is not played."*
*/
TEST ("the counterexamples: a dominant 11th is voiced without its 3rd")
{
    /*  **The player's own voicing for the chord**: the major 7th a whole step
        below the root, over the root and the 5th. `Db maj7` on `Eb` and `Bb`,
        which against Eb is root, 5, b7, 9, 11, 13.

        **Met in loose, rejected in strict**, and the player drew that line
        rather than the engine: *"that is not a strict voicing, that would be a
        voicing that should hit with the looser structure button... In the strict
        mode adding a 13th would be wrong."* So the 3rd stops being demanded and
        the 13 keeps being reported - two different questions with one switch
        between them, which is what stops this needing a third rule.

        The reach is pinned because `classify`'s solo boundary is `reach + 5`:
        this spans 21, so it reads as a solo voicing at a ninth and as root
        position for a hand that declared a tenth. Inheriting the default would
        make the row quietly reach-dependent.  */
    auto task = taskFor ("Eb11", VoicingType::solo);
    task.reachSemitones = 14;

    const auto voicing = Voicing::fromNotes ({ 51, 58, 61, 65, 68, 72 });
    const auto strict = readDrill (task, voicing);

    //  The 3rd is no longer missing - that is the whole change.
    CHECK (strict.missing.empty());
    CHECK (mentionsExtra (strict, "13"));
    CHECK (! strict.met());

    task.allowExtraExtensions = true;
    const auto loose = readDrill (task, voicing);

    CHECK (loose.met());

    /*  And the sentence forks. On an `Fm11` the 3rd would settle what the chord
        is; here it would clash, which is the one thing this voicing is avoiding.
        Saying "the 3rd would settle it" contradicted the finding the analyser
        makes about the same two notes. */
    CHECK (loose.summary.find ("clash") != std::string::npos);
    CHECK (loose.summary.find ("would settle it") == std::string::npos);
}

TEST ("but a chord with no 11th in it has nothing standing in for the 3rd")
{
    /*  **The hole the change would otherwise have opened**, and the reason the
        rule reads the voicing rather than only the symbol: `Bb D G` over C11 is
        a plain C9 - b7, 9, 5. Excuse the 3rd unconditionally and it passes,
        because the b7 is there and the tension check is satisfied by the 9th,
        so nothing notices that the chord's own 11th was never played.

        "The 11 takes the 3rd's place" has to mean the 11 is there. */
    const auto reading = read ("C11", VoicingType::rootlessLeftHand, { 58, 62, 67 });

    CHECK (! reading.met());
    CHECK (mentions (reading, "3"));
}

TEST ("the counterexamples: the same three notes, passing or failing on the symbol")
{
    /*  `Eb A D` over F7 is 7-3-13, and is the player's most common F7 left
        hand. Two things it pins.

        One: it is a second counterexample to the rule this engine declined to
        adopt - that an omitted note must be replaced by the next one up, the
        9th for the root. There is no root here and no 9th either.

        Two: the *same notes* are rejected on `F7` and met on `F13`, in strict
        mode, purely because of what the chart says. A chart's F7 very often
        means an F13 - which is exactly why the looseness setting exists, and
        with it on the F7 reading passes too. That is the premise of the strict
        reading stated in three assertions.  */
    const std::vector<int> sevenThreeThirteen { 63, 69, 74 };

    const auto onF7 = read ("F7", VoicingType::rootlessLeftHand, sevenThreeThirteen);

    CHECK (! onF7.met());
    CHECK (mentionsExtra (onF7, "13"));

    CHECK (read ("F7", VoicingType::rootlessLeftHand, sevenThreeThirteen, true).met());
    CHECK (read ("F13", VoicingType::rootlessLeftHand, sevenThreeThirteen).met());
}

TEST ("the counterexamples: a half-diminished chord still wants its 3rd")
{
    /*  Two Dm7b5 left hands from the same player. The common one is the three
        essentials with the root left to the bass, and it is met.

        The other is `G Ab C` - 11, b5, b7, with **no b3** - which they called
        "pretty unconventional" but use.

        **This row was written rejected in both settings and then changed, which
        is the only time that has happened here.** It said so at the time: "the
        row is here so that nobody loosens the rule by accident while the
        question is open - if the research says otherwise, this test is the
        thing that should fail first." The research said otherwise, and it did.

        A half-diminished chord turns out to be the **one quality outside sus
        chords and the dominant 11th** for which a documented practice puts the
        11th where the 3rd would be: MacDonald's "Bill Evans style" left hand,
        and Bradley teaching the same shape as moving the b3 up a whole step to
        the 4th. So it is met with extensions allowed - and still rejected in
        strict, because Berklee's basic chord sound for a m7b5 is b3 + b5 + b7
        and the strict reading is what the symbol says.
        See `docs/research/OMISSION.md`.  */
    CHECK (read ("Dm7b5", VoicingType::rootlessLeftHand, { 68, 72, 77 }).met());

    const auto strict = read ("Dm7b5", VoicingType::rootlessLeftHand, { 67, 68, 72 });

    CHECK (! strict.met());
    CHECK (mentions (strict, "b3"));

    CHECK (read ("Dm7b5", VoicingType::rootlessLeftHand, { 67, 68, 72 }, true).met());

    /*  And the root has to be sounding, which the **shape** answers rather than
        this rule: a rootless task does not ask for the root because the bass
        has it. Asked for as a shape that puts the root underneath, the same
        three notes are rejected for want of one - which is the research's own
        answer too. With no D sounding, `G Ab C` spells Abmaj7, not Dm7b5.  */
    CHECK (! read ("Dm7b5", VoicingType::rootPosition, { 67, 68, 72 }, true).met());
}

//==============================================================================
TEST ("the dominant-11 voicing is credited where it fits and withheld where it does not")
{
    /*  The ninth catalogue entry is the maj7 a whole step below the root over
        the root and 5th - root, 5, b7, 9, 11, 13 - which is the voicing for a
        chord nobody plays the 3rd of, and what a chart writes as `Bbmaj7/C`.

        It reaches a player through the **looseness switch**, and that is the
        catalogue's `meets` filter being right rather than a gap: the 13 is not
        a tone a `C11` symbol names, so a strict drill on that chord withholds
        it exactly as it withholds the player's own voicing. Matched on quality
        it is offered for every dominant chord until the rule has its say, and
        on a `C7` or a `C13` - which name neither the 11th nor the 13th -
        nothing survives.
    */
    const auto leads = [] (const char* symbol, bool loose)
    {
        DrillTask task;
        task.chord = chordFrom (symbol);
        task.shape = VoicingType::solo;
        task.anchorNote = 48;
        task.allowExtraExtensions = loose;

        for (const auto& hint : drillExamples (task, 4))
            if (hint.named != nullptr)
                return hint.named->key;

        return std::string {};
    };

    CHECK_EQ (leads ("C11", true), std::string ("V09"));
    CHECK (leads ("C11", false).empty());

    //  And never on a chord that names neither of the two tones it leans on.
    CHECK (leads ("C7", true).empty());
    CHECK (leads ("C13", true).empty());
}

TEST ("the dominant-11 set is playable, and its hints have no 3rd in them")
{
    /*  What the set exists to exercise. Every hint the search offers for it is a
        voicing of the chord **without** its major 3rd - which is only possible
        because `guideTonesPresent` was taught the same rule the reader was.
        Before that, every searched hint carried both the 3rd and the 11th and
        the app would have offered a voicing and said in the same breath that it
        clashes.
    */
    const auto& set = drillSetFor ("dominant-elevenths");

    CHECK_EQ (set.key, std::string ("dominant-elevenths"));
    CHECK (! set.tasks.empty());

    for (const auto& task : set.tasks)
    {
        CHECK (canBePlayed (task));

        const auto third = toPitchClass (task.chord.root() + 4);
        const auto eleventh = toPitchClass (task.chord.root() + 5);

        auto withoutTheThird = 0;

        for (const auto& hint : drillExamples (task, 4))
        {
            //  Whatever is offered has to pass the task it was offered for -
            //  the standing promise, asked again of a new set.
            CHECK (readDrill (task, hint.voicing).met());

            if (hint.voicing.containsPitchClass (eleventh)
                && ! hint.voicing.containsPitchClass (third))
                ++withoutTheThird;

            /*  **And none of them puts the two close together.** Not "none has
                a 3rd": a voicing of root, 5, 3, b7, 9 spells a `C11` perfectly
                well and simply does not use the 11th, which is a thin exercise
                rather than a wrong answer. What must never be offered is the
                pair a semitone or a minor 9th apart, because the reader would
                remark on it in the same breath - so the search refuses it as a
                fact, at the finding's own threshold. */
            for (auto low : hint.voicing.midiNotes)
                for (auto high : hint.voicing.midiNotes)
                    if (toPitchClass (low) == third && toPitchClass (high) == eleventh)
                        CHECK (high - low != 1 && high - low != 13);
        }

        //  The thing that was impossible before the search was taught the rule:
        //  every one of its hints used to carry both notes.
        CHECK (withoutTheThird > 0);
    }
}

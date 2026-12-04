#include "TestFramework.h"
#include "jazz/core/VoicingAnalyzer.h"
#include "jazz/core/VoicingCatalogue.h"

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
}

//==============================================================================
/*  **The cross-checks, and the exclusions are the interesting part.**

    Nothing here asserts that a voicing is *good*: that is the judgment the
    catalogue exists to supply rather than one it could be held to. What it is
    held to is that it is what it says it is - the chord it was written for, in
    the shape it claims, credited to somebody a reader can go and check.
*/
TEST ("every named voicing is filled in and credited")
{
    CHECK (! namedVoicings().empty());

    std::set<std::string> keys;

    for (const auto& named : namedVoicings())
    {
        CHECK (! named.key.empty());
        CHECK (! named.name.empty());
        CHECK (! named.summary.empty());

        //  A voicing with nobody behind it is a shape, and the engine has
        //  plenty of those. The same rule a lick's attribution follows.
        CHECK (! named.attribution.empty());
        CHECK (! named.source.empty());

        CHECK (named.offsets.size() >= 3);
        CHECK (named.weight > 0);
        CHECK (named.weight <= 100);

        //  Ascending, lowest first - the order `voicingFromShape` reads.
        CHECK (std::is_sorted (named.offsets.begin(), named.offsets.end()));

        //  A duplicated key is a stored shape that comes back as the wrong one.
        CHECK (keys.insert (named.key).second);
    }
}

TEST ("every example symbol parses, so every entry is reachable")
{
    /*  The quality an entry matches is parsed out of `writtenFor`, so a typo
        there is an entry that silently matches nothing. The same hole a lick
        tagged on no style would leave. */
    for (const auto& named : namedVoicings())
    {
        const auto written = ChordSymbol::parse (named.writtenFor);

        CHECK (written.has_value());

        if (written.has_value())
            CHECK (! namedVoicingsFor (*written).empty());
    }
}

TEST ("every named voicing spells the chord it was written for")
{
    /*  Read with the permissive setting, which is the right one to ask here:
        the So What chord over a plain Cm7 sounds an 11th that symbol does not
        name, and whether that counts is the player's strictness rather than a
        fault in the voicing. What is checked is the half that is not a matter
        of setting - the guide tones are there and nothing is outside the
        chord's own scale.
    */
    for (const auto& named : namedVoicings())
    {
        const auto chord = chordFrom (named.writtenFor);
        const auto matches = namedVoicingsFor (chord);

        for (const auto& match : matches)
        {
            if (match.named->key != named.key)
                continue;

            const auto analysis = VoicingAnalyzer().analyse (match.voicing, chord);

            if (! analysis.matchesChord)
                CHECK_EQ (named.key + ": " + match.voicing.describe() + " - " + analysis.summary,
                          named.key + ": spells " + named.writtenFor);

            CHECK (analysis.matchesChord);
        }
    }
}

TEST ("and transposes to every key, in the register it was written in")
{
    /*  The reason a voicing is offsets and an anchor rather than notes: a shape
        found over one chord belongs on every chord of that quality in every
        key. Checked over all twelve roots, because an octave chosen by
        division rather than by walking is where the off-by-an-octave lives -
        `voicingFromShape` says so.
    */
    for (const auto& named : namedVoicings())
    {
        const auto written = chordFrom (named.writtenFor);

        for (auto semitones = 0; semitones < 12; ++semitones)
        {
            const auto chord = written.transposed (semitones);
            auto found = false;

            for (const auto& match : namedVoicingsFor (chord))
            {
                if (match.named->key != named.key)
                    continue;

                found = true;

                CHECK (VoicingAnalyzer().analyse (match.voicing, chord).matchesChord);

                //  The shape is intact: the same intervals, wherever the root went.
                CHECK_EQ (match.voicing.size(), named.offsets.size());
                CHECK_EQ (match.voicing.spanInSemitones(),
                          named.offsets.back() - named.offsets.front());

                //  And in the register it was written in, not an octave away.
                CHECK (std::abs (match.voicing.lowestNote() - named.anchorNote)
                       <= semitonesPerOctave);
            }

            CHECK (found);
        }
    }
}

TEST ("a chord of another quality is offered none of them")
{
    /*  Matched on quality, which is what makes a shape found over Dm7 come back
        on every minor chord - and what must stop a minor shape turning up over
        a dominant. A half-diminished chord has nothing in this catalogue yet,
        and nothing is better than something nearby.
    */
    CHECK (namedVoicingsFor (chordFrom ("Cm7b5")).empty());

    //  And the ones that do match are the ones written for that family.
    for (const auto& match : namedVoicingsFor (chordFrom ("Fm11")))
        CHECK_EQ (static_cast<int> (chordFrom (match.named->writtenFor).quality()),
                  static_cast<int> (ChordQuality::minor));
}

TEST ("every source value is one some entry carries")
{
    /*  CLAUDE.md's rule about an enum value no record carries, asked of this
        enum: `brazilian` sat in `ReharmStyle` tagged on no rule at all, and
        the menu it would have shipped had an entry that was a lie.

        One of the three is **not** carried yet, and that is this test's answer
        rather than its failure. Seven entries are documented devices and one
        is a lesson's transcription - Kenny Barron's minor, where what was
        checked was the lesson sites rather than a primary document - and
        nothing here is a composite. It asserts the two that are carried and
        names the one that is not, so that adding a composite is a change
        somebody makes on purpose.
    */
    auto documented = 0;
    auto lessons = 0;
    auto composites = 0;

    for (const auto& named : namedVoicings())
    {
        documented += named.solidity == VoicingSource::documentedDevice;
        lessons += named.solidity == VoicingSource::teachingSite;
        composites += named.solidity == VoicingSource::composite;
    }

    CHECK (documented > 0);
    CHECK (lessons > 0);
    CHECK_EQ (composites, 0);

    //  Each still has something to say, since a shell writes the words.
    CHECK (! voicingSourceName (VoicingSource::documentedDevice).empty());
    CHECK (! voicingSourceName (VoicingSource::teachingSite).empty());
    CHECK (! voicingSourceName (VoicingSource::composite).empty());
}

TEST ("the A and B forms are the same notes, rotated")
{
    /*  What makes them a pair rather than two voicings: a pianist alternates
        them through a ii-V-I precisely because they hold the same four pitch
        classes, so the hand moves as little as it can. Asserted on the pitch
        classes, since the whole difference is which one is underneath.
    */
    const auto cm9 = chordFrom ("Cm9");
    const Voicing* a = nullptr;
    const Voicing* b = nullptr;

    const auto matches = namedVoicingsFor (cm9);

    for (const auto& match : matches)
    {
        if (match.named->key == "V01") a = &match.voicing;
        if (match.named->key == "V02") b = &match.voicing;
    }

    CHECK (a != nullptr);
    CHECK (b != nullptr);

    if (a != nullptr && b != nullptr)
    {
        CHECK_EQ (static_cast<int> (a->pitchClassMask()),
                  static_cast<int> (b->pitchClassMask()));

        //  And the rotation is real: the 7th is underneath in the B form.
        CHECK (b->lowestNote() != a->lowestNote());
    }
}

TEST ("and in a register it works in, in every key")
{
    /*  **The anchors are measured rather than chosen by eye**, and this is the
        measurement. `voicingFromShape` walks octaves to land the lowest voice
        nearest the anchor, so an anchor that suits the symbol an entry was
        written over can still put the same shape in the mud a tritone away:
        the rootless A form at an anchor of 51 draws the analyser's "muddy"
        finding in six keys of twelve, and in none at 60.

        The low-interval limit is the engine's own rule about its own register,
        which is why it is the thing asked here rather than a number this test
        invents.
    */
    auto checked = 0;

    for (const auto& named : namedVoicings())
    {
        const auto written = chordFrom (named.writtenFor);

        for (auto semitones = 0; semitones < 12; ++semitones)
        {
            const auto chord = written.transposed (semitones);

            for (const auto& match : namedVoicingsFor (chord))
            {
                if (match.named->key != named.key)
                    continue;

                ++checked;

                for (const auto& finding : VoicingAnalyzer().analyse (match.voicing, chord).findings)
                    if (finding.message.find ("muddy") != std::string::npos)
                        CHECK_EQ (named.key + " in " + chord.toString() + ": "
                                      + match.voicing.describe(),
                                  named.key + " in " + chord.toString() + ": not muddy");
            }
        }
    }

    CHECK (checked >= 12 * static_cast<int> (namedVoicings().size()));
}

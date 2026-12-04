#include "jazz/core/VoicingCatalogue.h"

#include <algorithm>

namespace jazz::core
{

std::string voicingSourceName (VoicingSource source)
{
    switch (source)
    {
        case VoicingSource::teachingSite:     return "a lesson's worked example";
        case VoicingSource::composite:        return "assembled from documented practice";
        case VoicingSource::documentedDevice: break;
    }

    return "a documented device";
}

namespace
{
    NamedVoicing entry (std::string key, std::string name, std::string summary,
                        std::string attribution, std::string source, VoicingSource solidity,
                        std::string writtenFor, std::vector<int> offsets, int anchorNote,
                        int weight)
    {
        NamedVoicing named;

        named.key = std::move (key);
        named.name = std::move (name);
        named.summary = std::move (summary);
        named.attribution = std::move (attribution);
        named.source = std::move (source);
        named.solidity = solidity;
        named.writtenFor = std::move (writtenFor);
        named.offsets = std::move (offsets);
        named.anchorNote = anchorNote;
        named.weight = weight;

        return named;
    }
}

const std::vector<NamedVoicing>& namedVoicings()
{
    static const std::vector<NamedVoicing> catalogue = []
    {
        std::vector<NamedVoicing> built;

        /*  **The rootless A and B forms, which are the bread and butter.**

            The interval sets are the ones every source gives - 3-5-7-9 and its
            rotation 7-9-3-5, flattened for minor - and they are what is
            checked. **The naming and the credit are weaker than the notes**,
            and the file says so rather than quietly rounding up: "A form" and
            "B form" are how jazz piano is taught and how Sher Music's own
            excerpt words it, but which of Levine's two books labels them that
            way is something a reader should check, and crediting Bill Evans is
            convention rather than a transcription. `VoicingSource` is where
            that difference lives - compare Kenny Barron's below, which is
            `teachingSite` because what was checked was lesson transcriptions
            rather than a primary document.

            Four notes, no root, the 5th in - which is what makes them different
            from anything `idiomaticVoicings` builds: its rootless base shapes
            are the three-note 3-7-9 and 7-3-13. A form is 3-5-7-9 from the
            bottom, B form is the same four notes rotated so the 7th is
            underneath, and a pianist alternates them precisely so that the
            hand moves least through a ii-V-I. They are in every method book
            there is, which is why the attribution names the catalogue rather
            than claiming a recording. */
        built.push_back (entry (
            "V01", "Rootless A form, minor",
            "3-5-7-9 with no root. The left hand's starting position on a ii chord.",
            "Bill Evans, by convention - the A and B positions as jazz piano is taught",
            "Mark Levine, The Jazz Piano Book (Sher Music, 1989), and The Jazz Theory Book",
            VoicingSource::documentedDevice,
            "Cm9", { 3, 7, 10, 14 }, 60, 100));

        built.push_back (entry (
            "V02", "Rootless B form, minor",
            "The same four notes with the 7th underneath - 7-9-3-5. What the hand "
            "drops to so the next chord is nearer.",
            "Bill Evans, by convention - the A and B positions as jazz piano is taught",
            "Mark Levine, The Jazz Piano Book (Sher Music, 1989), and The Jazz Theory Book",
            VoicingSource::documentedDevice,
            "Cm9", { 10, 14, 15, 19 }, 60, 100));

        built.push_back (entry (
            "V03", "Rootless A form, dominant",
            "3-13-7-9. The 13th where the 5th would be, which is what a dominant "
            "wants there.",
            "Bill Evans, by convention - the A and B positions as jazz piano is taught",
            "Mark Levine, The Jazz Piano Book (Sher Music, 1989), and The Jazz Theory Book",
            VoicingSource::documentedDevice,
            "C13", { 4, 9, 10, 14 }, 60, 100));

        built.push_back (entry (
            "V04", "Rootless B form, dominant",
            "7-9-3-13, the A form rotated. A semitone of movement takes it to the "
            "minor B form a fourth away.",
            "Bill Evans, by convention - the A and B positions as jazz piano is taught",
            "Mark Levine, The Jazz Piano Book (Sher Music, 1989), and The Jazz Theory Book",
            VoicingSource::documentedDevice,
            "C13", { 10, 14, 16, 21 }, 60, 100));

        built.push_back (entry (
            "V05", "Rootless A form, major",
            "3-5-7-9 over a major 9th - the resolution the two above are heading for.",
            "Bill Evans, by convention - the A and B positions as jazz piano is taught",
            "Mark Levine, The Jazz Piano Book (Sher Music, 1989), and The Jazz Theory Book",
            VoicingSource::documentedDevice,
            "Cmaj9", { 4, 7, 11, 14 }, 60, 100));

        built.push_back (entry (
            "V06", "Rootless B form, major",
            "7-9-3-5, with the major 7th underneath.",
            "Bill Evans, by convention - the A and B positions as jazz piano is taught",
            "Mark Levine, The Jazz Piano Book (Sher Music, 1989), and The Jazz Theory Book",
            VoicingSource::documentedDevice,
            "Cmaj9", { 11, 14, 16, 19 }, 60, 90));

        /*  **The So What chord**, which is the one voicing in here that a
            listener can name. Three perfect fourths with a major third on top -
            E A D G B, read from the bottom - and it is filed as the minor 11th
            it spells from that bottom note rather than as the Dm7 it answers on
            the record, because the bottom note is the root of what the notes
            say. That it is heard over a D minor chord is exactly the
            F9sus4-or-Fm11 ambiguity `docs/HANDOFF.md` records about
            `ChordIdentifier`, and filing it by what it spells is this
            catalogue's way of not guessing. */
        built.push_back (entry (
            "V07", "The So What chord",
            "Three perfect fourths and a major third on top. Quartal, so it says "
            "the mode rather than the chord - which is the point of it.",
            "Bill Evans, answering the head of Miles Davis' So What",
            "Kind of Blue (1959)", VoicingSource::documentedDevice,
            "Cm11", { 0, 5, 10, 15, 19 }, 52, 80));

        /*  **Kenny Barron's minor**, two stacked fifths in each hand a semitone
            apart: root-5-9 under b3-b7-11. The 11th comes out on top, which is
            what makes it a voicing for when the 11th is the melody rather than a
            general-purpose one - so it is drawn less often than the A and B
            forms above, which is what `weight` is for. */
        built.push_back (entry (
            "V08", "Kenny Barron's minor",
            "Two stacked fifths in each hand, a semitone apart: root-5-9 under "
            "b3-b7-11. The 11th on top, so it wants the 11th in the melody.",
            "Kenny Barron",
            "transcribed on the piano lesson sites; the LH-RH split is the thing to check",
            VoicingSource::teachingSite,
            "Cm11", { 0, 7, 14, 15, 22, 29 }, 50, 70));

        /*  **The maj7 a whole step below the root**, over the root and the 5th:
            root, 5, b7, 9, 11, 13. The voicing for a chord nobody plays the
            3rd of - a dominant 11th's major 3rd would sit a minor 9th under its
            11th - and it is the same sonority a chart writes as the slash chord
            `Bbmaj7/C`, which is where to go and check it.

            Filed over `C11` and matched on quality, so it is offered for every
            dominant chord until `meets` has its say: a plain `C7` or a `C13`
            names neither the 11th nor the 13th, so a strict drill on those
            rejects it and it is never put up. That filter is the catalogue's
            own rule doing its job rather than a special case. */
        built.push_back (entry (
            "V09", "The maj7 a whole step below",
            "Root and 5th underneath, the major 7th chord a tone below on top. No 3rd - "
            "it would clash a minor 9th under the 11th.",
            "standard practice on dominant 11th and 13sus4 chords",
            "charts write the same sonority as the slash chord Bbmaj7/C",
            VoicingSource::documentedDevice,
            "C11", { 0, 7, 10, 14, 17, 21 }, 53, 85));

        return built;
    }();

    return catalogue;
}

std::vector<NamedVoicingMatch> namedVoicingsFor (const ChordSymbol& chord)
{
    std::vector<NamedVoicingMatch> found;

    for (const auto& named : namedVoicings())
    {
        const auto written = ChordSymbol::parse (named.writtenFor);

        /*  A symbol in this file that will not parse is a typo here rather than
            anything a caller did, and it comes out as no match - caught by the
            test that every entry's example symbol parses. */
        if (! written.has_value() || written->quality() != chord.quality())
            continue;

        VoicingShape shape;
        shape.quality = chord.quality();
        shape.offsets = named.offsets;
        shape.anchorNote = named.anchorNote;

        found.push_back ({ &named, voicingFromShape (chord, shape) });
    }

    return found;
}

} // namespace jazz::core

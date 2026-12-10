#include "TestFramework.h"
#include "JsonWellFormed.h"

#include <cctype>
#include "jazz/api/EngineApi.h"

#include <string>

using namespace jazz::api;

namespace
{
    /** True when @p json contains @p fragment verbatim.

        These tests are about the wire format both shells read, so they assert
        on the text rather than on a parsed object: the page's JSON.parse is the
        only parser involved in the real thing, and a field renamed here would
        break it silently.
    */
    bool contains (const std::string& json, const std::string& fragment)
    {
        return json.find (fragment) != std::string::npos;
    }

    /** Just the hits of a comp plan - what the band actually plays.

        Compared instead of the whole reply because the reply also echoes the
        style's *name*, and a described style deliberately has none to echo: it
        carries no key, name or summary, which is what keeps its grammar free
        of quoting. Two plans being the same comp is a question about the
        hits, and this is the part that answers it.
    */
    std::string hitsOf (const std::string& json)
    {
        const auto at = json.find ("\"hits\":");

        if (at == std::string::npos)
            return "(no hits)";

        const auto close = json.find ("}]", at);

        return json.substr (at, close == std::string::npos ? std::string::npos
                                                          : close + 2 - at);
    }

    /** One style's `reference` out of `compStyles()`'s answer.

        Read back out of the engine's own reply rather than written here, so
        the round-trip test holds no second copy of the catalogue - the thing
        a fixture would quietly become.
    */
    std::string referenceFor (const std::string& styles, const std::string& key)
    {
        const auto at = styles.find ("\"key\":\"" + key + "\"");

        if (at == std::string::npos)
            return {};

        const std::string marker = "\"reference\":\"";
        const auto from = styles.find (marker, at);

        if (from == std::string::npos)
            return {};

        const auto begin = from + marker.size();

        return styles.substr (begin, styles.find ('"', begin) - begin);
    }
}

TEST ("a chart comes back as JSON the page can read")
{
    const auto json = parseChart ("| Dm7 | G7 | Cmaj7 |");

    CHECK (contains (json, "\"ok\":true"));

    // Bars arrive as a numbered list, not a count: three bars means indices
    // 0 to 2 and no third.
    CHECK (contains (json, "\"measures\":["));
    CHECK (contains (json, "\"index\":2"));
    CHECK (! contains (json, "\"index\":3"));

    CHECK (contains (json, "\"symbol\":\"Dm7\""));
    CHECK (contains (json, "\"symbol\":\"G7\""));
    CHECK (contains (json, "\"symbol\":\"Cmaj7\""));
}

TEST ("a chart that cannot be read says so rather than coming back empty")
{
    const auto json = parseChart ("| Dm7 | G13b |");

    // Either the whole parse fails or the chord is named as unreadable, but the
    // answer never pretends the chart is complete.
    CHECK (contains (json, "\"ok\":false") || contains (json, "G13b"));
}

TEST ("scales for a chord name the primary suggestion")
{
    const auto json = scalesForChord ("Dm7", "");

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "Dorian"));
}

TEST ("an unreadable chord symbol is an error object, not a crash")
{
    const auto json = scalesForChord ("not a chord", "");

    CHECK (contains (json, "\"ok\":false"));
    CHECK (contains (json, "\"error\":"));
}

TEST ("naming a voicing returns the readings")
{
    // F3 C4 E4 - a rootless D minor voicing.
    const auto json = identifyChord ("53,60,64");

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "Dm"));
}

TEST ("a chord no name explains returns no readings rather than a guess")
{
    const auto json = identifyChord ("60,61,62,63");

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"readings\":[]"));
}

TEST ("an iReal Pro link survives a round trip through the API")
{
    const auto exported = exportIRealPro ("| Dm7 | G7 | Cmaj7 |", "Test Tune", "Nobody",
                                          "Medium Swing", 4, 4);

    CHECK (contains (exported, "\"ok\":true"));
    CHECK (contains (exported, "irealbook://"));
    CHECK (contains (exported, "Test Tune"));

    // Pull the link back out of the JSON and read it again.
    const auto linkStart = exported.find ("irealbook://");
    const auto linkEnd = exported.find ('"', linkStart);

    CHECK (linkStart != std::string::npos);
    CHECK (linkEnd != std::string::npos);

    if (linkStart == std::string::npos || linkEnd == std::string::npos)
        return;

    const auto link = exported.substr (linkStart, linkEnd - linkStart);
    const auto reimported = importIRealPro (link.c_str());

    CHECK (contains (reimported, "\"ok\":true"));
    CHECK (contains (reimported, "\"bars\":3"));
    CHECK (contains (reimported, "Dm7"));
}

TEST ("the metre survives a round trip through the API")
{
    /*  A progression text carries chords and barlines and nothing about how a
        bar is counted, so the chart this rebuilds opens in four unless the
        shell says otherwise. It is the shell that knows - the readers have
        always brought a time signature in - and until it was on this wire a
        waltz imported and exported came back in four. */
    const auto exported = exportIRealPro ("| Dm7 | G7 | Cmaj7 |", "Waltz", "Nobody",
                                          "Jazz Waltz", 3, 4);

    const auto linkStart = exported.find ("irealbook://");
    const auto linkEnd = exported.find ('"', linkStart);

    CHECK (linkStart != std::string::npos);
    CHECK (linkEnd != std::string::npos);

    if (linkStart == std::string::npos || linkEnd == std::string::npos)
        return;

    const auto link = exported.substr (linkStart, linkEnd - linkStart);

    CHECK (contains (link, "T34"));
    CHECK (contains (importIRealPro (link.c_str()), "\"beatsPerBar\":3"));
}

TEST ("a shell that does not know its metre leaves the chart's own alone")
{
    /*  Zero is what an older shell effectively sent and what one with nothing
        to say should send. It must not be read as a metre of nought, and it
        must not be read as an instruction either: the text's own default
        stands, which is what every caller got before this was on the wire. */
    const auto exported = exportIRealPro ("| Dm7 | G7 |", "No Metre", "", "", 0, 0);

    CHECK (contains (exported, "\"ok\":true"));
    CHECK (contains (exported, "T44"));
}

TEST ("every plan is offered, each saying how many bars it moves")
{
    const auto json = reharmPlans ("| Dm7 | G7 | Cmaj7 | Cmaj7 |");

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "Minimal touch"));
    CHECK (contains (json, "Recommended"));
    CHECK (contains (json, "Out there"));
    CHECK (contains (json, "\"barsChanged\":"));
}

TEST ("a voicing is analysed against the chord the bar asks for")
{
    // D F A C against Dm7: the chord, in root position.
    const auto json = analyseVoicing ("Dm7", "50,53,57,60", "", 1);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"score\":"));
}

TEST ("asking for a shape returns voicings in it")
{
    const auto json = idiomaticVoicings ("Dm7", 0, "rootless", 0);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"notes\":"));
}

//==============================================================================
// The solo calls are the one stateful corner of the API: there is one take in
// the process, so each of these arms its own rather than leaning on the last.

TEST ("arming a take clears whatever the last one left")
{
    soloSetBar (0, "Dm7", "", "");
    soloStartTake();
    soloPlayNote (62);
    soloPlayNote (65);

    const auto armed = soloStartTake();

    CHECK (contains (armed, "\"taking\":true"));
    CHECK (contains (armed, "\"total\":0"));
}

TEST ("a played note comes back with its colour, its degree and the running count")
{
    soloStartTake();
    soloSetBar (0, "Dm7", "", "");

    const auto json = soloPlayNote (62);   // D - the root

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"colour\":\"chordTone\""));
    CHECK (contains (json, "\"degree\":\"R\""));
    CHECK (contains (json, "\"name\":\"D4\""));
    CHECK (contains (json, "\"chord\":\"Dm7\""));
    CHECK (contains (json, "\"chordTones\":1"));
}

TEST ("a chord in the line crosses the wire read as a chord")
{
    soloStartTake();
    soloSetBar (0, "Dm7", "", "");

    soloPlayNote (57);                        // A3, on its own: a line, not a chord
    const auto alone = soloPlayNote (53, -1, 0, 0);

    CHECK (contains (alone, "\"voicing\":null"));

    // Struck with the one before it, and there is a chord to read: F and C
    // under Dm7 are the b3 and the b7, which is the whole of what it needs.
    const auto pair = soloPlayNote (60, -1, 0, 1);

    CHECK (contains (pair, "\"melodyName\":\"C4\""));
    CHECK (contains (pair, "\"saysTheChord\":true"));
    CHECK (contains (pair, "\"chord\":\"Dm7\""));
}

TEST ("a passing chord crosses the wire named, not marked")
{
    soloStartTake();
    soloSetBar (0, "Dm7", "", "");

    soloPlayNote (51);                        // Eb Gb A C - Ebdim7 through the bar
    soloPlayNote (54, -1, 0, 1);
    soloPlayNote (57, -1, 0, 1);

    const auto json = soloPlayNote (60, -1, 0, 1);

    CHECK (contains (json, "\"saysTheChord\":false"));
    CHECK (contains (json, "\"spelled\":\"Ebdim7\""));
    CHECK (contains (json, "\"reading\":\"C4 on top"));

    const auto take = soloEndTake();

    CHECK (contains (take, "\"chordsPlayed\":1"));
    CHECK (contains (take, "\"chordsSpellingTheBar\":0"));
    CHECK (contains (take, "\"chords\":[{"));
}

TEST ("a chart brings its time signature with it")
{
    /*  iReal Pro writes the metre into the body of the link as a T token, not
        into the header fields, and the reader has always pulled it out; until
        now nothing asked for it, so a waltz arrived as a waltz and was counted
        in four. */
    const auto waltz = importIRealPro ("irealb://Blue%20Waltz=Someone==Medium%20Swing===="
                                      "*A{T34Dm7 |G7 |C^7 |C^7 }");

    CHECK (contains (waltz, "\"ok\":true"));
    CHECK (contains (waltz, "\"beatsPerBar\":3"));
    CHECK (contains (waltz, "\"beatUnit\":4"));

    const auto five = importIRealPro ("irealb://Take%20Some=Nobody==Medium%20Swing===="
                                     "*A{T54Dm7 |G7 |C^7 |C^7 }");

    CHECK (contains (five, "\"beatsPerBar\":5"));
    CHECK (contains (five, "\"beatUnit\":4"));
}

TEST ("a chart with nothing to say about its metre says four four")
{
    const auto plain = importIRealPro ("irealb://Plain=Nobody==Medium Swing===*A{Dm7 |G7 |C^7 |C^7 }");

    CHECK (contains (plain, "\"beatsPerBar\":4"));
    CHECK (contains (plain, "\"beatUnit\":4"));
}

TEST ("a note outside the scale comes across as open, with what would close it")
{
    /*  Not "outside": nothing knows that yet, and the wire should not say it
        before the window has had its chance. What it can say is the degree, and
        the note a step away that would land it. */
    soloStartTake();
    soloSetBar (0, "Cmaj7", "", "");

    const auto json = soloPlayNote (61);   // Db over Cmaj7

    CHECK (contains (json, "\"colour\":\"unresolved\""));
    CHECK (contains (json, "\"degree\":\"b9\""));
    CHECK (contains (json, "\"wantsToReach\":\"C4\""));
    CHECK (contains (json, "\"wantsToReachStep\":-1"));
    CHECK (contains (json, "\"unresolved\":1"));
    CHECK (contains (json, "\"settled\":0"));
}

TEST ("a note the line never closed is reported as soon as nothing can reach it")
{
    soloStartTake();
    soloSetBar (0, "Cmaj7", "", "");

    soloPlayNote (61);

    // The very next note lands somewhere else, which is the earliest moment
    // the verdict is true - and so the moment the wire carries it.
    const auto json = soloPlayNote (72);

    CHECK (contains (json, "\"stranded\":[{\"name\":\"Db4\",\"midi\":61,\"kind\":\"\",\"to\":\"\"}]"));
    CHECK (contains (json, "\"outside\":1"));
}

TEST ("the bar a player moves to answers with what they have done on it")
{
    soloStartTake();

    soloSetBar (0, "Dm7", "", "");
    soloPlayNote (62);
    soloPlayNote (65);

    soloSetBar (1, "G7", "", "");
    soloPlayNote (67);

    // Back to the first bar: its own two notes, not the take's three.
    const auto json = soloSetBar (0, "Dm7", "", "");

    CHECK (contains (json, "\"bar\":{\"index\":0"));
    CHECK (contains (json, "\"chordTones\":2"));
    CHECK (contains (json, "\"take\":{\"total\":3"));
}

TEST ("a note that resolves an earlier one says so, and resends the bar it changed")
{
    /*  Db over Dm7 is outside; landing C over the next bar makes it a
        chromatic approach into that bar's root. The bar it changed is the one
        behind, so the reply has to carry that bar too - a shell that only read
        the bar just played into would leave the earlier one drawing numbers
        that stopped being true. */
    soloStartTake();

    soloSetBar (0, "Dm7", "", "");
    soloPlayNote (62);
    soloPlayNote (61);

    soloSetBar (1, "Cmaj7", "", "");
    const auto json = soloPlayNote (60);

    // D, Db, C is a descending chromatic line, so the fuller reading wins:
    // the Db was passed through, not merely leaned on.
    CHECK (contains (json, "\"resolved\":[{\"name\":\"Db4\",\"midi\":61,\"kind\":\"passing\",\"to\":\"C4\"}]"));
    CHECK (contains (json, "\"bar\":{\"index\":1"));
    CHECK (contains (json, "\"index\":0"));          // the earlier bar came back too
    CHECK (contains (json, "\"approachTones\":1"));
}

TEST ("an enclosure comes across the wire as one, not as an approach note")
{
    soloStartTake();
    soloSetBar (0, "Dm7", "", "");

    soloPlayNote (63);
    soloPlayNote (61);

    const auto json = soloPlayNote (62);

    // Both notes of it, and neither called a chromatic approach - which the
    // second of them would honestly answer to on its own.
    CHECK (contains (json, "\"kind\":\"enclosure\""));
    CHECK (! contains (json, "\"kind\":\"chromatic\""));
}

TEST ("a take that never coloured a bar says which bar, on the bar")
{
    soloStartTake();
    soloSetBar (0, "Dm7", "", "");
    soloPlayNote (62);
    soloPlayNote (65);
    soloPlayNote (69);

    const auto json = soloEndTake();

    CHECK (contains (json, "\"neverLeftTheChord\":true"));
    CHECK (contains (json, "\"leaps\":"));
    CHECK (contains (json, "\"range\":"));
}

TEST ("the scale a bar is read against comes across with it")
{
    soloStartTake();

    // Bb over Dm7: outside D Dorian, inside D Aeolian.
    soloSetBar (0, "Dm7", "", "");
    CHECK (contains (soloPlayNote (70), "\"colour\":\"unresolved\""));

    soloSetBar (0, "Dm7", "D Aeolian", "");
    CHECK (contains (soloPlayNote (70), "\"colour\":\"scaleTone\""));
}

TEST ("a bar that is not a chord is an error rather than a silent no-op")
{
    const auto json = soloSetBar (0, "not a chord", "", "");

    CHECK (contains (json, "\"ok\":false"));
    CHECK (contains (json, "\"error\":"));
}

TEST ("ending a take hands back the whole thing, bar by bar")
{
    soloStartTake();

    soloSetBar (0, "Dm7", "", "");
    soloPlayNote (62);
    soloPlayNote (65);

    soloSetBar (1, "G7", "", "");
    soloPlayNote (67);

    const auto json = soloEndTake();

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"taking\":false"));
    CHECK (contains (json, "3 notes over 2 bars"));
    CHECK (contains (json, "\"bars\":[{\"index\":0"));
    CHECK (contains (json, "\"index\":1"));
    CHECK (contains (json, "\"observations\":"));
}

TEST ("a line says what it drew on")
{
    /*  A sixteen-bar standard, because four bars give a lick almost nowhere to
        fit - which is the mistake the round trip in `LineWriterTests` made for
        a while, reporting that quoting worked without ever having quoted. */
    const auto json = improvisedLine ("| Dm7 | G7 | Cmaj7 | Cmaj7 | Em7 | A7 | Dm7 | Dm7 "
                                      "| Gm7 | C7 | Fmaj7 | Fmaj7 | Bm7b5 | E7 | Am7 | Am7 |",
                                      0, 15, "", "bebop", 1);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"licks\":[{"));
    CHECK (contains (json, "\"attribution\":"));
    CHECK (contains (json, "\"source\":"));

    // Per note as well as per line, so a shell can say which notes were the
    // quote rather than only that there was one.
    CHECK (contains (json, "\"lick\":\"L"));

    // And a generated note says so by saying nothing.
    CHECK (contains (json, "\"lick\":\"\""));

    // The rhythm crosses too: a quoted note is the source's own length.
    CHECK (contains (json, "\"length\":"));
}

TEST ("a line that quoted nothing claims nothing")
{
    /*  The negative control, and the one a shell feature-detects against: a
        chart no lick can be played over is written entirely by the generator,
        and must come back with an empty list rather than the nearest thing the
        catalogue had.

        It was four chords of qualities the catalogue did not reach; the licks
        that closed that gap want two bars of a sus or a minor-major, so the
        chart below gives each of them one. The reason it quotes nothing is now
        the boundary rule rather than the harmony - see the matching test in
        `LickCatalogueTests`. */
    const auto json = improvisedLine ("| Csus4 | CmMaj7 | Ebsus4 | AbmMaj7 |",
                                      0, 3, "", "bebop", 1);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"licks\":[]"));
    CHECK (! contains (json, "\"lick\":\"L"));
}

TEST ("the same seed draws the same licks")
{
    /*  `compPlan`'s contract, and the line writer has always been held to it:
        the same seed is the same line note for note in both shells. Quoting is
        a weighted draw, so it is one more thing that had to stay reproducible. */
    const std::string tune = "| Dm7 | G7 | Cmaj7 | Cmaj7 | Em7 | A7 | Dm7 | Dm7 |";

    CHECK_EQ (improvisedLine (tune.c_str(), 0, 7, "", "bebop", 9),
              improvisedLine (tune.c_str(), 0, 7, "", "bebop", 9));

    CHECK (improvisedLine (tune.c_str(), 0, 7, "", "bebop", 9)
           != improvisedLine (tune.c_str(), 0, 7, "", "bebop", 10));
}

TEST ("a take's placement comes back against the style the shell named")
{
    soloStartTake();
    soloSetBar (0, "Dm7", "", "bebop", 4);

    // Four eighths from the downbeat - tick 12 of 24 is the and of the
    // beat, written out the way this file writes every other wire number.
    soloPlayNote (62, 0, 0);
    soloPlayNote (65, 0, 12);
    soloPlayNote (69, 1, 0);
    soloPlayNote (72, 1, 12);

    const auto json = soloEndTake ("bebop");

    CHECK (contains (json, "\"placement\":{"));
    CHECK (contains (json, "\"style\":\"bebop\""));
    CHECK (contains (json, "\"styleName\":\"Bebop\""));
    CHECK (contains (json, "\"fit\":100"));
    CHECK (contains (json, "\"grid\":100"));
    CHECK (contains (json, "\"phrases\":[{"));

    // The counts a bar has always kept and nothing could see.
    CHECK (contains (json, "\"onStrongBeats\":"));
    CHECK (contains (json, "\"chordTonesOnStrongBeats\":"));
}

TEST ("a take with no style named gets no placement at all")
{
    /*  Not a nought and not a reading against whichever style happens to be
        first. A number needs a standard the player chose, and a shell that
        named none has not given one. */
    soloStartTake();
    soloSetBar (0, "Dm7", "", "", 4);
    soloPlayNote (62, 0, 0);
    soloPlayNote (65, 0, 12);

    CHECK (contains (soloEndTake (""), "\"placement\":null"));
}

TEST ("a take with no clock behind it names a style and still has no number")
{
    /*  The other silence, and a different one: the style is there, so the
        reading comes back and says what it would read - it is the fit that
        has nothing to stand on. A page drawing a nought here would say
        exactly the thing the engine was careful not to. */
    soloStartTake();
    soloSetBar (0, "Dm7", "", "bebop", 4);
    soloPlayNote (62);
    soloPlayNote (65);

    const auto json = soloEndTake ("bebop");

    CHECK (contains (json, "\"placement\":{"));
    CHECK (contains (json, "\"fit\":null"));
    CHECK (contains (json, "\"placed\":0"));
    CHECK (contains (json, "Nothing was counting"));
}

TEST ("the placement reads against the metre the take was set up with")
{
    /*  The metre comes off the analyser's own options rather than out of a
        second argument, so a waltz cannot be read as four. In three only the
        downbeat is strong, which is the whole character of the metre - and
        `strengthAt` is the one place that knows it. */
    soloStartTake();
    soloSetBar (0, "Dm7", "", "bebop", 3);

    soloPlayNote (62, 0, 0);   // one - strong in any metre
    soloPlayNote (65, 1, 0);   // two
    soloPlayNote (69, 2, 0);   // three - strong in four, not in three

    CHECK (contains (soloEndTake ("bebop"), "\"onStrongBeats\":1"));
}

TEST ("a placement number is never a mark in the practice record")
{
    /*  The rule the record has kept since it was written, and the one that
        matters most now there are two numbers rather than one: a count beside
        an earlier count is a fact, a mark beside an earlier mark is a verdict
        about a person. Nothing on the wire out of the log carries either. */
    soloStartTake();
    soloSetBar (0, "Dm7", "", "bebop", 4);
    soloPlayNote (62, 0, 0);
    soloEndTake ("bebop");

    const auto reading = practiceReading ("", 0);

    CHECK (! contains (reading, "fit"));
    CHECK (! contains (reading, "score"));
}

TEST ("a take with nothing in it says so rather than reporting zero per cent")
{
    soloStartTake();

    const auto json = soloEndTake();

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "Nothing played"));
    CHECK (contains (json, "\"observations\":[]"));
}

TEST ("the styles come across with a key, a name and a line to read")
{
    const auto json = scaleStyles();

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"key\":\"modes\""));
    CHECK (contains (json, "\"key\":\"everything\""));
    CHECK (contains (json, "\"name\":\"The modes\""));
    CHECK (contains (json, "\"summary\":"));
}

TEST ("the line styles come across, each naming a vocabulary and a shape")
{
    const auto json = lineStyles();

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"key\":\"bebop\""));
    CHECK (contains (json, "\"key\":\"modal\""));
    CHECK (contains (json, "\"name\":\"Bebop\""));
    CHECK (contains (json, "\"summary\":"));

    // The scale vocabulary crosses, because a shell reading a take back has to
    // use the same one the writer used or half the line colours wrong.
    CHECK (contains (json, "\"scaleStyle\":\"bebop\""));
    CHECK (contains (json, "\"scaleStyle\":\"modes\""));

    CHECK (contains (json, "\"usesApproaches\":true"));
    CHECK (contains (json, "\"usesApproaches\":false"));
    CHECK (contains (json, "\"feel\":\"eighths\""));
    CHECK (contains (json, "\"ticksPerBeat\":24"));
}

TEST ("a line says which style wrote it, and what to read it against")
{
    const auto json = improvisedLine ("| Dm7 | G7 | Cmaj7 |", 0, 2, "", "modal", 7);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"style\":\"modal\""));
    CHECK (contains (json, "\"scaleStyle\":\"modes\""));
    CHECK (contains (json, "\"notes\":["));

    /*  An unknown style still writes a line rather than failing - the promise
        every catalogue here makes - and says which one it fell back to, so a
        shell can tell it did not get what it asked for. */
    const auto unknown = improvisedLine ("| Dm7 | G7 |", 0, 1, "", "no-such-style", 7);

    CHECK (contains (unknown, "\"ok\":true"));
    CHECK (contains (unknown, "\"style\":\"bebop\""));

    // ...and its control: a style that *is* known is not reported as bebop.
    CHECK (! contains (improvisedLine ("| Dm7 | G7 |", 0, 1, "", "blues", 7),
                       "\"style\":\"bebop\""));
}

TEST ("the grooves come across, with the one this chart asks for named")
{
    const auto json = grooves ("Medium Swing");

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"forThisChart\":\"swing\""));
    CHECK (contains (json, "\"key\":\"straight\""));
    CHECK (contains (json, "\"key\":\"shuffle\""));
    CHECK (contains (json, "\"name\":\"Medium swing\""));
    CHECK (contains (json, "\"summary\":"));

    // The feel crosses as the word, never the enumerator.
    CHECK (contains (json, "\"feel\":\"eighths\""));
}

TEST ("a chart that never said it swung is told to play it even")
{
    /*  The half that matters. Before grooves the page decided this with a bare
        /swing/i test, and the same tunes have to come out the same way - a
        wire that guessed at swing would start bending the eighths of every
        bossa in the library. */
    CHECK (contains (grooves (""), "\"forThisChart\":\"straight\""));
    CHECK (contains (grooves ("Bossa Nova"), "\"forThisChart\":\"straight\""));
    CHECK (contains (grooves (nullptr), "\"forThisChart\":\"straight\""));

    // ...and its control, or a wire that always said "straight" would pass.
    CHECK (contains (grooves ("Slow Blues Shuffle"), "\"forThisChart\":\"shuffle\""));
    CHECK (contains (grooves ("Ballad"), "\"forThisChart\":\"ballad\""));
}

TEST ("an upbeat crosses as a number JSON can read, in every locale")
{
    /*  The only non-integers on this wire. `std::to_string` would have written
        them through the C locale, so a machine set to one that uses a comma
        would have emitted 0,667 - which is not one number in JSON, it is two
        with a comma between them. */
    const auto json = grooves ("Medium Swing");

    CHECK (contains (json, "\"upbeatWhenSlow\":0.66667"));
    CHECK (contains (json, "\"upbeatWhenFast\":0.57"));
    CHECK (contains (json, "\"upbeatWhenSlow\":0.75"));

    // The failure this guards is a decimal comma, which would split one number
    // into two. Nothing on this wire writes a digit, a comma and then a digit.
    for (std::size_t i = 1; i + 1 < json.size(); ++i)
        if (json[i] == ',')
            CHECK (! (std::isdigit (static_cast<unsigned char> (json[i - 1])) != 0
                   && std::isdigit (static_cast<unsigned char> (json[i + 1])) != 0));

    CHECK (contains (json, "\"even\":true"));    // the straight one
    CHECK (contains (json, "\"even\":false"));   // and everything else
}

TEST ("a style narrows the scales offered for a chord")
{
    const auto everything = scalesForChord ("Dm7", "everything");
    const auto pentatonics = scalesForChord ("Dm7", "pentatonic");

    CHECK (contains (everything, "Dorian"));
    CHECK (! contains (pentatonics, "Dorian"));
    CHECK (contains (pentatonics, "Pentatonic"));
    CHECK (contains (pentatonics, "\"styleHasNothing\":false"));
}

TEST ("a style with nothing for a chord shows the rest and says so")
{
    const auto json = scalesForChord ("Cdim7", "bebop");

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"styleHasNothing\":true"));
    CHECK (contains (json, "\"scales\":[{"));
}

TEST ("the bar is read against the style it was given")
{
    soloStartTake();

    // E over Dm7 is the 9th: in D Dorian, not in D minor pentatonic.
    soloSetBar (0, "Dm7", "", "modes");
    CHECK (contains (soloPlayNote (64), "\"colour\":\"scaleTone\""));

    soloSetBar (0, "Dm7", "", "pentatonic");
    CHECK (contains (soloPlayNote (64), "\"colour\":\"unresolved\""));
}

TEST ("the wire hands back a comping voicing, and leads it from the last one")
{
    const auto opening = compingVoicing ("Dm7", "");

    CHECK (contains (opening, "\"ok\":true"));
    CHECK (contains (opening, "\"notes\":["));
    CHECK (contains (opening, "\"describe\":"));

    // Dm7 to G7 over a common tone: the wire has to carry the previous voicing
    // in, or every chord is spelled from scratch and the hands jump.
    CHECK (contains (compingVoicing ("G7", "65,72,76,83"), "\"notes\":[65,71,76,81]"));
}

TEST ("a comping voicing is refused for something that is not a chord")
{
    CHECK (contains (compingVoicing ("not a chord", ""), "\"ok\":false"));
}

TEST ("the comping styles go over the wire for a shell to build a menu from")
{
    const auto json = compStyles();

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"key\":\"four\""));
    CHECK (contains (json, "\"key\":\"basie\""));
    CHECK (contains (json, "\"summary\":"));

    // The feel goes too, so a page can say "triplet" without a second copy of
    // the list to go stale.
    CHECK (contains (json, "eighth-note triplets"));
}

TEST ("a comp plan goes over as positions, never as times")
{
    /*  The whole division this rests on: the engine has no clock, so a hit is
        a beat and a tick and the shell turns that into a moment. A plan
        carrying seconds would have put a tempo in the engine. */
    const auto json = compPlan ("| Dm7 | G7 | Cmaj7 | Cmaj7 |", "charleston", 0, 3, 7);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"ticksPerBeat\":24"));
    CHECK (contains (json, "\"beat\":"));
    CHECK (contains (json, "\"tick\":"));
    CHECK (contains (json, "\"notes\":["));
    CHECK (! contains (json, "\"seconds\""));
    CHECK (! contains (json, "\"when\""));
}

TEST ("the same seed gives the same plan over the wire too")
{
    CHECK_EQ (compPlan ("| Dm7 | G7 |", "basie", 0, 1, 3),
              compPlan ("| Dm7 | G7 |", "basie", 0, 1, 3));

    CHECK (compPlan ("| Dm7 | G7 |", "basie", 0, 1, 3)
             != compPlan ("| Dm7 | G7 |", "four", 0, 1, 3));
}

TEST ("a plan for something that is not a chart is refused")
{
    // Not "|||" - that is a real, if empty, one-bar chart. Text with no bar
    // lines in it at all is the thing the reader turns away.
    CHECK (contains (compPlan ("nothing like a chart", "four", 0, 1, 1), "\"ok\":false"));
}

TEST ("a bar with no chord in it is comped with silence, not with a guess")
{
    const auto json = compPlan ("| |", "four", 0, 0, 1);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"hits\":[]"));
}

TEST ("the comping styles carry the register and the density they expect")
{
    /*  A page showing what a style asks for must not hold its own copy of the
        numbers, for the same reason it holds no copy of the scale styles. */
    const auto json = compStyles();

    CHECK (contains (json, "\"fewestPerBar\":"));
    CHECK (contains (json, "\"mostPerBar\":"));
    CHECK (contains (json, "\"lowestNote\":"));
    CHECK (contains (json, "\"highestNote\":"));

    // How far the band strays from its own figure, which a shell shows and
    // never decides.
    CHECK (contains (json, "\"variation\":"));
}

TEST ("a style carries its figure, so a shell can draw one and copy it")
{
    /*  This used to assert the opposite - that `slots` never crossed - on the
        grounds that "placing a hit is the engine's job, and a copy of the slot
        table in a shell is where a second theory starts."

        That rule narrows rather than falls, and the narrowed version is the
        one that was always meant. What starts a second theory is a shell
        *deciding* whether a hit is in style; `compHit` and `compTake` still
        answer that and nothing else does. What a shell may now do is **draw**
        a figure and hand an edited one back - which is not a second opinion
        about placement, it is the player having one.

        Held to it on the other side: nothing on the page reads these slots to
        judge a hit, and `rememberCompMarks` still works no number out that the
        engine did not work out first.
    */
    const auto json = compStyles();

    CHECK (contains (json, "\"slots\":[{"));
    CHECK (contains (json, "\"heldFor\":"));

    // The grid the ticks are counted on, so a stored style can tell that the
    // grid itself moved rather than trusting a hand-raised version number.
    CHECK (contains (json, "\"ticksPerBeat\":24"));

    /*  And the feels a style may be counted in. A shell offering that choice
        would otherwise hold its own list of four - the same drift the scale
        styles are kept out of the page for. Sixteenths matter most here: no
        style that ships uses them, so a list derived from the catalogue's own
        answers would quietly offer three. */
    CHECK (contains (json, "\"feels\":["));
    CHECK (contains (json, "\"sixteenths\""));
    CHECK (contains (json, "\"eighth-note triplets\""));
}

TEST ("a slot says what it means, not the nearest number to it")
{
    /*  The half with teeth. `"slots":[]` would pass the check above, and so
        would a writer that flattened every optional to a number - which is
        the one mistake that matters here, because both of this struct's
        optionals have an empty case that means something a number cannot say.

        Four to the bar is **one** slot with no beat at all, not four slots.
        And Basie's push is beat -1, counting back from the end of the bar,
        which is what keeps "the and of the last beat" the same idea in three
        as in four. A writer that resolved either one would be writing down a
        different style from the one it was given.
    */
    const auto json = compStyles();

    CHECK (contains (json, "\"beat\":\"\""));     // four to the bar: every beat
    CHECK (contains (json, "\"beat\":\"-1\""));   // counted back from the end
    CHECK (contains (json, "\"anticipates\":true"));

    // And the same two, in the flat form a shell hands back.
    CHECK (contains (json, "\"reference\":\"custom:beats|"));
    CHECK (contains (json, ";-1:"));
}

TEST ("a style described plays exactly what the same style named plays")
{
    /*  The load-bearing one. `reference` is written by the engine and read
        back by the engine, so if the two ever disagree - a field added to one
        side and not the other, an optional flattened on the way out - this is
        where it shows, for every style that ships rather than for one
        hand-written fixture.

        Byte for byte, because `compPlan` is seeded and reproducible: two runs
        of the same style over the same bars at the same seed are the same
        comp, and anything less than identical means a field did not survive.
    */
    const auto styles = compStyles();

    for (const auto& key : { "four", "basie", "charleston", "ballad" })
    {
        // The engine's own description of that style, out of its own answer.
        const auto reference = referenceFor (styles, key);

        CHECK (reference.rfind ("custom:", 0) == 0);

        const auto named = compPlan ("| Dm7 | G7 | Cmaj7 | A7 |", key, 0, 3, 9);
        const auto described = compPlan ("| Dm7 | G7 | Cmaj7 | A7 |", reference.c_str(), 0, 3, 9);

        // The style's own name is the one thing that cannot survive, because
        // a description deliberately carries no name to survive with.
        CHECK_EQ (hitsOf (described), hitsOf (named));
    }
}

TEST ("and a described style that differs plays differently")
{
    /*  The negative control, and without it the test above is satisfied by a
        reader that ignored the description and fell back to the catalogue -
        which is exactly the bug it is there to catch.
    */
    const auto onOne   = compPlan ("| Dm7 | G7 |", "custom:eighths|0|3|48|79|0|12|0:0:100:0:0", 0, 1, 9);
    const auto onThree = compPlan ("| Dm7 | G7 |", "custom:eighths|0|3|48|79|0|12|2:0:100:0:0", 0, 1, 9);

    CHECK (contains (onOne, "\"ok\":true"));
    CHECK (contains (onThree, "\"ok\":true"));

    // The same figure moved two beats over. If the description were being
    // ignored these would be the same comp - which is the bug this catches.
    CHECK (hitsOf (onOne) != hitsOf (onThree));
    CHECK (contains (onOne, "\"beat\":0"));
    CHECK (contains (onThree, "\"beat\":2"));
}

TEST ("a description that cannot be read is an error, not a shrug")
{
    /*  A broken message is not a renamed style. Falling back would comp four
        to the bar underneath someone who had just written their own figure -
        working-looking, wrong, and impossible to notice.
    */
    for (const auto& broken : { "custom:",                                     // nothing at all
                                "custom:quavers|0|3|48|79|20|24|0:0:90:0:0",   // a feel nobody writes
                                "custom:eighths|0|3|48|79|20|24|",             // a figure with no slots
                                "custom:eighths|0|3|48|79|20|24|0:900:90:0:0", // a tick off the grid
                                "custom:eighths|0|3|48|79|20|24|0:0:-5:0:0",   // a weight below nothing
                                "custom:eighths|0|3|79|48|20|24|0:0:90:0:0",   // register upside down
                                "custom:eighths|0|3|48|200|20|24|0:0:90:0:0",  // a note off the keyboard
                                "custom:eighths|0|3|48|79|20|24" })            // a field short
    {
        const auto json = compPlan ("| Dm7 |", broken, 0, 0, 1);

        CHECK (contains (json, "\"ok\":false"));

        // Named, so this cannot pass by falling back and looking successful.
        CHECK (! contains (json, "\"hits\""));
    }
}

TEST ("but an unknown style name still comps, which is the opposite rule")
{
    /*  These two are each other's control. A key is a name that may have been
        renamed since a shell last looked, and the promise there is comping in
        some style rather than silence; a description is a message, and the
        promise there is that a broken one is refused. A change that made both
        strict, or both forgiving, would break one of the two.
    */
    const auto json = compPlan ("| Dm7 |", "no such style", 0, 0, 1);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"hits\""));
}

TEST ("a described style grades a player too, not only the band")
{
    /*  Both directions, or the editor would let you write a figure the band
        plays and the reading still marks against something else.

        The and of two is the Charleston's second slot and is nowhere in a
        style whose only slot is the downbeat - so the same hit reads one way
        under each, which is the whole of what it means for a description to
        reach the evaluator.
    */
    const auto onlyOne = "custom:eighths|0|3|48|79|0|12|0:0:100:0:0";

    const auto inStyle = compHit ("| Dm7 | G7 |", "charleston", 0, 1, 12, "53,57,60,64", 0);
    const auto outside = compHit ("| Dm7 | G7 |", onlyOne, 0, 1, 12, "53,57,60,64", 0);

    CHECK (contains (inStyle, "\"placement\":\"figure\""));
    CHECK (contains (outside, "\"ok\":true"));
    CHECK (! contains (outside, "\"placement\":\"figure\""));
}

TEST ("a comped chord is read back over the wire")
{
    // The and of two, in the Charleston, voicing Dm7 rootless - F A C E.
    const auto json = compHit ("| Dm7 | G7 |", "charleston", 0, 1, 12, "53,57,60,64", 0);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"placement\":\"figure\""));
    CHECK (contains (json, "\"chord\":\"Dm7\""));
    CHECK (contains (json, "\"inRegister\":true"));
    CHECK (contains (json, "\"voicing\":{"));
    CHECK (contains (json, "\"findings\":["));
}

TEST ("a comped chord with no clock behind it says so rather than claiming the downbeat")
{
    /*  The same signal `soloPlayNote` uses, and the same reason: a made-up
        downbeat would be read as a real one. */
    const auto json = compHit ("| Dm7 |", "charleston", 0, -1, 0, "53,57,60,64", 0);

    CHECK (contains (json, "\"placement\":\"unplaced\""));
    CHECK (! contains (json, "\"beat\":"));

    // The notes still read - only the placing is silent.
    CHECK (contains (json, "\"chord\":\"Dm7\""));
    CHECK (contains (json, "\"inRegister\":true"));
}

TEST ("a comping take goes over as positions, never as times")
{
    const auto json = compTake ("| Dm7 | G7 |", "four", 0, 1,
                                "0:0:0:53,57,60,65;0:1:0:53,57,60,65;"
                                "0:2:0:53,57,60,65;0:3:0:53,57,60,65");

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"ticksPerBeat\":24"));
    CHECK (contains (json, "\"fit\":"));
    CHECK (contains (json, "\"placement\":"));
    CHECK (contains (json, "\"bars\":["));
    CHECK (contains (json, "\"observations\":["));
    CHECK (! contains (json, "\"seconds\""));
    CHECK (! contains (json, "\"when\""));
}

TEST ("a take with nothing comped in it reports no fit rather than nought per cent")
{
    const auto json = compTake ("| Dm7 | G7 |", "four", 0, 1, "");

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"fit\":null"));
    CHECK (contains (json, "\"voicingScore\":null"));
    CHECK (contains (json, "\"hits\":[]"));
}

TEST ("a list of comped chords that is not one is refused")
{
    CHECK (contains (compTake ("| Dm7 |", "four", 0, 0, "nonsense"), "\"ok\":false"));
    CHECK (contains (compTake ("not a chart", "four", 0, 0, ""), "\"ok\":false"));

    // A hit naming a bar and a position but no notes is still a hit somebody
    // struck - it is the text that has to be well formed, not the playing.
    CHECK (contains (compTake ("| Dm7 |", "four", 0, 0, "0:0:0:"), "\"ok\":true"));
}

TEST ("a note played with no clock says so rather than claiming the downbeat")
{
    soloStartTake();
    soloSetBar (0, "Dm7", "", "", 4);

    // The default is "nowhere", because there is no position that means no
    // position and a made-up downbeat would be read as a real one.
    CHECK (contains (soloPlayNote (62), "\"at\":\"\""));
    CHECK (contains (soloPlayNote (64), "\"onStrongBeat\":false"));

    soloEndTake();
}

TEST ("a note played on a clock carries where it fell")
{
    soloStartTake();
    soloSetBar (0, "Dm7", "", "", 4);

    CHECK (contains (soloPlayNote (62, 0, 0), "\"at\":\"1\""));
    CHECK (contains (soloPlayNote (64, 1, 12), "\"at\":\"2 and\""));

    // Beat three is strong in four...
    CHECK (contains (soloPlayNote (65, 2, 0), "\"onStrongBeat\":true"));

    soloEndTake();

    // ...and weak in three, which the bar is told when it is set.
    soloStartTake();
    soloSetBar (0, "Dm7", "", "", 3);
    CHECK (contains (soloPlayNote (65, 2, 0), "\"onStrongBeat\":false"));
    soloEndTake();
}

TEST ("a chord crosses the wire one note at a time, and reads as one gesture")
{
    /*  The shell says which notes were struck together; nothing waits for the
        chord to be finished. G7alt into Cmaj7, two voices stepping down a
        semitone each, which read as two notes that went nowhere before the
        engine knew what a chord was. */
    soloStartTake();
    soloSetBar (0, "G7", "", "", 4);

    soloPlayNote (53, 0, 0, 0);
    CHECK (contains (soloPlayNote (56, 0, 0, 1), "\"withPrevious\":true"));
    soloPlayNote (59, 0, 0, 1);
    soloPlayNote (63, 0, 0, 1);

    soloSetBar (1, "Cmaj7", "", "", 4);

    soloPlayNote (52, 0, 0, 0);
    soloPlayNote (55, 0, 0, 1);
    soloPlayNote (59, 0, 0, 1);
    const auto json = soloPlayNote (62, 0, 0, 1);

    /*  Both voices, each named with the note it reached rather than with
        whatever was struck last. Chromatic rather than passing: with only two
        voicings there is nothing before the G7alt for the line to have been
        stepping through from. */
    CHECK (contains (json, "\"name\":\"Ab3\",\"midi\":56,\"kind\":\"chromatic\",\"to\":\"G3\""));
    CHECK (contains (json, "\"name\":\"Eb4\",\"midi\":63,\"kind\":\"chromatic\",\"to\":\"D4\""));
    CHECK (contains (json, "\"stranded\":[]"));

    const auto take = soloEndTake();

    CHECK (contains (take, "\"outside\":0"));
    CHECK (contains (take, "chords in the line"));
}

TEST ("a note with no attack given starts one of its own")
{
    /*  The default on both sides of the wire, and the reading every take had
        before chords were a thing an engine could be told about. */
    soloStartTake();
    soloSetBar (0, "Dm7", "", "", 4);

    CHECK (contains (soloPlayNote (62), "\"withPrevious\":false"));
    CHECK (contains (soloPlayNote (64, 1, 0), "\"withPrevious\":false"));

    soloEndTake();
}

TEST ("a comp that varies still comes back in style over the wire")
{
    /*  The report, through the wire this time: one and the and of one, which
        used to come back off style in every catalogue entry. */
    const auto json = compTake ("| Dm7 | G7 |", "charleston", 0, 1,
                                "0:0:0:53,57,60,65;0:0:12:53,57,60,65");

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"placement\":100"));
    CHECK (contains (json, "\"offStyle\":0"));

    // And the two tiers are both reported, so a shell can say what the figure
    // contributed without the number having said it.
    CHECK (contains (json, "\"onTheFigure\":1"));
    CHECK (contains (json, "\"idiomatic\":1"));
}

//==============================================================================
// The guide tones of the chord that is coming, voiced for the hand that is
// playing now. A chord chart cannot show this, and it is most of what makes a
// progression work.

TEST ("the next chord's guide tones cross the wire voiced for the hand")
{
    // A rootless Dm7 in the left hand, asking where G7 is.
    const auto json = voicedGuideTones ("G7", "53,57,60,64");

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"chord\":\"G7\""));

    // The 7th of Dm7 falls a semitone to the 3rd of G7, and the F stays put -
    // and both are given as notes to play, not as degrees to work out.
    CHECK (contains (json, "{\"note\":59,\"label\":\"3\",\"from\":60,\"semitones\":-1}"));
    CHECK (contains (json, "{\"note\":53,\"label\":\"b7\",\"from\":53,\"semitones\":0}"));
}

TEST ("a hand playing nothing gets no guide tones over the wire")
{
    // Not an error: there is no chord to be wrong about, only no hand to
    // measure from. A shell shows nothing rather than a banner.
    const auto json = voicedGuideTones ("G7", "");

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"tones\":[]"));
}

TEST ("a chord that will not parse gives no guide tones")
{
    CHECK (contains (voicedGuideTones ("not a chord", "60"), "\"ok\":false"));
}

//  --- the practice record on the wire -------------------------------------

namespace
{
    /** One take's worth of the history grammar, with the fields nothing in a
        given test cares about left at zero.

        Written out longhand rather than built by a helper with eighteen
        arguments: the grammar *is* what these tests are about, and a builder
        that got a field's position wrong would agree with a reader that got it
        wrong the same way.
    */
    const std::string oneSoloTake =
        // day mode tune secs qual roots  ct st ap un out  leaps lr chords  fig idio push off
        "10:0:7:300:7:1157:40:20:4:0:6:3:2:0:0:0:0:0"
        "|0,10,5,1,0,2;1,12,6,2,0,1;2,18,9,1,0,3";
}

TEST ("an empty practice record reads as a record with nothing in it")
{
    const std::string json = practiceReading ("", 100);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"takes\":0"));
    CHECK (contains (json, "Nothing practised yet"));
    CHECK (contains (json, "\"observations\":[]"));
}

TEST ("a history the shell hands over is read back as words")
{
    const std::string json = practiceReading (oneSoloTake.c_str(), 12);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"takes\":1"));
    CHECK (contains (json, "\"bars\":3"));
    CHECK (contains (json, "\"minutes\":5"));
    CHECK (contains (json, "\"daysSinceLast\":2"));
    CHECK (contains (json, "\"soloTakes\":1"));
    CHECK (contains (json, "\"compTakes\":0"));

    // The three qualities in mask 7, and the three roots in mask 1157
    // (C, D, G, plus Bb) - named by the engine, never by the page.
    CHECK (contains (json, "\"qualitiesMet\":[\"major\",\"minor\",\"dominant\"]"));
    CHECK (contains (json, "\"half-diminished\""));
    CHECK (contains (json, "\"rootsMet\":[\"C\",\"D\",\"G\",\"Bb\"]"));
}

TEST ("no answer from the practice wire carries a score")
{
    const std::string json = practiceReading (oneSoloTake.c_str(), 12);

    // `lineStatsJson` carries one and this deliberately does not use it. A
    // score is a reading of a bar just played; the same counts summed over
    // weeks and drawn as a line is the grade it refuses to be, so the page is
    // given nothing to plot even if somebody later wants to.
    CHECK (! contains (json, "\"score\""));
    CHECK (contains (json, "\"percentOutside\""));
    CHECK (contains (json, "\"settled\""));
}

TEST ("a malformed history is an error, never an empty reading")
{
    // The asymmetry a described comping style already draws: an unknown style
    // key falls back, a broken description does not. A shell's bug reading back
    // as "you have not practised" is the one wrong answer here.
    for (const char* broken : { "not a take at all",
                                "10:0:7:300:7:1157:40:20:4:0:6:3:2:0:0:0:0|",     // 17 fields
                                "10:0:7:300:7:1157:40:20:4:0:6:3:2:0:0:0:0:0:9|",  // 19 fields
                                "10:0:7:300:7:1157:40:20:4:0:6:3:2:0:0:0:0:0",    // no bar half
                                "10:0:7:300:7:1157:40:20:4:0:6:3:2:0:0:0:0:0|0,10,5,1,0",
                                "10:2:7:300:7:1157:40:20:4:0:6:3:2:0:0:0:0:0|",   // mode 2
                                "-1:0:7:300:7:1157:40:20:4:0:6:3:2:0:0:0:0:0|" })
    {
        const std::string json = practiceReading (broken, 100);

        CHECK (contains (json, "\"ok\":false"));
        CHECK (contains (json, "could not be read"));
    }
}

TEST ("a take whose bars a shell did not keep is still a take")
{
    const std::string json =
        practiceReading ("10:0:7:300:7:1157:40:20:4:0:6:3:2:0:0:0:0:0|", 10);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"takes\":1"));
    CHECK (contains (json, "\"bars\":0"));

    // The take-wide counts are not derived from the bars, so they survive.
    CHECK (contains (json, "\"total\":70"));
}

TEST ("several takes cross on one string, separated by a tilde")
{
    const auto history = oneSoloTake + "~"
                       + "11:1:7:600:4:128:0:0:0:0:0:0:0:0:6:4:1:0|";

    const std::string json = practiceReading (history.c_str(), 11);

    CHECK (contains (json, "\"takes\":2"));
    CHECK (contains (json, "\"soloTakes\":1"));
    CHECK (contains (json, "\"compTakes\":1"));
    CHECK (contains (json, "\"daysPractised\":2"));
    CHECK (contains (json, "\"minutes\":15"));
}

TEST ("one tune is read across its own takes, and the chart says which bars exist")
{
    const auto history = std::string (
        "1:0:7:300:7:1157:12:6:0:0:2:0:0:0:0:0:0:0|0,4,2,0,0,1;1,4,2,0,0,0;2,4,2,0,0,1~"
        "2:0:7:300:7:1157:12:6:0:0:2:0:0:0:0:0:0:0|0,4,2,0,0,1;1,4,2,0,0,0;2,4,2,0,0,1~"
        "3:0:7:300:7:1157:12:6:0:0:2:0:0:0:0:0:0:0|0,4,2,0,0,1;1,4,2,0,0,0;2,4,2,0,0,1");

    const std::string json =
        tuneProgress ("| Dm7 | G7 | Cmaj7 | Am7b5 |", history.c_str(), 5);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"takes\":3"));
    CHECK (contains (json, "\"barsInChart\":4"));
    CHECK (contains (json, "\"daysSinceLast\":2"));

    // Every bar of the chart is drawn, reached or not - the unreached one is
    // the finding, so it cannot be left out of the list.
    CHECK (contains (json, "\"index\":3,\"chord\":\"Am7b5\",\"takes\":0"));
    CHECK (contains (json, "\"index\":0,\"chord\":\"Dm7\",\"takes\":3"));
    CHECK (contains (json, "Bar 4 has never been reached"));
    CHECK (! contains (json, "\"score\""));
}

TEST ("a tune progress call refuses a chart it cannot parse, before the history")
{
    const std::string json = tuneProgress ("| not a chord |", "", 5);

    CHECK (contains (json, "\"ok\":false"));
    CHECK (! contains (json, "could not be read"));   // the chart's error, not the history's
}

TEST ("a solo take says which harmony it was played over")
{
    soloStartTake();
    soloSetBar (0, "Dm7", "", "everything");
    soloPlayNote (62);
    soloSetBar (1, "G7", "", "everything");
    soloPlayNote (67);
    soloSetBar (2, "Am7b5", "", "everything");
    soloPlayNote (69);

    const std::string json = soloEndTake();

    // Masks, not names: a row stores these and the page never parses a symbol
    // to get them. minor | dominant | halfDiminished = 2 + 4 + 8.
    CHECK (contains (json, "\"qualities\":14"));

    // D, G, A = bits 2, 7 and 9 = 4 + 128 + 512.
    CHECK (contains (json, "\"roots\":644"));
}

TEST ("a comping take says the same, off the chart it was graded against")
{
    const std::string json = compTake ("| Dm7 | G7 | Cmaj7 | Cmaj7 |", "freddie", 0, 1,
                                       "0:1:0:62,65,69;1:1:0:65,69,72");

    CHECK (contains (json, "\"ok\":true"));

    // Bars 0 to 1 only - the range the take actually covered. Cmaj7 is on the
    // chart and was not played over, so major must not be in the mask.
    CHECK (contains (json, "\"qualities\":6"));       // minor | dominant
    CHECK (contains (json, "\"roots\":132"));         // D and G
}


//==============================================================================
//  Reading a page of positioned text, which had no test on this side at all.

TEST ("a page of positioned text comes back as a chart")
{
    const auto json = chartFromPage ("60\t100\tDm7\n"
                                     "180\t100\tG7\n"
                                     "300\t100\tCmaj7\n");

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "Dm7 | G7 | Cmaj7"));
}

TEST ("a row whose position is not a position is skipped, not sorted")
{
    /*  `std::stod` reads "nan" and "inf" as numbers, so a reader that hands
        over a broken coordinate used to get it all the way into the sort that
        puts the page in reading order - and NaN compares false against
        everything, so it is neither less than nor equal to anything else and
        the comparator stops being an ordering. That is undefined behaviour in
        `stable_sort`, not a wrong answer, which is why it is refused at the
        wire rather than handled downstream.

        The other three chords still have to arrive: one unreadable row is a
        row we skip, the same as a row with too few fields. */
    /*  The three good rows are spaced exactly as the test above, so this
        asserts the guard and nothing else: where the bars fall is decided by
        the gaps between x values, and a skipped row that moved one of them
        would have this test measuring the bar-splitting heuristic instead.
        (It did, on the first attempt - the expectation was wrong, not the
        code.) */
    const auto json = chartFromPage ("60\t100\tDm7\n"
                                     "nan\tnan\tBb7\n"
                                     "180\t100\tG7\n"
                                     "240\tinf\tAb7\n"
                                     "300\t100\tCmaj7\n");

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "| Dm7 | G7 | Cmaj7 |"));
    CHECK (! contains (json, "Bb7"));
    CHECK (! contains (json, "Ab7"));
}


//==============================================================================
//  Is any of this actually JSON?

TEST ("the JSON check can tell a good answer from a bad one")
{
    /*  A validator that always says yes is worth nothing, and the sweep below
        leans entirely on this one - so it is held to both directions first.
        Every bad case here is a way **string concatenation** goes wrong, which
        is how every answer in this file is built. */
    using jazz::testing::isWellFormedJson;

    CHECK (isWellFormedJson (R"({"ok":true})"));
    CHECK (isWellFormedJson (R"({"a":[1,-2,3.5,1e3],"b":null,"c":"x","d":{"e":false}})"));
    CHECK (isWellFormedJson (R"([])"));
    CHECK (isWellFormedJson (R"({"s":"a \" b \\ c \u00e9"})"));

    CHECK (! isWellFormedJson (""));
    CHECK (! isWellFormedJson (R"({"a":1,})"));              // a trailing comma
    CHECK (! isWellFormedJson (R"({"a":[1,2,]})"));          // and in an array
    CHECK (! isWellFormedJson (R"({"a":1)"));                // never closed
    CHECK (! isWellFormedJson (R"({"a":})"));                // no value
    CHECK (! isWellFormedJson (R"({a:1})"));                 // an unquoted key
    CHECK (! isWellFormedJson (R"({"a":nan})"));             // what stod lets through
    CHECK (! isWellFormedJson (R"({"a":inf})"));
    CHECK (! isWellFormedJson (R"({"a":01})"));
    CHECK (! isWellFormedJson (R"({"a":"it is "quoted""})")); // an unescaped quote
    CHECK (! isWellFormedJson ("{\"a\":\"one\nline\"}"));   // a raw newline in a string
    CHECK (! isWellFormedJson (R"({"a":1} trailing)"));      // anything after the value
}

TEST ("every answer the wire gives is JSON, on the happy path and the sad one")
{
    /*  The gap this closes: every other assertion in this file is `contains`
        on a fragment, so an answer could be malformed in a way no fragment
        notices - a stray comma, an unescaped quote out of an error message,
        a bare `nan` where a number goes - and the first anybody would know is
        `SyntaxError` in the page, naming neither the call nor the cause.

        Both paths, because they are built differently: the happy one
        concatenates fields and the sad one pastes a message somebody wrote,
        and a message is the thing most likely to carry a quote or a newline.
        Each call appears once here; what it *says* is asserted elsewhere. */
    using jazz::testing::isWellFormedJson;

    const auto good = [] (const char* name, const std::string& json)
    {
        if (! isWellFormedJson (json))
            CHECK_EQ (std::string (name) + ": " + json.substr (0, 200),
                      std::string (name) + ": well-formed JSON");

        CHECK (isWellFormedJson (json));
    };

    const auto tune = "| Dm7 | G7 | Cmaj7 | Cmaj7 |";
    const auto notes = "60,64,67";

    //  The catalogues, which take nothing and can only be right or empty.
    good ("reharmStyles", reharmStyles());
    good ("compStyles", compStyles());
    good ("lineStyles", lineStyles());
    good ("scaleStyles", scaleStyles());
    good ("grooves", grooves ("Medium Swing"));

    //  The chart.
    good ("parseChart", parseChart (tune));
    good ("parseChart/bad", parseChart ("| ||| not a chart |||"));
    good ("importIRealPro", importIRealPro ("irealb://nonsense"));
    good ("exportIRealPro", exportIRealPro (tune, "A Tune", "Nobody", "Medium Swing", 4, 4));
    good ("chartFromPage", chartFromPage ("60\t100\tDm7\n180\t100\tG7\n"));
    good ("chartFromPage/bad", chartFromPage ("nonsense with no tabs"));

    //  Harmony.
    good ("scalesForChord", scalesForChord ("Dm7", "bebop"));
    good ("scalesForChord/bad", scalesForChord ("not a chord", ""));
    good ("reharmonise", reharmonise (tune, 1, 1, 1, "bebop"));
    good ("reharmPlans", reharmPlans (tune));
    good ("recogniseSubstitution", recogniseSubstitution (tune, 1, notes, 1));
    good ("identifyChord", identifyChord (notes));
    good ("identifyChord/empty", identifyChord (""));

    //  Voicings.
    good ("analyseVoicing", analyseVoicing ("Dm7", notes, "", 1));
    good ("analyseVoicing/strict", analyseVoicing ("Dm7", "50,53,60,64", "", 0));
    good ("analyseVoicing/bad", analyseVoicing ("not a chord", notes, "", 0));
    good ("voicingShape", voicingShape ("Dm7", notes));
    good ("voicingFromShape", voicingFromShape ("Dm7", "0,3,7", 60));
    good ("idiomaticVoicings", idiomaticVoicings ("Dm7", 60, "", 0));
    good ("compingVoicing", compingVoicing ("Dm7", notes));
    good ("voicedGuideTones", voicedGuideTones ("G7", notes));

    //  The band, including a described style and a broken one.
    good ("compPlan", compPlan (tune, "swing", 0, 3, 7));
    good ("compPlan/unknown style", compPlan (tune, "no such style", 0, 3, 7));
    good ("compPlan/broken description", compPlan (tune, "feel=nonsense;slots=;;;", 0, 3, 7));
    good ("compHit", compHit (tune, "swing", 0, 1, 0, notes, 0));
    good ("compTake", compTake (tune, "swing", 0, 3, ""));
    good ("walkingBass", walkingBass (tune, 0, 3, 5));

    //  Solo practice, in the order a take happens.
    good ("improvisedLine", improvisedLine (tune, 0, 3, "", "bebop", 5));
    good ("soloStartTake", soloStartTake());
    good ("soloSetBar", soloSetBar (0, "Dm7", "", "bebop", 4));
    good ("soloPlayNote", soloPlayNote (62, 0, 0, 0));
    good ("soloEndTake", soloEndTake ("bebop"));

    //  The practice record, including a history whose grammar is refused.
    good ("practiceReading", practiceReading ("", 100));
    good ("practiceReading/bad", practiceReading ("this is not a history", 100));
    good ("tuneProgress", tuneProgress (tune, "", 100));
    good ("tuneProgress/bad", tuneProgress (tune, "nor is this", 100));

    //  Drills, including both ways a task can be unaskable.
    good ("drillSets", drillSets (16));
    good ("drillSets/no reach given", drillSets (0));
    good ("drillAttempt", drillAttempt ("Gm11", "rootless", "58,65,69", 0, 16, 53));
    good ("drillAttempt/bad chord", drillAttempt ("not a chord", "rootless", notes, 0, 0, 0));
    good ("drillAttempt/bad shape", drillAttempt ("Gm11", "no such shape", notes, 0, 0, 0));
    good ("drillAttempt/nothing played", drillAttempt ("Gm11", "rootless", "", 0, 0, 0));
    good ("drillHints", drillHints ("Fm11", "rootless", notes, 0, 16, 0, 4));
    good ("drillHints/bad chord", drillHints ("not a chord", "rootless", "", 0, 0, 0, 0));

    //  Transitions, including both ends refused and a style nobody has heard of.
    good ("drillTransitions", drillTransitions ("Gm7", "Cmaj7", "bebop"));
    good ("drillTransitions/no style", drillTransitions ("Gm7", "Cmaj7", ""));
    good ("drillTransitions/bad from", drillTransitions ("not a chord", "Cmaj7", "bebop"));
    good ("drillTransitions/bad to", drillTransitions ("Gm7", "not a chord", "bebop"));
    good ("drillTransitions/unknown style", drillTransitions ("Gm7", "Cmaj7", "klezmer"));
    good ("drillTransitions/nothing fits", drillTransitions ("Gm7", "Cdim7", "bebop"));

    //  Marking a pair, including an empty gap and a sequence that spells nothing.
    good ("drillTransitionAttempt", drillTransitionAttempt ("Dm7", "Cmaj7", "bebop", "55,59,62,65"));
    good ("drillTransitionAttempt/two chords",
          drillTransitionAttempt ("Dm7", "Cmaj7", "bebop", "53,56,60,63|55,59,62,65"));
    good ("drillTransitionAttempt/empty gap", drillTransitionAttempt ("Cmaj7", "Ebmaj7", "bebop", ""));
    good ("drillTransitionAttempt/nothing spelled",
          drillTransitionAttempt ("Dm7", "Cmaj7", "bebop", "61,63,66"));
    good ("drillTransitionAttempt/bad from",
          drillTransitionAttempt ("nope", "Cmaj7", "bebop", "55,59"));
    good ("drillTransitionAttempt/ragged pipes",
          drillTransitionAttempt ("Dm7", "Cmaj7", "bebop", "|55,59,62,65||"));

    //  Scales: named and chord-prompted, every direction, and both refusals.
    good ("drillScaleAttempt/named", drillScaleAttempt ("Dorian", 2, "", "ascending",
                                                        "modes", "62,64,65,67,69,71,72"));
    good ("drillScaleAttempt/nothing played",
          drillScaleAttempt ("Dorian", 2, "", "ascending", "modes", ""));
    good ("drillScaleAttempt/diverged",
          drillScaleAttempt ("Dorian", 2, "", "ascending", "modes", "62,64,65,68"));
    good ("drillScaleAttempt/descending",
          drillScaleAttempt ("Altered", 4, "", "descending", "melodicminor", "64,63,61"));
    good ("drillScaleAttempt/up and down",
          drillScaleAttempt ("Major Pentatonic", 0, "", "upanddown", "pentatonic",
                             "60,62,64,67,69,72,69,67,64,62"));
    good ("drillScaleAttempt/chord prompted",
          drillScaleAttempt ("", 0, "Dm7", "ascending", "everything", "62,64"));
    good ("drillScaleAttempt/sharp chord",
          drillScaleAttempt ("", 0, "F#m7b5", "ascending", "everything", ""));
    good ("drillScaleAttempt/unknown style widens",
          drillScaleAttempt ("", 0, "Dm7", "ascending", "klezmer", "62"));
    good ("drillScaleAttempt/unknown direction",
          drillScaleAttempt ("Dorian", 2, "", "sideways", "modes", "62"));
    good ("drillScaleAttempt/tonic out of range",
          drillScaleAttempt ("Dorian", 26, "", "ascending", "modes", "62"));
    good ("drillScaleAttempt/no scale", drillScaleAttempt ("Nonesuch", 0, "", "ascending", "", ""));
    good ("drillScaleAttempt/neither prompt", drillScaleAttempt ("", 0, "", "ascending", "", ""));
    good ("drillScaleAttempt/ragged csv",
          drillScaleAttempt ("Dorian", 2, "", "ascending", "modes", ",,62,,64,"));
}

TEST ("the drill menu carries scale sets, and one call both marks and answers")
{
    using namespace jazz::api;

    /*  The page feature-detects the whole feature on this key rather than on a
        call's name, which is what `CLAUDE.md` asks of a change the boot check
        cannot see - so the key being here is the feature being here.
    */
    const auto sets = drillSets (16);
    CHECK (sets.find ("\"scaleSets\":[{") != std::string::npos);
    CHECK (sets.find ("\"modes-of-major\"") != std::string::npos);

    //  And a progression says how long it is, so a shell can say "2 of 3".
    CHECK (sets.find ("\"progression\":3") != std::string::npos);

    /*  **The same call answers both questions.** Handed nothing it names the
        tonic to start on, which is what *show me one* reads; handed the whole
        scale it marks it complete. One export, so the scale the app shows
        cannot differ from the one it marks against.
    */
    const auto answer = drillScaleAttempt ("Dorian", 2, "", "ascending", "modes", "");
    CHECK (answer.find ("\"expectedNames\":[\"D\"]") != std::string::npos);
    CHECK (answer.find ("\"complete\":false") != std::string::npos);
    CHECK (answer.find ("\"cycle\":[2,4,5,7,9,11,0]") != std::string::npos);

    const auto marked = drillScaleAttempt ("Dorian", 2, "", "ascending", "modes",
                                           "62,64,65,67,69,71,72");
    CHECK (marked.find ("\"complete\":true") != std::string::npos);
    CHECK (marked.find ("\"played\":true") != std::string::npos);
    CHECK (marked.find ("\"clean\":true") != std::string::npos);
    CHECK (marked.find ("\"named\":true") != std::string::npos);
    CHECK (marked.find ("\"slips\":[]") != std::string::npos);

    /*  C major's notes from C are not D Dorian, which is the whole design on
        the wire: same seven pitch classes, different answer. Six of seven and
        one slip rather than a dead run, since a wrong note no longer stops one -
        and **`played` is false**, which is the key a tick reads.
    */
    const auto wrongMode = drillScaleAttempt ("Dorian", 2, "", "ascending", "modes",
                                              "60,62,64,65,67,69,71");
    CHECK (wrongMode.find ("\"complete\":false") != std::string::npos);
    CHECK (wrongMode.find ("\"played\":false") != std::string::npos);
    CHECK (wrongMode.find ("\"clean\":false") != std::string::npos);
    CHECK (wrongMode.find ("\"degreesPlayed\":6") != std::string::npos);
    CHECK (wrongMode.find ("\"at\":0") != std::string::npos);

    //  The C is in D Dorian, just not first - a different sentence from a note
    //  the scale does not contain, and the wire carries which it was.
    CHECK (wrongMode.find ("\"inTheScale\":true") != std::string::npos);

    /*  Finishing a slipped run reaches the end and still does not pass, which
        is the pair of keys that lets a shell say so without implying a tick.
    */
    const auto finished = drillScaleAttempt ("Dorian", 2, "", "ascending", "modes",
                                             "60,62,64,65,67,69,71,72");
    CHECK (finished.find ("\"complete\":true") != std::string::npos);
    CHECK (finished.find ("\"played\":false") != std::string::npos);

    //  And a note outside the scale says so.
    const auto outside = drillScaleAttempt ("Dorian", 2, "", "ascending", "modes",
                                            "62,64,65,68");
    CHECK (outside.find ("\"inTheScale\":false") != std::string::npos);
    CHECK (outside.find ("\"expectedName\":\"G\"") != std::string::npos);
}

/*  **A note is spelled by the scale it is read against, not by an accidental
    picked for the whole reply.** Both halves of the bug this fixes are here: a
    chromatic note named against the degree it displaced, and a scale whose
    title and notes used to disagree on one line.
*/
TEST ("the drill spells a note the way the scale it is read against spells it")
{
    using namespace jazz::api;

    /*  The raised 4th of C Ionian. `F#` because the F was what the cycle
        wanted - a bare pitch class spelled flat would call it `Gb`, which is
        what prompted this. */
    const auto raised = drillScaleAttempt ("Ionian", 0, "", "ascending", "modes",
                                           "60,62,64,66");

    CHECK (raised.find ("\"playedName\":\"F#\"") != std::string::npos);
    CHECK (raised.find ("\"expectedName\":\"F\"") != std::string::npos);
    CHECK (raised.find ("\"inTheScale\":false") != std::string::npos);

    /*  The same pitch class, named against a different degree. Played where a
        G was wanted it is the flattened 5th, not the raised 4th - which is why
        the rule is relative rather than a blanket choice of accidental. */
    const auto lowered = drillScaleAttempt ("Ionian", 0, "", "ascending", "modes",
                                            "60,62,64,65,66");

    CHECK (lowered.find ("\"playedName\":\"Gb\"") != std::string::npos);
    CHECK (lowered.find ("\"expectedName\":\"G\"") != std::string::npos);

    /*  A chord-prompted task takes its spelling from the chord's own
        `accidental()`, so an F#m7b5 is answered in sharps - title **and**
        notes. The blues scale is the case that showed the split, because it
        does not fit seven letters and so falls back to a plain name. */
    const auto sharp = drillScaleAttempt ("", 0, "F#m7b5", "ascending", "everything", "");

    CHECK (sharp.find ("\"F# Locrian natural 2\"") != std::string::npos);
    CHECK (sharp.find ("\"F# Blues Scale\"") != std::string::npos);
    CHECK (sharp.find ("[\"F#\",\"A\",\"B\",\"C\",\"C#\",\"E\"]") != std::string::npos);

    //  And nothing in that reply is spelled the other way round any more.
    CHECK (sharp.find ("\"Gb") == std::string::npos);

    /*  The names come with the pitch class each belongs to, so a shell can
        spell a run the same way without guessing the order. */
    CHECK (sharp.find ("\"notePitches\":[") != std::string::npos);

    //  A seven-note scale still derives its own letters: F# Locrian natural 2
    //  calls its 6th G#, where a bare pitch class would say Ab.
    CHECK (sharp.find ("\"G#\"") != std::string::npos);
    CHECK (sharp.find ("\"Ab\"") == std::string::npos);
}

TEST ("a spotted substitution carries the other chord the notes spell")
{
    using namespace jazz::api;

    /*  The wire half of the tie. Eb G Bb Db over a C7 bar heading for Fmaj7 is
        the backdoor dominant and the leading-tone diminished at once, and the
        page has to be able to say both.
    */
    const auto tied = recogniseSubstitution ("| C7 | Fmaj7 |", 0, "51,55,58,61", 1);

    CHECK (contains (tied, "\"found\":true"));
    CHECK (contains (tied, "\"named\":false"));
    CHECK (contains (tied, "\"alsoSpells\":[{"));

    //  Both readings appear, whichever of them leads.
    CHECK (contains (tied, "Eb7") && contains (tied, "Edim7"));

    /*  **The flat fields are still there**, which is what makes this
        backwards compatible: an older page reads `chord` and `name` and never
        notices the rest. */
    CHECK (contains (tied, "\"chord\":"));
    CHECK (contains (tied, "\"name\":"));
    CHECK (contains (tied, "\"progression\":"));

    //  And the ordinary case still says it named one thing, with an empty list
    //  rather than a missing key.
    const auto plain = recogniseSubstitution ("| Dm7 | G7 |", 0, "50,57,60,64", 1);

    if (contains (plain, "\"found\":true"))
    {
        CHECK (contains (plain, "\"named\":true"));
        CHECK (contains (plain, "\"alsoSpells\":[]"));
    }
}

TEST ("a marked transition names every survivor and never invents a score")
{
    using namespace jazz::api;

    //  A whole G7 into Cmaj7: the V, with a root under it, so it is named.
    const auto theV = drillTransitionAttempt ("Dm7", "Cmaj7", "bebop", "55,59,62,65");

    CHECK (contains (theV, "\"recognised\":true"));
    CHECK (contains (theV, "\"Secondary dominant\""));
    CHECK (contains (theV, "\"dominantArrived\":true"));

    /*  **No number anywhere.** A style key is a filter on a vocabulary, not a
        standard the player chose, so there is nothing here to score - the rule
        `CLAUDE.md` states and `saysTheChord` already follows. The wire is
        checked rather than the struct, because the wire is what a shell could
        render as a mark. */
    CHECK (! contains (theV, "\"score\""));
    CHECK (! contains (theV, "\"fit\""));

    //  The rootless shell: both devices survive, so nothing is named, and the
    //  function is what the page may say instead.
    const auto shell = drillTransitionAttempt ("Dm7", "Cmaj7", "bebop", "53,59");

    CHECK (contains (shell, "\"recognised\":true"));
    CHECK (contains (shell, "\"named\":false"));
    CHECK (contains (shell, "\"Secondary dominant\""));
    CHECK (contains (shell, "\"Chromatic approach dominant\""));
    CHECK (contains (shell, "\"dominantArrived\":true"));

    //  An empty gap is a real answer, not an error: going straight there is a
    //  device, and on this pair it is the right one.
    const auto straight = drillTransitionAttempt ("Cmaj7", "Ebmaj7", "bebop", "");

    CHECK (contains (straight, "\"ok\":true"));
    CHECK (contains (straight, "\"chordsPlayed\":0"));
    CHECK (contains (straight, "\"Go straight there\""));

    //  And a near miss appears only when nothing matched.
    const auto missed = drillTransitionAttempt ("Dm7", "Cmaj7", "bebop", "55,58,62,65");

    CHECK (contains (missed, "\"recognised\":false"));
    CHECK (! contains (missed, "\"nearMiss\":\"\""));
    CHECK (contains (theV, "\"nearMiss\":\"\""));
}

TEST ("transitions cross the wire with their inserts, and an unknown style widens")
{
    using namespace jazz::api;

    const auto bebop = drillTransitions ("Gm7", "Cmaj7", "bebop");

    CHECK (contains (bebop, "\"ok\":true"));
    CHECK (contains (bebop, "\"from\":\"Gm7\""));
    CHECK (contains (bebop, "\"to\":\"Cmaj7\""));
    CHECK (contains (bebop, "\"Backdoor ii-V\""));

    //  The inserts are an array *and* a written line, because the dock shows
    //  the whole move on one line and joining it is not a shell's decision.
    CHECK (contains (bebop, "\"inserts\":[\"Fm7\",\"Bb7\"]"));
    CHECK (contains (bebop, "\"insertText\":\"Fm7 Bb7\""));
    CHECK (contains (bebop, "\"count\":2"));

    //  An unknown key widens rather than empties - the reharmoniser's own rule
    //  for a style it has never heard of, and the thing that keeps a newer page
    //  working against an older engine.
    const auto unknown = drillTransitions ("Gm7", "Cmaj7", "klezmer");
    const auto everything = drillTransitions ("Gm7", "Cmaj7", "all");

    CHECK (unknown == everything);

    //  And the plainest device survives the bebop filter, because `common`
    //  means "offer it whatever was asked for". A bebop set without G7 in it
    //  would be missing the first thing to teach.
    CHECK (contains (bebop, "\"Secondary dominant\""));

    /*  And "common" is not one of those keys, which is the subtlety worth
        pinning rather than discovering twice. `ReharmStyle::common` means
        *belongs to no particular vocabulary, offer it whatever was asked for* -
        it is a tag on a rule, so `reharmStyles()` has no row for it and
        `styleFrom` answers it with nothing. On the wire it therefore widens
        exactly like an unknown key. The narrowing that `common` *does* do is
        reachable only from the enum, and `TransitionTests` covers it there. */
    CHECK (drillTransitions ("Gm7", "Cmaj7", "common") == everything);

    //  A target nothing can be offered into is an empty list, not an error.
    const auto none = drillTransitions ("Gm7", "Cdim7", "bebop");

    CHECK (contains (none, "\"ok\":true"));
    CHECK (contains (none, "\"transitions\":[]"));

    //  And a chord symbol that will not parse is refused at either end.
    CHECK (contains (drillTransitions ("nope", "Cmaj7", ""), "\"error\""));
    CHECK (contains (drillTransitions ("Gm7", "nope", ""), "\"error\""));
}

TEST ("a bar's chords cross the wire as flat text, and a bare symbol still works")
{
    /*  `C6:0|A7:2` is the grammar; `Dm7` is one chord from beat 0 and is what
        this argument has always been, so a shell that knows nothing about the
        delimiters is unaffected. Flat text rather than JSON for the reason
        every input here is: the engine has no JSON reader. */
    soloStartTake();

    const auto one = soloSetBar (0, "Dm7", "", "");
    CHECK (contains (one, "\"chords\":1"));

    const auto two = soloSetBar (0, "C6:0|A7:2", "", "", 4);
    CHECK (contains (two, "\"ok\":true"));
    CHECK (contains (two, "\"chords\":2"));

    /*  Named by the first chord, because that is what the chart draws and what
        the player clicked. The per-note truth rides on the notes. */
    CHECK (contains (two, "\"chord\":\"C6\""));

    soloEndTake();
}

TEST ("a note over a bar's second chord is read against that chord")
{
    /*  End to end over the wire: C# is the 3 of A7 and outside C6, played on
        beat three of a bar carrying both. */
    soloStartTake();
    soloSetBar (0, "C6:0|A7:2", "", "", 4);

    const auto json = soloPlayNote (73, 2, 0);

    CHECK (contains (json, "\"chord\":\"A7\""));
    CHECK (contains (json, "\"colour\":\"chordTone\""));
    CHECK (contains (json, "\"degree\":\"3\""));

    soloEndTake();
}

TEST ("a garbled bar is refused rather than read as one chord")
{
    /*  The asymmetry every reader on this wire draws, and it matters more here
        than most: a bar the shell garbled must not come back as a bar with one
        chord on it, because that is exactly the bug this grammar exists to fix
        and it would be silent. */
    soloStartTake();

    CHECK (contains (soloSetBar (0, "C6:0|notachord:2", "", ""), "\"ok\":false"));
    CHECK (contains (soloSetBar (0, "C6:0|A7:notabeat", "", ""), "\"ok\":false"));
    CHECK (contains (soloSetBar (0, "", "", ""), "\"ok\":false"));

    soloEndTake();
}

//==============================================================================
TEST ("a drill set comes back with the shape key its attempt takes back")
{
    const auto json = drillSets (16);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"reach\":16"));
    CHECK (contains (json, "\"key\":\"rootless-11ths\""));
    CHECK (contains (json, "\"chord\":\"Gm11\""));

    /*  The round trip that keeps a page from holding its own table of shape
        names: the key a set sends is the key an attempt is made with, and a
        page that had to translate between them would be a second copy of the
        engine's vocabulary. */
    CHECK (contains (json, "\"shape\":\"rootless\""));
    CHECK (contains (json, "\"shapeName\":\"rootless left-hand voicing\""));

    //  And the human-readable half, so a menu needs nothing else.
    CHECK (contains (json, "\"name\":\"Minor 11ths\""));
    CHECK (contains (json, "\"outOfReach\":0"));
}

TEST ("a smaller hand is given fewer tasks, and told so")
{
    /*  The reach arriving over the wire rather than being assumed, and the
        arithmetic said out loud: a set that comes back short says how many of
        its tasks need a bigger hand, so a page can explain itself instead of
        quietly showing less. Measured in `DrillTests.cpp` - the rootless
        ii-V-I needs seven semitones and has twelve tasks. */
    const auto tight = drillSets (7);
    const auto tighter = drillSets (5);

    CHECK (contains (tight, "\"outOfReach\":0"));
    CHECK (contains (tighter, "\"outOfReach\":12"));

    //  The set is still there, empty, because a menu wants to say why.
    CHECK (contains (tighter, "\"key\":\"rootless-ii-v-i\""));
    CHECK (contains (tighter, "\"tasks\":[]"));

    //  A reach nobody typed means the hand the engine assumes.
    CHECK (contains (drillSets (0), "\"reach\":14"));

    /*  And a reach nobody could have is clamped rather than refused: a
        preference with no wrong answer, unlike a tick off the wire. The floor
        is below any real hand on purpose, so that the answer above - a set
        that is out of reach - stays reachable. */
    CHECK (contains (drillSets (1), "\"reach\":5"));
    CHECK (contains (drillSets (99), "\"reach\":24"));
}

TEST ("an attempt says what was played before it says what was wanted")
{
    /*  Bb3 F4 A4 over Gm11 is 3-7-9: the chord, in the shape asked for. The
        reply carries the player's own answer first, which is what somebody
        looking over their shoulder would say. */
    const auto met = drillAttempt ("Gm11", "rootless", "58,65,69", 0, 16, 53);

    CHECK (contains (met, "\"met\":true"));
    CHECK (contains (met, "\"spellsTheChord\":true"));
    CHECK (contains (met, "\"isTheShape\":true"));
    CHECK (contains (met, "\"asked\":\"Gm11\""));

    /*  A Gm7 on a Gm11 drill sounds none of the tensions the symbol names, so
        it fails and is told which note would settle it. Strict is the point. */
    const auto thin = drillAttempt ("Gm11", "rootless", "58,65", 0, 16, 53);

    CHECK (contains (thin, "\"met\":false"));
    CHECK (contains (thin, "\"missing\":["));

    //  No shape, no drill - the one input here that is refused rather than
    //  defaulted, because "play a Gm11" has no honest answer on its own.
    CHECK (contains (drillAttempt ("Gm11", "any", "58,65,69", 0, 0, 0), "\"ok\":false"));
    CHECK (contains (drillAttempt ("Gm11", "", "58,65,69", 0, 0, 0), "\"ok\":false"));

    //  Nothing played is the question rather than a failure.
    const auto nothing = drillAttempt ("Gm11", "rootless", "", 0, 0, 0);

    CHECK (contains (nothing, "\"ok\":true"));
    CHECK (contains (nothing, "\"met\":false"));
    CHECK (contains (nothing, "Play Gm11"));
}

TEST ("the looseness setting crosses the wire in one direction only")
{
    //  A 13th over a Gm7 is not in the symbol, so a strict drill sees it.
    const auto strict = drillAttempt ("Gm7", "rootless", "58,65,69,74", 0, 16, 53);
    const auto loose = drillAttempt ("Gm7", "rootless", "58,65,69,74", 1, 16, 53);

    CHECK (contains (strict, "\"extra\":["));
    CHECK (contains (strict, "\"spellsTheChord\":false"));
    CHECK (contains (loose, "\"spellsTheChord\":true"));

    //  And it never lets a chord with less in it pass, in either setting.
    CHECK (contains (drillAttempt ("Gm11", "rootless", "58,65", 1, 16, 53), "\"met\":false"));
}

TEST ("a hint is a voicing that would pass the drill it was asked for")
{
    const auto json = drillHints ("Fm11", "rootless", "", 0, 16, 0, 4);

    CHECK (contains (json, "\"ok\":true"));
    CHECK (contains (json, "\"asked\":\"Fm11\""));
    CHECK (contains (json, "\"notes\":["));
    CHECK (contains (json, "\"describe\":"));

    /*  Not the whitelist's answer. No slot pattern in `idiomaticVoicings` has
        a place for an 11th, so its Fm11s have none in them; the search's do.
        Ab is the 3rd, Eb the 7th, Bb the 11th - checked by describing, which
        is how the page shows them. */
    CHECK (contains (json, "Bb"));

    /*  An empty answer is honest rather than an error, and it is reachable for
        a reason about shape rather than about reach: a shell is the root, the
        3rd and the 7th and has nowhere to put the tension a Gm11 names, so no
        voicing of that chord is ever that shape. `canBePlayed` says the same,
        which is why the menu would never offer this task in the first place. */
    const auto none = drillHints ("Gm11", "shell", "", 0, 16, 0, 4);

    CHECK (contains (none, "\"ok\":true"));
    CHECK (contains (none, "\"voicings\":[]"));
}

TEST ("every shape key a set sends is one an attempt takes back")
{
    /*  The round trip `Wire.h` promises, pinned through the public wire rather
        than by reaching into it: a page holds no table of shape names, so
        every key `drillSets()` writes has to be one `drillAttempt` reads. A
        shape spelled one way on the way out and another on the way back would
        fail as "Not a voicing shape" on a task the menu itself offered.
    */
    const auto sets = drillSets (16);
    const std::string marker = "\"shape\":\"";

    auto checked = 0;

    for (auto at = sets.find (marker); at != std::string::npos; at = sets.find (marker, at + 1))
    {
        const auto from = at + marker.size();
        const auto key = sets.substr (from, sets.find ('"', from) - from);

        ++checked;
        CHECK (contains (drillAttempt ("Gm11", key.c_str(), "58,65,69", 0, 16, 53), "\"ok\":true"));
    }

    CHECK (checked > 0);

    /*  And the other half of that pair: the five keys chord practice's own
        picker sends, which is a shorter list than the round trip covers -
        `spread` is in the mapping because a task could carry it, not because
        anything offers it on a menu. */
    for (const auto* key : { "shell", "root", "rootless", "twohanded", "solo" })
        CHECK (contains (drillAttempt ("Gm11", key, "58,65,69", 0, 16, 53), "\"ok\":true"));
}

TEST ("the chord-practice reading crosses the wire strict or loose")
{
    /*  Dm7 with the 9th on top, read both ways. The page sends 0 by default,
        because somebody practising the chord in front of them wants to be told
        when they played a different one; a chart's C7 very often means a C13,
        and that is the other reading rather than the only one. */
    const auto loose = analyseVoicing ("Dm7", "50,53,60,64", "", 1);
    const auto strict = analyseVoicing ("Dm7", "50,53,60,64", "", 0);

    CHECK (contains (loose, "\"matches\":true"));
    CHECK (contains (loose, "good colour"));

    CHECK (contains (strict, "\"matches\":false"));
    CHECK (contains (strict, "does not name"));

    //  And the strict reading does not offer what it would reject.
    const auto suggested = analyseVoicing ("Dm7", "60", "rootless", 0);
    CHECK (contains (suggested, "\"ok\":true"));
}

TEST ("a hint with somebody behind it says whose it is")
{
    /*  The catalogue reaching a player. A Gm11 has the rootless A form written
        for it, so the first hint is a named one and carries its credit - which
        is what the app could not do before: offer something good and be unable
        to say what it was.

        The keys are **absent** rather than empty on a searched voicing, which
        is what lets a page feature-detect the credit on the data. This call
        gained no new name when they arrived, so the boot check cannot see the
        change and an older engine simply sends none of them.
    */
    const auto named = drillHints ("Gm11", "rootless", "", 0, 16, 0, 4);

    CHECK (contains (named, "\"name\":"));
    CHECK (contains (named, "\"attribution\":"));
    CHECK (contains (named, "Rootless A form"));

    /*  And a chord with nothing written for it is answered by the search
        alone, with no empty credit keys to draw. A half-diminished chord has
        no entry in the catalogue yet. */
    const auto searched = drillHints ("Cm7b5", "rootless", "", 0, 16, 0, 4);

    CHECK (contains (searched, "\"ok\":true"));
    CHECK (! contains (searched, "\"attribution\":"));
}

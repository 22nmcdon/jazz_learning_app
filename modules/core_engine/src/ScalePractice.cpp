#include "jazz/core/ScalePractice.h"

#include "jazz/core/ScaleSuggester.h"

#include <algorithm>

namespace jazz::core
{

namespace
{
    /*  The expected run as one period of the cycle, which is the whole of the
        reading's arithmetic. Everything else in this file is bookkeeping. The
        header says why it is public and why it is a period.
    */
    std::vector<PitchClass> periodOf (const Scale& scale, ScaleDirection direction)
    {
        const auto ascending = scale.pitchClasses();

        if (ascending.empty())
            return {};

        const auto size = ascending.size();

        if (direction == ScaleDirection::ascending)
            return ascending;

        std::vector<PitchClass> period;
        period.reserve (direction == ScaleDirection::upAndDown ? size * 2 : size);

        if (direction == ScaleDirection::descending)
        {
            period.push_back (ascending.front());

            for (auto i = size; i-- > 1;)
                period.push_back (ascending[i]);

            return period;
        }

        //  Up, the octave, and back down - stopping before the tonic, which is
        //  where the next period starts.
        period = ascending;
        period.push_back (ascending.front());

        for (auto i = size; i-- > 1;)
            period.push_back (ascending[i]);

        return period;
    }

    /*  The run with immediate repeats dropped and octaves discarded. Both are
        decisions the header states: a stutter is not a wrong note, and the
        comparison is on pitch classes.
    */
    std::vector<PitchClass> runOf (const std::vector<int>& playedMidiNotes)
    {
        std::vector<PitchClass> run;
        run.reserve (playedMidiNotes.size());

        for (const auto note : playedMidiNotes)
        {
            const auto pitchClass = toPitchClass (note);

            if (run.empty() || run.back() != pitchClass)
                run.push_back (pitchClass);
        }

        return run;
    }

    void addDistinct (std::vector<PitchClass>& into, PitchClass pitchClass)
    {
        if (std::find (into.begin(), into.end(), pitchClass) == into.end())
            into.push_back (pitchClass);
    }
}

std::string scaleDirectionName (ScaleDirection direction)
{
    switch (direction)
    {
        case ScaleDirection::ascending:  return "ascending";
        case ScaleDirection::descending: return "descending";
        case ScaleDirection::upAndDown:  return "up and down";
    }

    return "ascending";
}

std::string scaleDirectionKey (ScaleDirection direction)
{
    switch (direction)
    {
        case ScaleDirection::ascending:  return "ascending";
        case ScaleDirection::descending: return "descending";
        case ScaleDirection::upAndDown:  return "upanddown";
    }

    return "ascending";
}

ScaleDirection scaleDirectionFrom (std::string_view key)
{
    if (key == "descending")
        return ScaleDirection::descending;

    if (key == "upanddown")
        return ScaleDirection::upAndDown;

    return ScaleDirection::ascending;
}

std::string ScaleTask::prompt() const
{
    if (scale.has_value())
        return scale->name();

    if (chord.has_value())
        return chord->toString();

    return {};
}

std::vector<PitchClass> expectedCycle (const Scale& scale, ScaleDirection direction)
{
    return periodOf (scale, direction);
}

int notesInOnePass (const Scale& scale, ScaleDirection direction)
{
    return static_cast<int> (periodOf (scale, direction).size());
}

std::vector<Scale> acceptableScalesFor (const ScaleTask& task, const ScaleStyle* style)
{
    if (task.scale.has_value())
        return { *task.scale };

    if (! task.chord.has_value())
        return {};

    /*  Non-rooted pentatonics off, which is the one place this differs from the
        bar dialog's reading of the same chord - see the header. `with` rather
        than a braced initialiser for the reason `ScaleSuggester::with` exists.
    */
    auto options = ScaleSuggester::with (false, 12);

    if (style != nullptr)
        options.families = style->families;

    std::vector<Scale> scales;

    for (const auto& suggestion : ScaleSuggester (options).suggestionsFor (*task.chord))
        scales.push_back (suggestion.scale);

    return scales;
}

ScaleReading readScaleAttempt (const std::vector<Scale>& acceptable,
                               const std::vector<int>& playedMidiNotes,
                               ScaleDirection asked)
{
    ScaleReading reading;

    const auto run = runOf (playedMidiNotes);

    /*  One walk per candidate: how far along its cycle the run got, and every
        note that was not what the cycle wanted there.

        **A slip does not advance the position.** That one line is the whole of
        "keep going": the cycle holds where it was, so the next right note
        carries on from there rather than from wherever the wrong note happened
        to land. It is also what makes a wrong-mode run read sharply instead of
        vaguely - C major's notes against a C Ionian task advance every step,
        and against a D Dorian task they do not, so the slip count separates
        them where a set comparison could not.
    */
    struct Walk
    {
        Scale scale;
        std::size_t position {};
        std::size_t passLength {};
        std::vector<ScaleSlip> slips;
    };

    std::vector<Walk> walks;

    for (const auto& scale : acceptable)
    {
        const auto period = periodOf (scale, asked);

        /*  A candidate with no period - a definition with no intervals, which
            the catalogue does not hold but a caller could construct - is
            dropped rather than divided by. */
        if (period.empty())
            continue;

        Walk walk { scale, 0, period.size(), {} };

        for (std::size_t i = 0; i < run.size(); ++i)
        {
            const auto wanted = period[walk.position % period.size()];

            if (run[i] == wanted)
            {
                ++walk.position;
                continue;
            }

            walk.slips.push_back ({ static_cast<int> (i), run[i], wanted,
                                    scale.contains (run[i]) });
        }

        walks.push_back (std::move (walk));
    }

    if (walks.empty())
        return reading;

    /*  The candidates tied for the fewest slips, which is an elimination
        wherever any of them is still clean: a clean candidate beats every
        slipped one, so the survivors are exactly what a reader that dropped a
        candidate on its first wrong note would have kept. Slip tolerance only
        widens this once everything has slipped, which is the case that used to
        have no answer at all.
    */
    auto fewest = walks.front().slips.size();

    for (const auto& walk : walks)
        fewest = std::min (fewest, walk.slips.size());

    for (const auto& walk : walks)
    {
        if (walk.slips.size() != fewest)
            continue;

        if (reading.couldBe.empty())
            reading.slips = walk.slips;   // the first survivor's, as documented

        reading.couldBe.push_back (walk.scale);
        reading.degreesPlayed = std::max (reading.degreesPlayed,
                                          static_cast<int> (walk.position));

        if (walk.position >= walk.passLength)
            reading.complete = true;

        const auto period = periodOf (walk.scale, asked);
        addDistinct (reading.expectedNext, period[walk.position % period.size()]);
    }

    return reading;
}


namespace
{
    ScaleTask namedScale (const std::string& definitionName, PitchClass tonic,
                          ScaleDirection direction = ScaleDirection::ascending)
    {
        ScaleTask task;
        task.direction = direction;

        /*  The catalogue is written in this file, so a name that is not in
            `scaleCatalogue()` is a typo here rather than anything a caller did.
            It comes out as a task with no scale, which the "every task has a
            prompt" test catches.
        */
        if (const auto* definition = findScaleDefinition (definitionName))
            task.scale = Scale { definition, toPitchClass (tonic) };

        return task;
    }

    ScaleTask overChord (const std::string& symbol,
                         ScaleDirection direction = ScaleDirection::ascending)
    {
        ScaleTask task;
        task.direction = direction;
        task.chord = ChordSymbol::parse (symbol);

        return task;
    }

    /*  The modes of one parent, each from its own tonic - which is the drill,
        and the reason this file's reading is ordered rather than a set test.
        Built from `modesOf` rather than listed, so a mode is spelled by the one
        function that knows what a mode is.

        **The parent is pushed first because `modesOf` leaves it out.** Measured:
        `modesOf (C Ionian)` returns six scales, D Dorian through B Locrian, and
        not C Ionian - which is right for a "related scales" list, where the
        scale you are already looking at is not a relation of itself, and wrong
        for a drill, where the major scale is the first mode anybody practises.
        Pushed rather than assumed absent, so this still holds if that function
        ever starts including it.
    */
    void addModesOf (ScaleSet& set, const std::string& parentName, PitchClass parentTonic)
    {
        const auto* definition = findScaleDefinition (parentName);

        if (definition == nullptr)
            return;

        const Scale parent { definition, toPitchClass (parentTonic) };

        auto add = [&set] (const Scale& scale)
        {
            for (const auto& existing : set.scales)
                if (existing.scale.has_value()
                    && existing.scale->definition == scale.definition
                    && existing.scale->tonic == scale.tonic)
                    return;

            ScaleTask task;
            task.scale = scale;
            set.scales.push_back (task);
        };

        add (parent);

        for (const auto& mode : modesOf (parent))
            add (mode);
    }
}

const std::vector<ScaleSet>& scaleSets()
{
    static const std::vector<ScaleSet> catalogue = []
    {
        std::vector<ScaleSet> built;

        {
            /*  The classic mode drill, and the one the ordered reading exists
                for: every task here shares its seven pitch classes with the
                other six, so nothing but the order and the starting note tells
                them apart.  */
            ScaleSet set;
            set.key = "modes-of-major";
            set.name = "The modes";
            set.summary = "The seven modes of one major scale, each from its own note. "
                          "Same seven notes every time - only where you start changes.";
            set.styleKey = "modes";

            addModesOf (set, "Ionian", 0);   // C major's modes
            addModesOf (set, "Ionian", 5);   // F major's

            built.push_back (set);
        }

        {
            /*  Melodic minor's modes, which is where Altered and Lydian
                Dominant live - the two every jazz player needs and nobody
                stumbles into.  */
            ScaleSet set;
            set.key = "modes-of-melodic-minor";
            set.name = "Melodic minor's modes";
            set.summary = "The seven modes of melodic minor, where Lydian Dominant and "
                          "Altered come from. The dominant scales worth knowing cold.";
            set.styleKey = "melodicminor";

            addModesOf (set, "Melodic Minor", 0);
            addModesOf (set, "Melodic Minor", 5);

            built.push_back (set);
        }

        {
            /*  Named outright, up and down, because a pentatonic practised in
                one direction is half a shape. Five notes, so a pass is five -
                which is why completion is a question about the candidate.  */
            ScaleSet set;
            set.key = "pentatonics";
            set.name = "Pentatonics and the blues scale";
            set.summary = "Five and six note shapes, up and down. Fewer notes to find and "
                          "nowhere to hide in them.";
            set.styleKey = "pentatonic";

            for (const auto tonic : { 0, 5, 10, 3 })
            {
                set.scales.push_back (namedScale ("Major Pentatonic", tonic,
                                                  ScaleDirection::upAndDown));
                set.scales.push_back (namedScale ("Minor Pentatonic", tonic,
                                                  ScaleDirection::upAndDown));
                set.scales.push_back (namedScale ("Blues Scale", tonic,
                                                  ScaleDirection::upAndDown));
            }

            built.push_back (set);
        }

        {
            /*  The other half of the question, and a different skill: naming a
                scale tests whether you know the shape, a chord tests whether
                you can find it. Every scale the suggester offers passes, and
                the reading names the one you played - `TransitionReading`'s
                philosophy one domain over.  */
            ScaleSet set;
            set.key = "scale-for-the-chord";
            set.name = "Find the scale";
            set.summary = "A chord goes up; you play a scale that fits it. Any scale that "
                          "fits counts, and the app names the one you played.";
            set.styleKey = "everything";

            for (const auto* symbol : { "Dm7", "G7", "Cmaj7", "F#m7b5", "Bb7#11",
                                        "Ebmaj7", "Am7", "D7alt" })
                set.scales.push_back (overChord (symbol));

            built.push_back (set);
        }

        return built;
    }();

    return catalogue;
}

const ScaleSet& scaleSetFor (std::string_view key)
{
    const auto& sets = scaleSets();

    for (const auto& set : sets)
        if (set.key == key)
            return set;

    return sets.front();
}

} // namespace jazz::core

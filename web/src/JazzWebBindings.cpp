// WebAssembly transport for the engine's JSON API.
//
// This is a platform shell, exactly like app/ is: it owns none of the theory and
// no longer owns the encoding either - jazz::api does that, so the browser and
// the JUCE app hand the same page the same answers. All that is left here is the
// part that is genuinely Emscripten's: C linkage, and a buffer that outlives the
// call so JavaScript can copy the string out.

#include "jazz/api/EngineApi.h"

#include <string>
#include <utility>

#ifdef __EMSCRIPTEN__
 #include <emscripten/emscripten.h>
 #define JAZZ_EXPORT extern "C" EMSCRIPTEN_KEEPALIVE
#else
 #define JAZZ_EXPORT extern "C"
#endif

namespace
{
    /** Each entry point owns one buffer; JavaScript copies the string out before
        the next call, which is how Emscripten's UTF8ToString works anyway.
    */
    const char* hold (std::string&& json)
    {
        static std::string buffer;
        buffer = std::move (json);
        return buffer.c_str();
    }

    /** The engine's calls take strings; a null from JavaScript is an empty one. */
    const char* orEmpty (const char* text)
    {
        return text != nullptr ? text : "";
    }
}

/*  There is deliberately no try/catch around these, and that is worth writing
    down because adding one is the obvious move and it does not work.

    Emscripten compiles with exception *catching* off by default, so a `throw`
    inside the engine calls `abort()` whatever a `catch (...)` here says. A
    try/catch in this file would be dead code that reads as protection, which
    is worse than none. Turning catching on with `-fexceptions` was measured:
    the engine goes from 704KB to 1050KB, half again as large, on a page people
    open on a phone.

    It is not needed either. `call()` in `web/index.html` already wraps `ccall`
    in a try/catch and turns whatever comes out into `{"ok":false}`, which every
    call site on that page already handles - so an abort here is one failed
    call, not a dead module. That was verified rather than assumed: after one,
    the next call answers normally.

    The desktop app is the opposite case and does have a catch, in
    `WebUi::handleEngineCall`. There is no JavaScript between the engine and
    JUCE's message loop there, so an exception is `std::terminate` - the whole
    app - and it costs nothing to stop.
*/

JAZZ_EXPORT const char* jazzParseChart (const char* progressionText)
{
    return hold (jazz::api::parseChart (orEmpty (progressionText)));
}

JAZZ_EXPORT const char* jazzScalesForChord (const char* symbol, const char* style)
{
    return hold (jazz::api::scalesForChord (orEmpty (symbol), orEmpty (style)));
}

JAZZ_EXPORT const char* jazzLineStyles()
{
    return hold (jazz::api::lineStyles());
}

JAZZ_EXPORT const char* jazzGrooves (const char* chartStyle)
{
    return hold (jazz::api::grooves (orEmpty (chartStyle)));
}

JAZZ_EXPORT const char* jazzReharmonise (const char* progressionText, int measureIndex,
                                         int includeAdvanced, int includeRisky,
                                         const char* styleKey)
{
    return hold (jazz::api::reharmonise (orEmpty (progressionText), measureIndex,
                                         includeAdvanced, includeRisky, orEmpty (styleKey)));
}

JAZZ_EXPORT const char* jazzReharmStyles()
{
    return hold (jazz::api::reharmStyles());
}

JAZZ_EXPORT const char* jazzVoicingShape (const char* symbol, const char* midiNotesCsv)
{
    return hold (jazz::api::voicingShape (orEmpty (symbol), orEmpty (midiNotesCsv)));
}

JAZZ_EXPORT const char* jazzVoicingFromShape (const char* symbol, const char* offsetsCsv,
                                              int anchorNote)
{
    return hold (jazz::api::voicingFromShape (orEmpty (symbol), orEmpty (offsetsCsv), anchorNote));
}

JAZZ_EXPORT const char* jazzAnalyseVoicing (const char* symbol, const char* midiNotesCsv,
                                            const char* practiseStyle, int allowExtraExtensions,
                                            int reachSemitones)
{
    return hold (jazz::api::analyseVoicing (orEmpty (symbol), orEmpty (midiNotesCsv),
                                            orEmpty (practiseStyle), allowExtraExtensions,
                                            reachSemitones));
}

JAZZ_EXPORT const char* jazzImportIRealPro (const char* text)
{
    return hold (jazz::api::importIRealPro (orEmpty (text)));
}

JAZZ_EXPORT const char* jazzExportIRealPro (const char* progressionText, const char* title,
                                            const char* composer, const char* style,
                                            int beats, int beatUnit)
{
    return hold (jazz::api::exportIRealPro (orEmpty (progressionText), orEmpty (title),
                                            orEmpty (composer), orEmpty (style),
                                            beats, beatUnit));
}

JAZZ_EXPORT const char* jazzChartFromPage (const char* tabSeparatedItems)
{
    return hold (jazz::api::chartFromPage (orEmpty (tabSeparatedItems)));
}

JAZZ_EXPORT const char* jazzReharmPlans (const char* progressionText)
{
    return hold (jazz::api::reharmPlans (orEmpty (progressionText)));
}

JAZZ_EXPORT const char* jazzVoicedGuideTones (const char* symbol, const char* midiNotesCsv)
{
    return hold (jazz::api::voicedGuideTones (orEmpty (symbol), orEmpty (midiNotesCsv)));
}

JAZZ_EXPORT const char* jazzIdentifyChord (const char* midiNotesCsv)
{
    return hold (jazz::api::identifyChord (orEmpty (midiNotesCsv)));
}

JAZZ_EXPORT const char* jazzRecogniseSubstitution (const char* progressionText,
                                                   int measureIndex,
                                                   const char* midiNotesCsv,
                                                   int includeAdvanced)
{
    return hold (jazz::api::recogniseSubstitution (orEmpty (progressionText), measureIndex,
                                                   orEmpty (midiNotesCsv), includeAdvanced));
}

JAZZ_EXPORT const char* jazzIdiomaticVoicings (const char* symbol, int anchorNote,
                                               const char* practiseStyle, int rich)
{
    return hold (jazz::api::idiomaticVoicings (orEmpty (symbol), anchorNote,
                                               orEmpty (practiseStyle), rich));
}

JAZZ_EXPORT const char* jazzCompingVoicing (const char* symbol, const char* previousNotesCsv)
{
    return hold (jazz::api::compingVoicing (orEmpty (symbol), orEmpty (previousNotesCsv)));
}

JAZZ_EXPORT const char* jazzCompStyles()
{
    return hold (jazz::api::compStyles());
}

JAZZ_EXPORT const char* jazzCompPlan (const char* progressionText, const char* styleKey,
                                      int fromBar, int toBar, int seed)
{
    return hold (jazz::api::compPlan (orEmpty (progressionText), orEmpty (styleKey),
                                      fromBar, toBar, seed));
}

JAZZ_EXPORT const char* jazzWalkingBass (const char* progressionText, int fromBar,
                                         int toBar, int seed)
{
    return hold (jazz::api::walkingBass (orEmpty (progressionText), fromBar, toBar, seed));
}

JAZZ_EXPORT const char* jazzImprovisedLine (const char* progressionText, int fromBar, int toBar,
                                            const char* chosenScale, const char* scaleStyle,
                                            int seed)
{
    return hold (jazz::api::improvisedLine (orEmpty (progressionText), fromBar, toBar,
                                            orEmpty (chosenScale), orEmpty (scaleStyle), seed));
}

//==============================================================================
// Comping as an exercise. No take here and none in jazz::api either: a comped
// chord is settled the moment it is struck, so there is nothing for a memory
// to hold.

JAZZ_EXPORT const char* jazzCompHit (const char* progressionText, const char* styleKey,
                                     int measureIndex, int beat, int tick,
                                     const char* midiNotesCsv, int hitsAlreadyInBar)
{
    return hold (jazz::api::compHit (orEmpty (progressionText), orEmpty (styleKey),
                                     measureIndex, beat, tick, orEmpty (midiNotesCsv),
                                     hitsAlreadyInBar));
}

JAZZ_EXPORT const char* jazzCompTake (const char* progressionText, const char* styleKey,
                                      int fromBar, int toBar, const char* hitsText)
{
    return hold (jazz::api::compTake (orEmpty (progressionText), orEmpty (styleKey),
                                      fromBar, toBar, orEmpty (hitsText)));
}

//==============================================================================
// Solo practice. These four carry a take, which lives in jazz::api rather than
// here - a transport remembers nothing.

JAZZ_EXPORT const char* jazzSoloStartTake()
{
    return hold (jazz::api::soloStartTake());
}

JAZZ_EXPORT const char* jazzSoloSetBar (int measureIndex, const char* symbol,
                                        const char* chosenScale, const char* style,
                                        int beatsPerBar)
{
    return hold (jazz::api::soloSetBar (measureIndex, orEmpty (symbol),
                                        orEmpty (chosenScale), orEmpty (style), beatsPerBar));
}

JAZZ_EXPORT const char* jazzSoloPlayNote (int midiNote, int beat, int tick, int withPrevious)
{
    return hold (jazz::api::soloPlayNote (midiNote, beat, tick, withPrevious));
}

JAZZ_EXPORT const char* jazzSoloEndTake (const char* lineStyle)
{
    return hold (jazz::api::soloEndTake (orEmpty (lineStyle)));
}

JAZZ_EXPORT const char* jazzPracticeReading (const char* history, int today)
{
    return hold (jazz::api::practiceReading (history, today));
}

JAZZ_EXPORT const char* jazzTuneProgress (const char* progression, const char* history, int today)
{
    return hold (jazz::api::tuneProgress (progression, history, today));
}

//==============================================================================
// Drills. Three calls, no state - a drill's task is in the question and its
// verdict is settled by the notes, so there is nothing here to arm.
JAZZ_EXPORT const char* jazzDrillSets (int reachSemitones)
{
    return hold (jazz::api::drillSets (reachSemitones));
}

JAZZ_EXPORT const char* jazzDrillAttempt (const char* symbol, const char* shapeKey,
                                          const char* midiNotesCsv, int allowExtraExtensions,
                                          int reachSemitones, int anchorNote)
{
    return hold (jazz::api::drillAttempt (orEmpty (symbol), orEmpty (shapeKey),
                                          orEmpty (midiNotesCsv), allowExtraExtensions,
                                          reachSemitones, anchorNote));
}

JAZZ_EXPORT const char* jazzDrillTransitions (const char* fromSymbol, const char* toSymbol,
                                              const char* styleKey)
{
    return hold (jazz::api::drillTransitions (orEmpty (fromSymbol), orEmpty (toSymbol),
                                              orEmpty (styleKey)));
}

JAZZ_EXPORT const char* jazzDrillTransitionAttempt (const char* fromSymbol, const char* toSymbol,
                                                    const char* styleKey,
                                                    const char* playedSequence)
{
    return hold (jazz::api::drillTransitionAttempt (orEmpty (fromSymbol), orEmpty (toSymbol),
                                                    orEmpty (styleKey), orEmpty (playedSequence)));
}

JAZZ_EXPORT const char* jazzDrillScaleAttempt (const char* scaleName, int tonic,
                                              const char* chordSymbol,
                                              const char* directionKey, const char* styleKey,
                                              const char* playedMidiCsv)
{
    return hold (jazz::api::drillScaleAttempt (orEmpty (scaleName), tonic,
                                              orEmpty (chordSymbol), orEmpty (directionKey),
                                              orEmpty (styleKey), orEmpty (playedMidiCsv)));
}

JAZZ_EXPORT const char* jazzDrillHints (const char* symbol, const char* shapeKey,
                                        const char* previousNotesCsv, int allowExtraExtensions,
                                        int reachSemitones, int anchorNote, int most)
{
    return hold (jazz::api::drillHints (orEmpty (symbol), orEmpty (shapeKey),
                                        orEmpty (previousNotesCsv), allowExtraExtensions,
                                        reachSemitones, anchorNote, most));
}

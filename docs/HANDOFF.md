# Handoff

What is half-done, what is not started, and what is quietly wrong. `CLAUDE.md`
says what you need to know to not break the repo; this says what is left to do
in it.

Keep it honest: when a section here is finished, delete it rather than marking
it done. A handoff that accumulates is one nobody reads.

---

## Where this is

Branch: `claude/gifted-wozniak-7z4jt6`.

The page's layout was restructured over these commits, and that work is done:

| Commit | What it did |
|---|---|
| `a296503` | Three-zone frame: `body` is a flex column at `100dvh`, a new `.chart-zone` takes the remaining height and scrolls itself, `.dock` stopped being sticky. The rolling bar now brings itself into view — nothing in the page scrolled anything before. |
| `6bf5152` | Cut the masthead's prose and moved the chart's head into a one-row `.top-bar`. Bars readable went 4/12 → 12/12 at 1280×860 and **0/12 → 12/12** at 430×860. |
| `603ffd6` | Sectioned the cheat sheet into five tabs so it never has to be scrolled, and added six topics it never covered. |
| `c418613` | The transport onto a strip of its own — Static/In time, the metre, the tempo, the take button and the beat dots, all of them out of the Practice menu. What is left of the *Playing* group is one popover off the strip. |
| `c4c5eea` | Reserved the strip's height in **both** of the page's typefaces. The first version sized it against the fallback face alone and shipped a chart that moved when the clock came on. |
| `16dab04` | One settings panel: the comping panel and the chart's toolbar merged into `#menuPanel` in seven sections, and the colophon with them. |
| `200a44c` | The dock foot regrouped into what you press and what you read. |
| `f03c65f` | Practice settings remembered across reloads, through one pair of storage accessors. |
| `d1efdb5` | The chart's tools out of the settings panel into a menu of their own above the music, and the chart justified into its zone instead of leaving a void under it. |
| `a693f3a` | The screenshots reshot against the finished page, in the typeface a visitor actually sees. |

Since then the settings were restructured again, and `#menuPanel` gave three of
its six sections away: the engine chip became a dot (`74c984c`), *The band* took
a button of its own in the chart's row (`6d6ecaf`), and *Voicings* and *Scales*
took one between them (`776a616`), with the colour picker deleted rather than
moved. What is left under *Practice* is the machine - Sound, MIDI, About. The
rule that replaced "three menus is the ceiling" is in `CLAUDE.md`.

Since then, two features off the list below have been built and their bullets
deleted: the **comping-style editor** (`9f2870b`…`7b8d3a9`) and **progress
tracking** (`f061863`…`65eeb67`). What each one's design question turned out to
need is in `docs/COMPING.md` and `docs/PROGRESS.md` respectively; what they left
undone is in *Loose ends* below.

Since then, two features off the *not built* list below were built: solo
practice reads a **chord in a line as a chord** (`9f2870b` - see
`docs/SOLO_PRACTICE.md`), and a comping style can be **written rather than
chosen** (`5fef784` through this one - see `docs/COMPING.md`). Neither is
layout work; they are here so a session can see what the branch has done
without reading eight commit messages.

Since then, PDF and the open questions. `bd4fe12` vendored **pdf.js** into
`assets/` — it had been fetched from cdnjs on every visit with no Subresource
Integrity, and the blocker recorded here was a session that could not reach the
CDN to hash it; the npm registry is reachable and is what the CDN mirrors, so
the tarball was checked against npm's own `dist.integrity`. `810923e` hid the
**print button** in the app, where it had been calling `window.print()` into a
webview that opens no dialog. `ac597f4` made the app **read a PDF** with the
page's own reader, which is why `WebUi` writes a temp *folder* now rather than a
temp file. And five open questions were closed rather than left to be
re-derived — see *Decided, not deferred* below.

Since then, the last open question closed. `5b3b3f0` deleted the `brazilian`
and `quartal` reharmonisation vocabularies — counted, they were tagged on **no
rule** and **one rule** respectively, so the style menu that was about to be
wired up had an entry that was a lie. `Options::style` became an optional in
the same commit, because `common` was doing double duty as both a rule tag and
the "do not filter" value. `b4a5d8a` put the two surviving vocabularies on the
wire and gave the bar dialog a picker.

Since then, the voicing library. `71ac183` answered the question that kept it
unbuilt — **what a saved voicing is saved against** — as a chord *quality*,
stored as offsets from the root plus the register it sat in, so a shape found
over Dm7 comes back on every minor chord in every key. *Show me one* cycles
yours before the engine's. The saved-collection pattern was extracted in the
same commit, which is the "answer it once for both" this file asked for.

Since then, the last unbuilt feature. `fdd19e0` added `LineWriter` - a
generator whose notes carry `LineAnalyzer`'s own colours, held to it by a
round-trip test over twenty-four seeds - and `95fc0b3` put it on the dock
button. Two things the tests taught rather than confirmed are written up in
`docs/SOLO_PRACTICE.md`: the writer commits to a note's colour and not to the
gesture, and an approach note has to be outside the scale the take reads
against or the reading calls it a scale tone.

Verify anything you change:

```
./web/build.sh out && cp web/index.html web/sw.js out && node web/smoke-test.mjs out
./tools/test-count.sh --check
cmake --build build          # the page is copied into the JUCE shell
```

---

## Where the unbuilt features land

**Each one lands beside the question it answers**, which is the rule the panels
now follow rather than the old "everything is a section of `#menuPanel`". A
comping-style editor is off *The band* and a voicing library is off *Voicings* —
both of which are buttons in the chart's row now, not sections of the settings
panel. Practice history turned out to be a dialog of its own behind the top
bar's record button, which is the first thing that broke the old rule. What
lands under *Practice* is what is about the machine: a sound, a device, a
version.

## Reshooting the screenshots

`docs/screenshot-desktop.png`, `-solo.png` and `-compact.png` are shot from the
built page in a real browser, not cropped by hand, and each is in a state its
README caption actually claims: a shell Cm7 at C3 flagged below the
low-interval limit (bar 5, *Voicings* set to shell, keys 48/51/58); a solo take
running over two scored bars with an enclosure landing (arm, play over bars 1
and 2, then 63/61/62 back on bar 1); and the narrow layout at 430×860.

**The trap is the typeface.** The page renders in Jost over the web and in the
fallback stack without it, and a machine that cannot reach Google Fonts will
quietly photograph the wrong one — the same trap that shipped a broken
transport strip. Chromium here cannot reach `fonts.googleapis.com` directly
even though `curl` can, and pointing Playwright at `$HTTPS_PROXY` does not work
either: the proxy only takes HTTPS `CONNECT`, so the page's own plain-HTTP
localhost request is refused and the page never boots.

What does work: `curl` the CSS **with a browser user-agent** (or it returns TTF
rather than woff2), `curl` each `fonts.gstatic.com` URL out of it, then serve
both back through `page.route()` from disk. The page is untouched and still
asks for exactly what it asks for in production. Shoot at
`deviceScaleFactor: 2` — the files come to 98–136KB, against 65–93KB for the
old 1× ones.

## Two numbers that were judged rather than measured

Both are in `web/index.html`, both look like constants and are not:

- **`MAX_EXTRA_GAP` (28px)**, the cap on how far the gaps between systems grow
  when the chart is shorter than its zone. Chosen by eye against the default
  three-system chart at five window sizes. A six-system tune has five gaps and
  reaches the cap far sooner, so if a long chart ever looks thin at the bottom
  that is the number to revisit — not the order the slack is given away in.
- **The transport strip's `min-height` (29px)** and the five explicit
  line-heights that keep the controls under it. Those *are* measured, and the
  arithmetic is written beside each rule — but it is arithmetic about one set of
  paddings. Change a padding up there and the reservation has to be re-derived,
  which is what the per-group check is for.

And one standing cost, so nobody "fixes" it: each of the strip's two groups
reserves its row **empty**, so static chord practice — which shows neither the
metre nor the take button — spends 66px on the strip at a phone width where it
would otherwise spend 29. That is the price of the chart not moving when the
clock comes on, and `the transport strip keeps the chart still` fails the moment
someone takes it back.

---

## Not built

**Nothing is unbuilt.** One unexamined symptom, then the decisions; everything
else in this file is a loose end. The section stays because the heading is worth
keeping honest: it has twice gone stale by describing as unbuilt something that
had shipped two commits earlier.

The last feature to go was the **drill frame's stage nine**, and it went in
three pieces rather than one: the transition trainer (`Transitions.h`), then the
**scale and mode drills** (`ScalePractice.h`), then **progressions** as a field
on `DrillSet` rather than a third type. All three come back on `drillSets`' own
response and fill the one *What to practise* menu. `docs/DRILLS.md` has the
reasoning; `docs/SOLO_PRACTICE.md` has line suggestions, which went just before
them.

- **The transition trainer's remaining styles, which are a pause and not a
  gap.** Stage nine asked for a hint naming *which kind* of transition is
  wanted — classical, jazzy, one chord, two chords, traditional harmony,
  gospel. **Bebop and gospel are built** end to end: `transitionsBetween` with
  seventeen devices, the diminished partition theorem as `diminishedRelationTo`,
  `canBeApproached` settling the `suspended`/`minorMajor` question the research
  left open, the wire calls, the page, and the marking. `recogniseTransition`
  names what was played in the gap and returns **every** surviving device.
  The owner's worked example is answered to the chord: `transitionsBetween
  (Gm11, Fm11)` offers `C7♯5♯9` as the *Altered dominant*, which is the
  `C7♯9♯5` the example asked for, with seven other devices beside it.
  What is left is the **next vocabulary, and the rule is that it is asked about
  first** — a style earns its row by having devices behind it, which is what
  `ReharmonizerTests`' "every style in the menu has rules behind it" gates and
  why `quartal` and `brazilian` were deleted rather than kept. *Classical* in
  particular is not simply more rules: much of common-practice harmony is
  key-bound, so it needs either an optional key on the task or a key-free
  subset, and that is a design question rather than a coding one.
  Still open, and worth revisiting against a real player:
  `docs/research/TRANSITIONS.md` part three found **no published pedagogy** for
  naming a device from a voicing without a key, so the wording of the feedback
  is this project's own invention and the order behind it - function, bass,
  defining tone, colour, register - is a synthesis its own author graded as
  inference.

- **Metronome jitter.** Not investigated. Every beat time is an origin plus a
  beat count at one spacing (see `CLAUDE.md`), so start by checking whether the
  jitter is in the scheduling or in the reporting.
**Decided, not deferred — do not re-open without being asked:**

- **Rule-based vs data-informed reharmonisation.** Rule-based. The dead style
  filter was collected (see the entry in *Where this is*), and what the counting
  turned up is the part worth keeping: two of the five vocabularies had one rule
  and none. The way back into this question is **more rules or better tags**,
  not a corpus — 36 rules that each explain themselves are worth more here than
  a ranking that cannot.

- **Ear training.** Not wanted. This was the one item that argued for a third
  mode, so `state.mode` stays two-valued with nothing pulling at it.
- **MusicXML / MuseScore import.** Not wanted. iReal Pro and PDF both ship and
  both read into the same engine.
- **Audio / pitch-detection input.** Out, for the reason now written into
  `CLAUDE.md`'s *Input Scope*: this is a pianist's app end to end and a
  keyboard already has MIDI. What would reopen it is a non-keyboard audience,
  not easier DSP.
- **A dense multi-column desktop layout.** No — and the evidence moved against
  it, since settings spread into five popovers rather than converging into one
  pinnable panel. See `CLAUDE.md`'s *Open Questions*.
- ~~**Scoring rhythm in solo practice.**~~ **Built, because the condition this
  entry named was met.** It said no *while* a chart offered no standard
  comparable to a `CompStyleDefinition` — and the line style is one, off solo
  practice's own picker. `readLinePlacement` reads a take against it as a
  **second** number; `LineStats::score()` is unchanged and its test is still
  green. The criterion itself did not move: a number needs a standard the
  player chose. See `docs/SOLO_PRACTICE.md`.

---

## Loose ends

### ~~`Scale::noteNames()` cannot be asked for sharps~~ — answered

**Fixed.** `noteNames` takes an optional `Accidental` now, and the two symptoms
were one bug: the title was *told* a spelling and the notes *chose* one, so a
scale offered for an `F#m7b5` came back titled "F# Blues Scale" with its notes
written "Gb A B C Db E", on a single line. Both the drills and chord practice's
bar dialog pass the chord's own `ChordSymbol::accidental()`, which is the field
`toString` already reads — so nothing is inferred and nothing is sniffed out of
a display string, as the drill used to do with `prompt().find('#')`.

**A seven-note scale ignores the preference**, deriving its letters from the
arithmetic, and that asymmetry is deliberate: forcing flats on A harmonic minor
would mean writing `Ab` for a seventh the scale calls G#.

A note read *against* a scale now goes through `Scale::spell`, which names it by
the degree it displaced — so a raised 4th is `F#`, because the F was what the
cycle wanted. A blanket choice of accidental cannot do this: "always sharp"
gives #1 #2 #4 #5 #6 over a major scale where the convention is b2 b3 #4 b6 b7.

~~**Still true: the eight-note scales are not letter-spelled.**~~ **Done, as a
table.** Eight of the nine scales that do not fit seven letters now carry a
letter pattern in `scaleCatalogue()`, so C bebop dominant reads `C D E F G A
B♭ B` and C minor pentatonic `C E♭ F G B♭`.

The measurement that said this was *conventional rather than derivable* still
stands and is why it is a **table with a source** rather than an algorithm:
minimising accidentals ties at one either way, and every tie-break tried fixes
one scale and breaks another. That cleared `VoicingCatalogue.h`'s bar instead —
content goes in when each entry says why. Two were genuinely contested and the
project owner settled them: bebop major's added note is a **raised fifth**, the
blues scale's blue note a **flattened fifth**.

**Whole tone deliberately has no pattern, and it is the one that shows why one
cannot always be written.** Six notes over seven letters leaves one letter
unused, and which one depends on the key, because a symmetric scale has no
parent to inherit degree names from. Fixed at "skip the seventh" it was
measured worse in eight keys of twelve — `E` came back `Fb Gb Ab Bb C D` and
`A` came back `A B C# D# E# Fx`, against plain naming's correct `E F# G# A# C
D` and `A B C# D# F G`.

The two diminished scales **do** carry patterns, but needed two guards, both
measured into existence: a pattern is dropped where it would need a **double
accidental** (`Ab Bbb Cb C D Eb F Gb`), and where the **tonic** would not be
spelled as plainly as its pitch allows (`Cb Db Eb Fb Gb G Ab Bb` for B bebop
major). Either way the scale falls back to plain names, which beats a correct
spelling nobody writes.

What is left here is small and cosmetic: a pattern is consistent rather than
idiomatic in remote keys, so B♭ blues reads `B♭ D♭ E♭ F♭ F A♭` where many would
write `E` for that `F♭`.

### Answered: whether a run should be able to carry on past a wrong note

~~Left open when the scale drills shipped.~~ **Answered, and built.** A wrong
note is a **slip**: recorded, the cycle holds where it was, and the run carries
on so the shape can be finished. It never passes — `played()` is the accept and
`complete` is not. See `docs/DRILLS.md`; the one thing worth not re-litigating is
that **aligning the run would be the wrong fix** for the cascading slip count,
because it lets the tonic anchor slide, and that is measured rather than feared.



Small, verified, and none of them urgent.

- ~~**`recogniseSubstitution`'s tie-break is accidental.**~~ **Fixed.** It kept
  only the first candidate at the best score, so on a collision the engine
  reported the nearest-family, safest, smoothest device — a defensible outcome
  arrived at by accident, since nothing said it was the policy. It now carries
  every *distinct chord* at that score in `alsoSpells`, and the page names them
  all.
  **The sweep that justified it is the part worth keeping**, because it turned a
  theoretical worry into a measurement. Over ten bars and a few hundred
  voicings: **66 ties, of which 35 are on genuinely different chords** — `Am6`
  against `D7`, `Eb7` against `Edim7`, `C9sus4` against `Gm7`, `C7♯5` against
  `G♭7`. Every one of those is a collision `docs/research/TRANSITIONS.md` part
  three predicted, so the research's enumeration checks out against this
  engine.
  **The other 31 are why the deduplication is by chord and not by device**: one
  chord wearing two rules' names, `Eb7` as both the backdoor dominant and the
  first chord of the backdoor ii-V. Reporting that twice would make the reading
  noisier without making it truer — which rule files a chord is the app's
  business, and a second *chord* is the finding.
  Still true, and now stated rather than hidden: **the lead is a display
  choice**, by family then difficulty; and some collisions are **provably**
  unresolvable, since the 3rd and ♭7 of the dominant a fifth above a target are
  the same two pitch classes as those of the dominant a semitone above it, for
  every target. `applySubstitution` must still pick one, because applying needs
  a choice even where naming does not.

- ~~**The voicing generator cannot voice an augmented triad.**~~ **Fixed, and
  the sweep found it was never only the augmented triad.** The entry had
  `idiomaticVoicings (G+, rootlessLeftHand)` offering `B3 E4 A4`, with an E in
  neither G augmented nor the whole-tone scale, and `compingVoicing (G+)`
  playing the same note. Both true. What was wrong was the diagnosis.
  **Measured across the catalogue — 30 symbols × 6 shapes × 2 densities × 3
  anchors — 162 of 2088 offered voicings failed `matchesChord`, and across
  *four* chords:** `C+` (54), `C7♯9` (30), `C7♭5` (48), `Cm7♭9` (30). The
  prediction that diminished triads would join them was wrong; `Cdim` and
  `Cdim7` were clean. The fourth only appeared once the sweep ran three anchors
  rather than one, because the solo shape's notes move with where its root
  lands.
  **One cause, and not the one this entry named.** The generator chose its
  tensions from the symbol's extensions alone and never asked the scale the
  analyser reads them against: `C+` reads against whole tone and was handed an
  A; `C7♯9` and `C7♭5` read against altered and `Cm7♭9` against C Phrygian, and
  all three were handed a natural tension that scale does not hold. So the fix
  is `ninthOf`, `thirteenthOf` and the upper slot
  each taking **the form of the tension the chord's own scale has**, built from
  `ScaleSuggester::with (false, 1)` because that is the suggester
  `VoicingAnalyzer` holds and a different one would trade one disagreement for
  another. On the two altered dominants it gives *better* voicings rather than
  merely compliant ones — `B♭ E A♭` over a C7♯9, `E B♭ D♭` over a C7♭5.
  **Two of this entry's three proposals were wrong and are worth keeping as
  that.** "Each shape honouring `hasASeventhSlot`" is too blunt: that function's
  own doc comment defends the colour it would strip, since a rootless 3-6-9
  over a bare C is ordinary pianism. And the stronger invariant proposed
  here — *every voicing offered contains only notes of the chord it was offered
  for* — **would fail that same defended behaviour**, because the A and the D
  are not chord tones and are not meant to be. The invariant that went in is
  the analyser's own test: every voicing offered **passes `matchesChord`**.
  Only "returning 8 is not the fix" survived intact, and it was right twice:
  the trap is still live, now written into `upperSlotOf`'s comment.
  The augmented line cliché it said this was costing is in `Transitions.cpp`
  now, as the eleventh device and the third that reads `from`.

- **`ChordIdentifier::identify()` takes a voicing and nothing else.** It is the
  one place in the app that genuinely faces the F9sus4-or-Fm11 ambiguity, and
  it resolves it context-free — which is why it names the quartal voicing
  `F C G B♭ E♭` an F9sus4. Whether that is an Fm11 or an F9sus4 depends on what
  surrounds it: a C7 before makes it a sus almost always, a Gm11 before or a
  B♭7alt after makes it minor, a C7alt before is genuinely ambiguous.

  **Rules get first crack**: prefer the name that voice-leads best from the
  previous chord, which is `voiceLeadingCost` and already written. It blocks
  nothing today, because a drill always knows which chord it asked for and a
  chart has the symbol on the stand — so function never has to be inferred.
  The reasoning is in `docs/DRILLS.md`.

- **No slot pattern in `idiomaticVoicings` has a place for an 11th.**
  `grep eleventh` over the builder finds nothing, so it cannot offer an Fm11
  with an 11th in it — measured, its 1,176 voicings for that chord collapse to
  24 distinct shapes and none carries one. That limits what the app can
  *suggest*, never what it accepts: the drill rule reads the symbol, and
  `voicingsWithin` searches rather than looking up, which is how *Show me one*
  in the drill frame does show you one. Adding a pattern would be a change to a
  table the two `VoicingAnalyzerTests` invariants police, so it is a deliberate
  piece of work rather than a line.

- ~~**`classify`'s solo boundary stops being a proxy for "two hands" at a large
  reach.**~~ **Done.** The second condition this asked for is a note count, as
  it guessed: the five-semitone allowance is one root's worth of slack, so it
  stops applying once a fifth and sixth note are there. `E♭ B♭ D♭ F A♭ C` now
  reads as `solo` at every reach below its own 21-semitone span, and the sweep
  that found it regressed nothing — identical at 10 through 18 and strictly
  better at 20 and 24. It also retired the one task in `drillSets()` that
  `canBePlayed` called impossible above a declared 20, and `DrillTests` gained
  the invariant that caught that: **a bigger hand never takes a task away from
  a smaller one**.

- **Two notation questions the omission research raised and nobody acted on.**
  Both are in `docs/research/OMISSION.md` with their evidence:
  **♭13 versus ♯5** — the first implies a natural 5th exists and the second says
  there is none, which is a real distinction the parser does not draw. Both
  reports say the two produce identical voicings in practice, which is why it
  waits.
  **The bass is not reliably the root** (Levine, via the second report: *"Don't
  think for a moment that a bass player's note determines whether the chord is
  intended to be D-7 or Bb"*). This is the same gap as `ChordIdentifier` having
  no context, one level up: the engine takes a slash bass as given.

- **A computed ambiguity rule, which is the honest general form of the m6 case.**
  "Require any tone whose removal lets another chord name score better", using
  `ChordIdentifier`. It would subsume the hand-written exceptions — `Cm6`
  versus `Am7♭5`, `C6` versus `Am7`, `Dm11` without its 3rd versus `D7sus` — and
  the second omission report enumerates exactly those collisions. Not reached
  for because nothing has asked for it and a scoring loop inside the spelling
  check is easy to make unstable.

- ~~**Chord practice's reading does not know your reach.**~~ **Done, and it was
  not one more parameter.** This entry said it was one more argument on a call
  that had just taken one. Measured, that would have broken the thing it was
  meant to fix.

  `matchesStyle` is strict `classify` equality against the shape being
  practised, and the examples beside it came straight out of
  `idiomaticVoicings`, which did not know the reach — so handing the reach to
  `analyseVoicing` alone marked **15 of the 436 voicings the generator offers**
  as the wrong shape at a declared 10th and **31 at a 12th**, all but one of
  them a two-handed rootless voicing read as a one-hand one, which for a tenth
  it honestly is. That is the app offering a voicing and then marking it wrong.

  Worth keeping straight, because the first version of this entry had it
  backwards: the drill frame escaped that at every reach **not** because `meets`
  is structural — it ends in the same `classify (…) == task.shape` comparison —
  but because `readDrill` **filters** its examples through `meets` before
  showing them. `analyse` generated chord practice's at the same line and handed
  them over unfiltered.

  So three things, and the first is the one that does the work: the generator
  takes the reach and spaces the shapes whose names are about hands until they
  read back as themselves for the hand asked about (`spacedForTheHand`, which
  asks `classify` rather than repeating its arithmetic); `analyse` filters what
  it offers by the same comparison that produces the verdict, so the promise is
  impossible to break rather than merely kept; and `analyseVoicing` takes the
  reach, clamped by the `reachFrom` that moved to `Wire.h` for its second
  caller. Swept at every reach the picker offers: **0 of 436 misread, 0 marked
  the wrong shape**, where before it was 15 and 31. The band is untouched — the
  parameter defaults, the unseeded `compingVoicing` passes none, and its
  voicings are identical note for note.

  Two limits, written down rather than discovered later. **Below a declared 12**
  the sweep still misreads 23 of 436, and that is not the generator's to fix: a
  rootless 3-7-9 cannot be made narrower than the chord's own notes, so a hand
  too small for a shape is answered by `canBePlayed` not setting the task. 12 is
  the smallest the picker offers. And **the page's probe for a stale engine
  costs one call**, sent only when your reach is not the default, because at 14
  an old engine and a new one give the same answer and there is nothing to tell
  apart. What an older *wasm* engine does when handed a fifth argument was not
  tested — this container has no Emscripten — so the probe treats a failed call
  and a ninth-shaped answer alike, and either way the reach note withdraws its
  claim rather than softening it.

- **A typed chord is at the mercy of the keyboard's rollover.** Many membrane
  and laptop keyboards cannot register arbitrary three- and four-key
  combinations - the matrix ghosts, and the hardware simply does not report
  one of them - so a four-note rootless voicing typed on a cheap keyboard may
  silently arrive as three notes, and the reading will quite correctly say so.
  That is hardware rather than code and there is nothing the page can do about
  it, which is exactly why it is written down: the failure looks like the app
  misreading a chord. The keys to suspect are ones on the same row or column
  of the matrix, which is unknowable from here.

- **A typed note has no velocity, and every one is struck at 0.8.** Nothing
  but `playNote` reads a velocity, so no reading loses anything by it - the
  comp evaluator has nowhere to put a dynamic and `score()` never asked. It is
  the one thing hardware still does that the computer keys cannot, and the
  place it would be felt is the band's humanised velocities, which are the
  page's own and unaffected.

- **The app's webview takes keyboard focus on a click, and only then.**
  Measured with a temporary probe under `xvfb-run` and `xdotool`: activating
  the window was not enough, and the page saw no `keydown` at all until a
  click landed inside it - after which every key arrived with `target BODY`
  and played. On a real desktop a player clicks the window to use it, so this
  is a wrinkle rather than a hole, but a freshly launched app that makes no
  sound until the first click is the symptom to recognise. Nothing in `app/`
  touches key focus; if it ever needs to, that is where.
  **WebKitGTK is the only webview this was measured on.** WKWebView and
  WebView2 are unverified for key delivery, the same standing they already
  have for `file://` subresources - and WKWebView is the strictest of the
  three, so it is the one to check first if the keys do nothing on a Mac.

- **The comping-style editor does not edit a style's register.**
  `lowestNote`/`highestNote` cross the wire and go back unchanged, so a copy
  keeps whatever the style it came from had. The four ship with near-identical
  registers (45-76 to 48-81), so it is rarely the thing you want - but it is a
  real gap. Whoever adds it should make the control refuse a span narrower than
  `twoHandedReach`: `compingVoicing`'s anchor sweep runs `lowestNote <= anchor
  <= highestNote - 24`, so a narrower window yields no anchors and the band
  goes quiet rather than complaining.

- **One saved style, not a library.** The editor keeps exactly one style you
  wrote, under one key. A list of them is a *library*, and the library question
  - what a saved thing is saved against, and where it lives - is the one the
  *Personal voicing library* bullet asked. **Half of that is now done**:
  `savedCollection` in `web/index.html` is the shelf the tune library and the
  voicing library both sit on, and converting this one to it is mechanical.
  What is not mechanical is the UI - a shelf of styles wants a picker and
  somewhere to type a name, in a panel that is already seven controls deep and
  wanting two columns. That is the part to design before writing anything.

- **Nothing shares or exports a style.** A style in a link is a second wire
  format and a second "is this trustworthy" question, and the existing share
  link carries a *chart* in iReal Pro's format via the engine's own encoder -
  there is no slot in it for a figure. The reusable parts are the plumbing
  (`copyToClipboard`, the `?chart=` boot hook), not the format.

- **An abnormal exit leaves the app's page folder in the temp directory.**
  `~WebUi` deletes it on a clean shutdown, and a `SIGTERM` under test did not
  run that path - one folder survived every ten-run loop. This is not new
  behaviour (the single temp *file* had the same fate), but it is 1.8MB now
  rather than 440KB, so it is worth knowing. The name is unguessable and
  unique per launch - ten launches gave ten distinct names, checked - so this
  is litter rather than a hole. Cleaning stale ones at startup means scanning
  the temp directory and deleting folders this process does not own, which is
  a worse idea than the litter.

- **The app's PDF import is not in the smoke test, because nothing can click a
  native file picker.** It was verified with a temporary probe on both ends -
  an env var standing in for the `FileChooser`, and the page reporting the bar
  count over `jazz.log` - which is reverted. The page's *own* PDF path is
  covered. If the app's import breaks, no check here will say so.

- **WKWebView is the one webview nothing has tested.** `file://` behaviour for
  the vendored pdf.js was measured on WebKitGTK and on Chromium (which stands
  in for WebView2) and both read a PDF, by different routes - WebKitGTK builds
  a `Worker` and Chromium refuses to, and both end up on pdf.js's fake worker.
  macOS and iOS were not reachable from the session that did this. WKWebView is
  the strictest of the three about `file://` subresources, so it is the one to
  check first if the app cannot read a PDF on a Mac.

- **The PDF fixtures are generated, and prove transport rather than reading.**
  Both the smoke test's and the app probe's. `CLAUDE.md`'s rule stands - every
  import bug so far was one no invented fixture would have had - and reading is
  still only exercised against real exports in `ChartFormatsTests`. A real
  iReal Pro or MuseScore PDF export checked into the tests would be worth more
  than either.

- **The practice record keeps the last 300 takes, and then forgets.** The
  oldest go first and the panel says so rather than pretending to be complete.
  300 is a year of practising most days; the reason for a cap at all is that
  this is somebody's browser and a store that only grows is one that fails to
  write at the worst moment. Nothing warns you as it approaches.

- **A take over an unsaved chart is practice against no tune.** It counts in
  the record - the minutes, the coverage, the movement - but joins no tune's
  memory, because there is no tune to join. Nothing tells you that at the time;
  the chart menu says which tune is on the stand, which is the nearest thing.
  Whether a take should be able to adopt a tune saved *afterwards* is a real
  question and deliberately unanswered.

- **The top bar has room for one more labelled control and does not have it
  spare.** Measured when the practice record needed a button: a labelled one
  costs 38px of chart at 1024px, and even three letters do. The numbers are in
  the stylesheet beside `.record-button`. Note also that 390px does **not**
  catch this: `.top-bar-right` is already four lines deep there, so measure with
  the control and without it, at a narrow width *and* at 1024.
  **What the restructure did about it was stop using the bar.** The engine chip
  became a dot, which bought back width, and then *The band* and *Voicings* went
  to `.chart-bar` instead - a row that already exists and costs the chart zero
  at every width. That row is where the next one should go too.

- **Nothing exports a practice record.** The same shape of gap as a comping
  style: it would be a second wire format and a second "is this trustworthy"
  question. The history text the engine already reads is a plausible basis, but
  it carries numeric tune ids that mean nothing outside the browser that wrote
  them.

- **The page's CSP allows `'unsafe-inline'`, and that is structural.** The page
  *is* one inline `<style>` and one inline `<script>` - the whole architecture
  is a single file the app embeds in its binary - so nonces would need
  rewriting at build time in two places to protect a document that is already
  trusted end to end. Worth revisiting only if the page ever stops being one
  file.

- **One unexplained smoke-test timeout.** A single run failed with
  `page.waitForFunction: Timeout 15000ms` while the chart menu was half-wired;
  four runs since have been clean and CI has been clean. Noted rather than
  chased. If it comes back, the 15s waits are the share-link exports and the
  rolling-bar wait, and the thing to suspect first is `layOutChart()` running
  during a take. **It has happened once more**, on a run straight after a
  negative control had served a deliberately broken page; the failing check
  was not captured and three runs immediately after were clean. Two
  occurrences, no diagnosis.

- **A keyboard key cannot be clicked from an own-page smoke block.** Every
  check that presses a key does it on the shared `page`; a block that opens
  its own with `browser.newPage(...)` gets
  `locator.click: Timeout 30000ms exceeded` with
  *"waiting for element to be visible, enabled and stable"*, on a white key as
  well as a black one. Measured rather than guessed: the key resolves, it is
  visible, and its bounding box is byte-identical over five samples 300ms
  apart, so "stable" is not what is actually failing and the message is
  pointing somewhere else - a rendering or animation-frame difference between
  the two kinds of page is the thing to suspect. Reproduced on a page that
  does nothing but load, dismiss the cheat sheet and switch to solo, so it is
  not any particular chart or state.

  It cost the turnaround check its interesting half (see
  `a bar of two chords is drawn as two`), and it will cost the next person the
  same unless they find it written down. The way round it, if one is needed
  before this is understood, is to drive the note through the MIDI stub the
  shared page installs rather than through a click.

- **Two checks report a value that changes run to run.** The same build, run
  twice, gives *"a comped chord is placed against the style"* as `idiomatic`
  or `offStyle`, and *"the take is read back as placement, register and
  density"* as `Placement 0%` or `50%`. Both **pass** either way, which is the
  problem: the assertion is loose enough that the thing it prints is not the
  thing it checks, so a real change in either number would not be noticed. The
  cause is timing - where a synthetic click lands against the clock - and the
  fix is to make the take deterministic for that check rather than to tighten
  the number it happens to produce.

- **`BassRole::scaleTone` is a deletion candidate.** It is assigned now (the
  fallback step that used to call itself a chord tone), but **248,832 bass
  notes over 1,728 charts produced none**, so the branch is unreachable in
  practice and the value is carried by no record - which is the shape the
  enum-coverage rule exists to catch. It stays because the branch is a guard
  against repeating a note, and a test pins the three roles that *are*
  produced, so the day one reaches the fourth the suite says so. Decide it
  properly by working out whether the two searches above it can both fail.

- **Count-in, the tempo ramp and *Reharmonise as you play* are not
  remembered.** They were left out of commit 6 on purpose — the handoff's
  agreed list did not include them, and they read as setup for one particular
  exercise rather than as preferences. The loop range is the awkward one on
  that line: it is just as per-exercise and it *is* remembered. If someone
  wants the ramp back across reloads, the accessors are there and it is four
  lines; the question to answer first is whether the whole *Take setup* popover
  should persist as a unit.

- **The band lost its at-a-glance mark.** The old *Comping* button wore
  `aria-pressed` when any of the three players was on, so you could see the band
  was playing without opening anything. Merging the panels deleted the button
  and `updateCompingButton()` with it. Nothing replaced it: the checkboxes say
  it once the panel is open, and the band says it out loud when it is not.
  **The band has its own button again** (`6d6ecaf`), so if someone is ever
  surprised by a band they did not know was on, `#bandButton` is the place for
  the mark and `aria-pressed` is what it wore before — but do not add one
  speculatively. No other button on the page says anything about its contents,
  and one that did would be the odd one out until a second joined it.

- **Nothing else on the page is measured in two faces.** The cheat sheet's
  no-scroll checks and the 390px narrow scan are pixel assertions too, and both
  run against whichever face the machine happens to render. They pass today in
  both, but neither is *checked* in both — the strip's second pass is the only
  one. If either starts failing on CI and not locally, that is the first thing
  to suspect, and the `TALL_METRICS` block in `web/smoke-test.mjs` is the tool.

- **`actions/upload-pages-artifact@v3` and `actions/deploy-pages@v4`** both have
  a v5 out. Neither is in the Node 20 deprecation warning, so neither was bumped
  with `checkout` and `setup-emsdk` — but they will want doing eventually.

- **The Bluetooth pairing sheet is built and unreachable.**
  `MidiDeviceInput::showBluetoothPairingDialog()` has no caller - nothing in the
  page or the bridge opens it - but it is the only iOS/Android pairing entry
  point, and `app/CMakeLists.txt` still requests the Bluetooth permission for
  it. **Kept deliberately**: mobile is a real target and this is what it needs,
  so the gap is a missing bridge message rather than dead code. Whoever wires it
  up adds a `sound`-style message to `WebUi` and a control that only shows on a
  platform that has the sheet.

- **`VoicingCollector` and `NoteInputSource::inputName()` are exercised only by
  tests.** Grepped across `modules`, `app`, `web/src` and `tools`: no production
  caller for either. **Kept deliberately** - `README.md` sells the note-input
  abstraction as part of the engine's remit and the architecture anticipates an
  AUv3/VST3 target, so their shape is the point. `NoteInputSource` and
  `NoteInputListener` themselves are live (`MidiDeviceInput` is a source,
  `WebUi::DeviceRelay` a listener); it is these two that nothing outside the
  tests touches. Noted so the next audit does not re-derive it.

- ~~**`assets/pdf.js-LICENSE` is not compiled into the app binary.**~~ Made:
  Apache 2.0 asks the licence to travel with the thing it covers, so the sixth
  file in `assets/` joins the other five in `app/CMakeLists.txt` and `WebUi`
  lays it down beside the two scripts. Verified by running the app and looking
  in the folder it writes: 10,174 bytes of licence next to 1.4MB of pdf.js.

- ~~**`pages.yml` pins a literal branch name.**~~ Gone: the deploy gate asks
  `github.event.repository.default_branch` instead, so there is no name to
  rename. It moved off the trigger at the same time, because the build it was
  gating is the only thing that checks the page.

- **The groove's fractions are starting points, not findings.** 0.6 for the
  fourth of five is arithmetic and 0.75 for a shuffle is notation, but 0.72 for
  a ballad and the 0.667->0.57 swing curve are a reading of one corpus plus a
  guess at the shape between its ends. The corpus is also **monophonic horn
  solos** (Weimar), not pianists. These are numbers to tune by ear against the
  band, and the smoke test is deliberately written so they can be: it asserts
  the *shape* - later than even, later still at half the tempo - and names no
  fraction of its own.

- **Nothing maps to funk, and laid-back sixteenths are not modelled.** A funk
  groove lays back on the sixteenth; `beatsIntoBar` bends only the eighth
  (tick 12), by design and since long before grooves existed. So "Funk" reads
  as even, which is what an even-eighth funk is and is not what a laid-back one
  is. Widening this means bending ticks 6 and 18 as well, which is a real
  change to a function four voices share - not a new catalogue entry.

- **A groove cannot be overridden, only implied.** It comes from the chart's
  style marking via `grooveForStyleWord`, so playing a tune with a feel its
  marking does not name means editing the marking. A picker would want a home,
  and `CLAUDE.md` is clear the top bar has none spare and the transport strip's
  row count must not depend on what is showing - `#bandPanel`, on the chart's
  row, is where it would go.

- **The downbeat lag is unbuilt, but its prerequisite now exists.** The
  research (Datseris et al.) finds soloists delaying downbeats slightly
  *relative to the rhythm section*, offbeats staying locked. It had nothing to
  be late against while `showMeALine` scheduled from a button press; In time,
  the line is now a voice the transport books beside the comp and the ride, so
  there is a section to sit behind. What is left is the lag itself - a small
  randomised delay applied to the line's on-beat notes at booking time, in
  `lineBar`, and to nothing else. The click and the band must stay where they
  are or there is no reference.

- **The quoting ratio is untuned by ear.** `lickShare` is how often a phrase
  reaches for a quote, and the research says in as many words that its 50-70%
  is a design suggestion to tune by ear. What the current numbers produce,
  measured over two hundred seeds on tunes each style is for: blues asking 70
  gets 64% of its notes from the catalogue, bebop asking 60 gets 39%, modal
  asking 25 gets 12%, pentatonic asking 45 gets 33%. Whether that *sounds* like
  the right amount of quoting is the one thing no assertion here settles - the
  same standing the groove's fractions and the placement weights have above.
  **Pentatonic's is the newest and the least argued**: it was zero while the
  style had nothing it could reach, and 45 is below the research's range because
  two figures is not a vocabulary rather than because anybody listened to it.

- **Two of the four new qualities are reachable on almost nothing.** L21 wants
  an augmented chord and L22 a minor-major, and a chart carrying either is rare
  - so the coverage is real (a test names which lick reaches which quality) and
  a player will meet those two far less often than L18 over a passing
  diminished. That is the harmony's fault rather than the catalogue's, and the
  thing not to do about it is tag them onto styles that would not play them.

- **`modal` and `pentatonic` have two licks each, which is still thin.**
  `pentatonic` had none it could reach at all until L20; it and L19 are what
  the style quotes now. A third figure for either would be worth more than a
  fourth for bebop, which has a dozen. What not to do is widen
  `pentatonic.longestPhrase` to admit L15 - that number is the style's phrasing
  and not a gate on the catalogue.

- **No lick is written in three.** Every figure's chords are counted in
  four-beat bars, so a waltz quotes nothing at all, in any style: a 3/4 chord
  run is 72 ticks and no lick's chord wants 72. Found while looking for a chart
  that fits nothing, which is a strange way to find it. Nothing is wrong with
  the matcher; the catalogue simply has no waltz in it, and the tunes worth
  having one for (Someday My Prince Will Come, Bluesette) are standards.

- **A bar with two chords is read against the first when there is no clock**,
  and that is the design rather than what is left of the bug above it. Which
  chord a note belongs to is a question about *where it fell*, and practising
  statically the shell cannot say - so the bar's first chord is used, which is
  what a single-chord target always did.

  What it costs: on `| C6 A7 |` with the transport off, a player outlining the
  A7 is still read against C6. In time they are read correctly. Closing it
  means letting a player say which chord of a bar they are on without a clock,
  and that is a **UI** question rather than an engine one - the bar is a single
  element on the chart, and the obvious answers (splitting the bar's click
  target, a chooser in the bar dialog) each cost something on a phone. Nobody
  has asked for it; it is written down so the asymmetry is a decision on the
  record rather than an oversight.

- **Nothing renders a lick's ornament.** `LickNote::ornament` is authored on
  L13's two crushes and carried through the catalogue, and no shell reads it:
  the page honours a quoted note's `length` but not its crush, so a blues
  crush currently sounds as a short note rather than as one impulse with a
  blue note leaning into it. Kept deliberately - the header already says the
  data is carried so it is not lossy and what a shell does with it is the
  shell's - and it is the smallest real feature left in the catalogue. The
  research is specific about how it should sound: the grace note and its
  target played "as a single musical and physical impulse".

- **L14 is missing, and needs B9 first.** Peterson's harmonised minor-blues run
  is two voices, and a `WrittenNote` has nowhere to put "struck with the one
  before". Reduced to its lower voice it is a descending scale fragment, and
  putting Oscar Peterson's name beside that is the false provenance the source
  weights exist to prevent. It is the smallest concrete reason to build B9.

- **B9's block-chord renderings are not built.** Locked hands (Shearing) and
  the Garland spread turn a written line into two hands, and `LineAnalyzer`
  already *reads* block chords in a line - `chordSoFar`, `LineChord`, the
  melody-note-leads rule - with nothing generating any. Closing that asymmetry
  needs `WrittenNote` to carry an attack, which is the same one-line change L14
  is waiting on.

- **The printed chart keeps a faint ring on the selected bar.** The print rules
  clear `.bar`'s background but not the `box-shadow` on `[aria-pressed="true"]`.
  Pre-existing and cosmetic.

---

## What the smoke test already encodes

Two sets of checks were added with the layout work, and they replace the
throwaway probes used to build it — so the numbers quoted in those commit
messages are reproducible without writing measuring scripts again.

- **The frame** — that the page itself does not scroll while the chart does,
  that the dock never covers a bar, and that the rolling bar keeps itself in
  view through a chorus. The last of these was checked with a negative control:
  with the `scrollIntoView` removed it fails and names the bar it lost.
- **The cheat sheet** — every section, in both modes, at a desktop and a phone
  size, reports no overflow. The body keeps `overflow-y: auto` as a safety valve
  for a browser with larger text; what the check asserts is that it never has to
  use it.

The narrow-layout scan at the end of the file is the safety net for all of this.
It scans `.top-bar`, `.top-bar-right`, `.transport-clock`, `.transport-take`,
`.chart-bar`, `.dock-actions`, `.dock-status` and `.feedback` at 390px. **Anything that moves
a control into a new container must add that container to the scan**, or the net
has a hole in it.

To prove the scan reaches a container, give one of its children `min-width`, not
`width`. Every container it scans is a flex row, so a `width: 900px` child is
simply shrunk back to fit and the deliberately-broken control is not broken at
all — which reads exactly like a hole in the scan and is not one. This cost a
round of head-scratching; `CLAUDE.md`'s note about a 900px control predates the
containers being flex.

- **The chart fills its zone** — at a size with room to spare the gaps have
  grown and the sheet reaches the dock; at a size without, the gaps are back to
  their base and the zone still scrolls, which is the half that says the
  justification knows when to do nothing. And a one-system tune is centred,
  which the gaps cannot do for it. That last one needs both halves asserted:
  even margins alone pass on a chart that was never touched, because the
  sheet's own padding is symmetric to begin with — it was written that way
  first and the negative control caught it.
- **What a reload keeps** — the settings coming back, *and* the chart and the
  take not coming back with them, which is the half a working-looking bug would
  hide. In its own browser context, because that is what owns the store. The
  loop-no-longer-fits case is reached through a shared link rather than by
  editing the chart, since the chart is deliberately not remembered and
  reloading always brings the twelve bars back — a four-bar tune in the address
  is the only way a different chart is on screen when the settings are read.
  Beside it, that a browser refusing `localStorage` outright still boots: every
  accessor is wrapped, and now that they are one pair a missing `try` would be
  silent everywhere at once.
- **The settings panel** — that the editor and *Restore original* still work
  now that they are buttons inside a panel rather than on a toolbar, and that
  each closes the panel it was pressed from. Three of the four chart tools had
  no check at all before they moved. Also that every panel opens onto the screen
  at 390px, **and** that nothing inside one is wider than it is. The second half is the
  one with teeth: a panel's own box can land perfectly while a row of four chart
  tools or a long select option hangs off its edge, and the narrow scan cannot
  see inside a panel that is shut while it runs.
- **The transport strip** — that the chart's top edge is the same number in
  every corner of mode × In time, at a laptop size and a phone one, **and in two
  typefaces**. The second face is the one that matters: it shipped broken past
  the first version of this check, because the reservation is a pixel count and
  was sized on a machine that could not reach Google Fonts. The taller face is
  forced with `ascent-override`/`descent-override` rather than by fetching a
  webfont, so it needs no network — a check that quietly passes when a CDN is
  unreachable is what let it through. Beside it, that each group really is the
  29px it reserves, which is the line that names the cause rather than the
  consequence. Beside that, that the tempo box is not narrower than the number
  in it — the one kind of overflow the narrow scan cannot see, since a box too
  small for its contents is the right width as far as its own rectangle is
  concerned.

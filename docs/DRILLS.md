# Drills

Practising a chord away from any chart: the app asks for one, you play it, it
says whether that was it. `CLAUDE.md` carries the rules; this carries the
reasoning and the measurements behind them.

---

## A drill names the shape, and that is not a convenience

"Play a Gm11" has no honest answer on its own. A Gm11 stacked in thirds from
the root spells the chord perfectly and is nine times in ten not how anybody
plays one; a shell is thin alone and exactly right under a bass player. So
whether a *voicing* is good is not a fact about the voicing — it is a fact
about the voicing **in a context**, and a drill's job is to supply one.

`Comping.h` says the same thing from the other end, about the root played
under a bass player:

> *Not a shape rule and not `VoicingAnalyzer`'s business: a rootless left hand
> and a shell voicing are both perfectly good comping, so the fault is not
> "wrong shape", it is **that is the bass player's note**.*

The app never calls a shape bad. It says something true for a stated reason in
a stated context. `DrillTask::shape` is not optional so that the promise is
kept by the type rather than by discipline.

## What a drill asks for

Required, for the chord asked and the shape asked:

- **The guide tones** — `ChordSymbol::guideTones()`.
- **The root**, exactly when the shape puts one underneath
  (`VoicingAnalyzer::expectsRoot`).
- **The fifth only when `essential`.** An altered fifth is the symbol's point;
  a natural one is never required, in either mode. The voicing builder itself
  treats the 5th as filler, which is the same judgment.
- **At least one tension the symbol names**, when it names any — *which* one is
  the voicing's business.
- **At least one of the symbol's *essential* tensions**, when it has any. A
  `G7♯9` with a natural 9th is a G9.
- **Nothing the symbol does not name**, in strict mode.

### Four wrong versions, and what killed each

The rule above is the fourth. Each earlier one died to a voicing somebody
played from memory in seconds, never to a sweep — which is the whole argument
for the counterexample list in `tests/DrillTests.cpp`.

1. **Every named tone must sound.** Rejected **54 of the 112** voicings
   `idiomaticVoicings` itself offers, with `rich` density as well as `plain`. A
   one-hand rootless voicing is three notes and a Gm11 has six: the shape
   cannot carry the symbol, so the demand was one no hand could meet.
2. **Fill the generator's slot patterns.** Rejected `B♭–F–C` over Gm11 —
   3–7–11, awkward and real — because no slot pattern has an 11th in it
   anywhere. The lesson: **the rule reads the symbol, never the generator.**
   Keeping it on the symbol also means the generator's blind spots limit what
   the app can *suggest* and never what it will *accept*.
3. **Guide tones always required.** Rejected `F C G B♭ E♭ G B♭` over Fm11,
   which has no A♭ — so it is exactly F9sus4, and Fm11 without its 3rd. It is
   also one of the commonest ways to voice an m11, because the 11th stands in
   for the 3rd. Now allowed by the looseness setting.

## One looseness setting, both directions

| | Strict (default) | Loose |
|---|---|---|
| Extra tensions — Gm11 on a Gm7 drill | rejected | **accepted** |
| A commonly-omitted note — no 3rd on an Fm11 | rejected, with the reason | **accepted**, with the reason |
| No 3rd on a **C11** | **fine** | fine |
| A Gm7 on a Gm11 drill | rejected | **still rejected** |
| A non-altered 5th absent | fine | fine |

The asymmetry is the point. *Commonly omitted* is a short, specific list; a
Gm7 on a Gm11 drill drops every tension the symbol names, which is the
symbol's content going missing rather than a convention.

Both modes say the same sentence — *"No 3rd, so on its own it reads as
F9sus4 — a common way to voice it, and the 3rd would settle it"* — and the
setting only decides whether it counts.

**The omission list is deliberately short**: the 5th always, the root per
shape, and the 3rd where a natural 11th stands in for it. A `♯11` does not
count — it colours the chord rather than replacing the 3rd.

**That last one splits on the third's quality, and it took research plus a
voicing to get right.** A major 3rd under a natural 11th is a **minor 9th**,
the harshest clash in the vocabulary — so on a dominant 11th the 3rd is not
required in *either* setting. A minor 3rd under the same 11th is a whole tone,
which is mild, so on an m11 dropping it is taste and stays behind the looseness
box. `ChordSymbol::eleventhStandsInForTheThird()` is the one copy of that rule,
and its third condition is the one that is easy to miss: the chord needs a
**seventh**, because `add11` parses to the same extension as `11` and a
`Cadd11` is a triad whose 3rd is exactly what was asked for.

Both halves require the **11th to have actually sounded**. Without that,
excusing the 3rd on a `C11` passes a plain C9 — `B♭ D G` — since the ♭7 is
there and the 9th satisfies the tension check, and nothing notices the chord's
own 11th was never played. *The 11 takes the 3rd's place* has to mean the 11 is
there.

For what else is commonly omitted, per quality, see
[`research/OMISSION.md`](research/OMISSION.md) — and the bar it has to clear
before it reaches the engine. The list still grows by counterexample; the
research tells you where to look for one.

---

## Looking voicings up versus searching for them

`idiomaticVoicings` is a **whitelist** of about a dozen slot patterns, each
filled from `{root, 3, 5, 7, 9, 13}`. Measured for Fm11 across 6 shapes × 2
densities × 49 anchors: **1,176 voicings that collapse to 24 distinct shapes**,
11 of them inside a tenth. 98% of the output is one shape moved to another
register. And `grep eleventh` over the builder finds nothing — **no pattern has
an 11th slot**, so it can never offer an Fm11 containing the tone it is named
for.

`voicingsWithin` enumerates and filters instead. The two are not rivals:
`idiomaticVoicings` stays the short curated answer to *"show me one"*, and the
search answers *"show me the options"* and tells a drill whether its task can
be played at all.

### The funnel

Fm11, two hands, 3–7 notes, a tenth per hand:

| Filter | Shapes accepted |
|---|---|
| The facts alone — every note in the chord, guide tones present, fits the hands, nothing muddy low down | **28,043** |
| + no doublings | 2,305 |
| + no hole over an octave inside a hand | 28,012 |
| + a guide tone underneath, for rootless shapes | 24,007 |
| **All three** | **2,001** |

One hand, 3–5 notes, a tenth: **499 → 214**.

Two things this settles:

- **Rules were never the coverage limit.** They accept thousands where the
  whitelist offers 24. Nothing was asking them.
- **Pruning works and does not finish.** Fourteenfold from the quality bars,
  and 2,001 is still not the few hundred a player would use. Doublings are the
  one big lever; the other two barely move on their own.

### Where rules stop

**Ranking.** The first version of the cost function rewarded a *fuller*
voicing, and the measurement put five-note close-position stacks at the top of
the list — precisely the voicing a pianist avoids. It now penalises a voicing
stacked entirely in thirds, which is the single piece of taste in the file, and
the top of the list became real voicings including the textbook 3–7–9 rootless.

That is as far as this should go. **Ranking by what players actually play is
frequency, and frequency is data, not a rule.** More heuristics piled up here
would be guesses wearing a number — the same trap `docs/HANDOFF.md` records
about the groove fractions being "starting points, not findings".

So the order is: heuristics to prune, then a **named catalogue** of attributed
voicings on the `LickCatalogue` pattern, and a statistical corpus only if that
proves thin. A corpus's cost is not code but sourcing and provenance, and this
repository has been bitten once already: `assets/README.md` records the `.wav`
samples as "the one part of this repository you have no licence for".

### The catalogue, and why it is short

`VoicingCatalogue.h` is that second step and it holds **nine** entries, not
the thirty to fifty the plan guessed at. That is the honest state rather than a
placeholder: the bar for an entry is a source somebody can go and check, and an
entry nobody can check does not go in. It grows one verified entry at a time,
the same way the list of commonly-omitted notes above starts at three.

What is in it: the six **rootless A and B forms** over minor, dominant and
major (3-5-7-9 and its rotation, catalogued in Mark Levine's *The Jazz Piano
Book* and taught as Bill Evans' voicings) — four notes with the 5th in, which
is what makes them different from anything `idiomaticVoicings` builds, since
its rootless base shapes are the three-note 3-7-9 and 7-3-13. Then **the So
What chord** (Bill Evans, answering the head on *Kind of Blue*): three perfect
fourths with a major third on top. And **Kenny Barron's minor**: two stacked
fifths in each hand a semitone apart, root-5-9 under b3-b7-11.

Three things about how it is held:

- **A voicing is a quality and offsets from the root**, plus the register —
  the same way the personal library holds one, because offsets transpose and
  the register is part of the shape. The quality is *derived* from an example
  symbol (`writtenFor`) rather than stated twice, so there is one source of
  truth and the cross-check has a real chord to test against rather than a
  family.
- **A named voicing leads a hint, and is not exempt from the rule.** It goes
  through the same `meets` as a searched one, so the rootless A form — which
  sounds a 9th — leads on a Gm11 and is not offered for a strict Dm7 drill. A
  catalogue that led regardless would be the app handing over a voicing and
  then marking it wrong. The test for the travel ranking failed the moment the
  catalogue landed, which is how that got stated: a named voicing is not
  reordered by where the hand is, because it leads for what it is.
- **An entry can be a loose-mode voicing, and the ninth one is.** The maj7 a
  whole step below the root — root, 5, ♭7, 9, 11, 13, what a chart writes as
  `B♭maj7/C` — is the voicing for a chord nobody plays the 3rd of. But a `C11`
  symbol does not name the 13th, so a *strict* drill withholds it exactly as it
  withholds the player's own version of the same shape. It reaches a player
  through the looseness switch, which is the `meets` filter being right rather
  than a gap. Matched on quality it is offered for every dominant chord until
  the rule has its say; on a `C7` or a `C13`, which name neither tone it leans
  on, nothing survives.
  One consequence worth knowing: the identical notes come back as an *unnamed*
  searched hint on a `C13sus4`, because the catalogue matches on quality and
  that chord is suspended. The credit does not follow the sound across a
  quality boundary.
- **The So What chord is filed by what it spells, not by what it is played
  over.** `E A D G B` is heard over a D minor chord on the record and spells an
  Em11 from its own bottom note. That is exactly the F9sus4-or-Fm11 ambiguity
  `ChordIdentifier` faces, and filing by what the notes say is this
  catalogue's way of not guessing.

**Not a neural network**, for the reason `docs/DECISIONS.md` gives about the
reharmoniser: it replaces rules that each carry their own explanation with a
number that carries none, which is a bad trade in a teaching app. Everything a
drill *grades* is decidable — set membership over pitch classes — so a model
there would be slower, unexplainable, and occasionally wrong about something
definitionally true.

## How far the hand stretches is a fact about the player

The engine used to assert a hand. `VoicingAnalyzer::classify` had two
boundaries — a span over 14 semitones means "not one hand" for a rootless
voicing, over 19 for a rooted one — and both were the same question asked in
two contexts about a hand nobody had measured. Four notes spanning fifteen
semitones are a comfortable left hand for one pianist and a two-handed voicing
for another, so *"that is two hands"* was a verdict delivered on somebody
else's behalf.

So a reach in semitones is a setting: `oneHandByDefault`, a 9th, which is what
the engine always assumed. It is **one** constant for three fields —
`VoicingAnalyzer::Options`, a `DrillTask`, and `VoicingSearch`, which had the
field already and defaulted to a tenth on its own. Two defaults for the same
hand is the drift this is meant to avoid, so the search now shares the
constant and the funnel measurement states its tenth out loud instead of
inheriting it.

Three things it deliberately does not do.

- **The five semitones between the two boundaries are inherited, not
  re-derived.** A rooted voicing naturally spans further than a rootless one,
  because the root sits under the chord rather than in it, so the point where
  root position becomes *spread* was always further out than the point where a
  left hand becomes two hands. The gap moves with the reach; nothing here
  claims to have measured it afresh.

  **Its limit was measured afterwards, and is the one thing here that did
  move.** The allowance is *one root's* worth of slack, so it has no claim on a
  fifth and sixth note: nobody holds six notes across 21 semitones in one hand
  at any declared reach. Left applying at every note count, the dominant-11
  voicing `E♭ B♭ D♭ F A♭ C` read as a solo voicing for a declared 9th and as
  **root position** for a declared 10th — the bigger hand giving the more
  compact verdict, which is the tell. So the solo gate now opens on either the
  allowance *or* five notes past the hand itself, and `E♭ B♭ D♭ F A♭ C` reads as
  solo at every reach below its own span. Swept over the generated table at nine
  reaches it regresses nothing: identical at 10, 12, 14, 15, 16, 17 and 18, and
  at 20 and 24 it removes 4 and 72 voicings that were offered as solo and read
  back as root position.

  **The limit is applied at that gate and nowhere else by analogy**, which is
  the part worth keeping straight. The same argument would also say a five-note
  voicing wider than the hand has stopped being *root position* — but applied
  there too it turned 14 of the generator's own rich root-position voicings into
  spread voicings for a declared octave, which is the app marking its own
  examples wrong. So a five-note voicing past the hand reads as solo when it has
  the solo *shape* (a left-hand pair, then a leap) and still as root position
  when it does not. The leap was always what told those two apart.
- **`Voicing.cpp`'s `twoHandedReach = 24` is left alone.** Its own comment says
  what it is: how far above its anchor a two-handed voicing reaches, used to
  widen the comping anchor sweep. That is a two-handed **layout width**,
  bounded by where a player puts their hands rather than by how far one hand
  stretches, and scaling it with hand size would change what the band plays on
  the strength of a guess.

  **`idiomaticVoicings` taking a reach did not breach this**, which is worth
  saying because it looks as though it might. The parameter defaults to the
  hand the engine has always assumed and the unseeded `compingVoicing` passes
  none, so what a comper plays is unchanged — checked note for note across
  eight chords, `G+` and the altered dominants included. The seeded overload
  costs 5.7% more (1.27 ms against 1.20 ms on this host, measured both sides):
  one extra `classify` per generated voicing, which is what asking the analyser
  instead of copying its rule costs.
- **`classify` takes the reach as a defaulted argument**, so the callers with
  no player in mind — the line analyser reading a block chord inside a solo,
  and the tests — read exactly as they did. A negative control asserts that:
  over every voicing `idiomaticVoicings` offers for seven symbols in four
  shapes, a call naming no hand classifies identically to one naming the
  default.

### Where the reach reaches, and why it could not stop at the drills

It started here because this is where it also decides whether a task is *set*,
and for a while the chart's reading was still given for the 9th the engine
assumes — the same page saying "that is two hands" about your hands in one
frame and about an assumed hand in the other. `analyseVoicing` takes a reach
now, clamped by the `reachFrom` that moved to `Wire.h` when it got its second
caller: a hand is one thing whichever frame is asking, and two copies of that
clamp is how a declared tenth comes to mean two different things.

**What that could not be is only a parameter**, which is the part worth
reading before touching it. `matchesStyle` is strict `classify` equality
against the shape being practised, and chord practice's examples come from the
same generator — so passing the reach in alone marked **15 of the 436 voicings
`idiomaticVoicings` offers** as the wrong shape at a declared 10th and **31 at
a 12th**, all but one of them a two-handed rootless voicing read as a one-hand
one, which for a tenth it honestly is. That is the app offering a voicing and
then marking it wrong.

The drill frame never had that at any reach, and **not** for the reason it
first appears: `meets` ends in the same `classify (…) == task.shape`
comparison. What saves it is that `readDrill` *filters* its examples through
`meets` before showing them. `analyse` generated chord practice's at the same
line and handed them over unfiltered.

So the generator took the reach too, and the shapes whose names are about hands
are spaced until they read back as themselves for the hand asked about —
`spacedForTheHand`, which **asks `classify` rather than repeating its
arithmetic**, for the reason `scaleMaskFor` asks the suggester: a generator
holding its own copy of the analyser's rule is one that can disagree with it,
and these two disagreeing is the failure the whole mechanism exists to prevent.
It lifts one semitone at a time rather than computing a distance, because
`stack` rounds each note up to the next of its pitch class, so raising the floor
by five can move the stack by nothing and then by an octave. `analyse` filters
what it offers by the comparison that produces the verdict as well, which is
what makes the promise impossible to break rather than merely kept.

Swept at every reach the picker offers: **0 of 436 misread and 0 marked the
wrong shape**, against 15 and 31 before. Below a declared 12 the sweep still
misreads 23, and that is not the generator's to fix — a rootless 3-7-9 cannot
be made narrower than the chord's own notes, so a hand too small for a shape is
answered by `canBePlayed` not setting the task. 12 is the smallest the picker
offers.

**The page had to feature-detect this on the data**, because `analyseVoicing`'s
name did not change and the boot check tests only that a call exists. Nothing
*vanishes* against a stale engine here — the reading is simply reach-blind, as
it always was — so what needed checking was the claim the reach note makes.
`askWhetherTheChartReadsYourReach` sends one voicing whose shape alone cannot
settle it, picked from the side of the default your reach is on, and the note
withdraws the claim rather than softening it when the engine answers for a 9th.
One call, only when your reach is not 14, because at 14 there is nothing to
tell apart.

### What it buys, measured

The first payoff is that **a drill nobody with that hand can play is not
offered** — `canBePlayed`, which asks `anyVoicingWithin` whether some voicing
inside the reach meets the task, and stops at the first one it finds. The
search runs there with its three quality bars **down**: *"nothing pretty fits"*
and *"nothing fits"* are different answers, and only the second should hide an
exercise.

Sweeping the reach over the three sets written so far:

| reach (semitones) | 3 | 4 | 5 | 6 | 7 | … | 16 |
|---|---|---|---|---|---|---|---|
| Rootless ii-V-I (12 tasks) | 0 | 0 | 0 | 4 | 12 | | 12 |
| Minor 11ths (4) | 0 | 0 | 4 | 4 | 4 | | 4 |
| Altered dominants, two hands (8) | 8 | 8 | 8 | 8 | 8 | | 8 |
| Dominant 11ths (4) | 4 | 4 | 4 | 4 | 4 | | 4 |

Two rows read as odd and are not. The minor 11ths survive a smaller hand than
the ii-V-I does, because `B♭–F–C` over Gm11 fits inside a fifth while a
rootless Dm7's guide tones sit further apart. And the two-handed set survives
everything, because with two hands each half only has to hold two notes — the
reach is a *one-hand* span, and splitting a voicing at its widest gap is
exactly what two hands do.

The dominant 11ths join the two-handed row for the same reason: a solo voicing
puts a pair in each hand, so each half only has to hold two or three notes.
Measured at 12, 14, 16 and 19 as well — four of four at every one.

**And the row above 19 is where one of them was hiding.** The dominant 11ths
were three of four, not four, from a declared 21 up: `B♭11` alone dropped out,
because the five-semitone allowance let `classify` read the only voicing that
satisfied it as root position once the hand was wide enough, so the task went
from possible to impossible as the hand grew. 19 is the
largest the picker offers and `reachFrom` clamps to 24, so a number the page
cannot produce but the wire accepts went unmeasured. The fix above retired it,
and the invariant that would have caught it is now in `DrillTests`: **a bigger
hand never takes a task away from a smaller one.** It is stated as a relation
rather than a count on purpose — "every task is possible" is false at a declared
fourth and should be, because a hand too small for a shape is answered by not
setting the task at all. Only the other direction is ever wrong.

**And the honest conclusion: on today's catalogue the filter hides nothing.**
Every task is playable from seven semitones up, so every real hand can play
all of them. A test asserts exactly that, which is better than a filter nobody
can tell is wired up. It is here for the catalogue to come, and the second
payoff arrives immediately regardless: a drill's *verdict* now follows the
hand. `B♭ D F A` over Gm11 is a rootless left hand asked of a player who can
span eleven semitones and the wrong shape asked of one who cannot.

## A frame, not a third mode

The drills are a second middle of the same page. `state.mode` is still
`chords` or `solo` and both of those are about a chart — *what would you play
over this bar*. A drill has no chart in it at all, so it is `state.frame`
instead, and what that buys is that almost nothing about it is new: the top
bar, the keyboard, the held notes, the sustain pedal, the computer keys, the
engine funnel and the dock are the ones chord practice already uses. A drill
attempt arrives through `analyseVoicing`, which branches once at its top, and
*Show me one* is the dock's own button with the same meaning it always had.

The switch sits on `.chart-bar`, the row above the chart, for the reason
`CLAUDE.md` gives about that row: the top bar has no labelled control spare —
measured at 38px of chart for one at 1024px — and this row exists either way.
It **stays visible in the drill frame**, which is what makes one switch enough;
a drill-only copy of it would be the second implementation of a screen the
architecture forbids.

**The row is only free if what you put in it is not the tallest thing there.**
A `.mode-switch` at stock size is 29px against a row of 26, so the frame switch
cost 3px of chart at *every* width until it was sized to fit inside the row.
That is measured in `web/smoke-test.mjs` at 390, 900, 1024 and 1440, exactly as
the two panels on the same row are, and it is now zero at all four.

The head is **borrowed rather than hidden**: in the drill frame it names the
drill set and how far through it you are, and the tune's own head is kept and
handed back on the way out. Hiding it would have shortened the top bar, which
is height the chart would then have to lose again on the way back.

What is remembered: the reach, the looseness and which set was up — how the
room is set up. What is not: where you got to in a set. That is work, and a set
coming back open at chord nine of twelve would be the page remembering a
session rather than a preference.

## The other question: two chords, and the way across

The frame asks for a chord and a shape. `Transitions.h` is the other thing a
drill can ask — *get from `Gm11` to `Fm11`* — and it is in the drill frame
rather than in chord practice because it has no chart in it either.

**Five of its devices already existed and could not be reached.** They were
inline in `Reharmonizer::substitutionsFor`, inside its `next != nullptr` block,
keyed off `next->root()`, and the only way to ask for one was to build a
`Chart` and name a measure. Line 495's `isMajorish (*next)` — the predicate
that stops a backdoor being offered into a minor chord — is the research's own
rule, in this engine the whole time. So most of this was making
target-anchored rules addressable.

**The finding that shaped the file: most inserts never look at the first
chord.** `docs/research/TRANSITIONS.md` part two puts it as *"most single-chord
inserts are pinned to the target and ignore the first chord"*, and it holds for
fifteen of the seventeen devices. The honest name for most of what
`transitionsBetween` does is *approaches to the target*. Only two spell a chord
out of `from` at all: the diminished passing chord, whose predicate is a whole
tone between the roots, and the augmented line, whose whole point is a bass
that does not move. The guard that stops a V being offered in front of a chord
that already is one reads `from` too, but it is a guard rather than a device.

**The counts in this file are `TransitionTests`' sweep, not a reading of the
source**, because they have gone stale twice: both this paragraph and the
segmentation one below said "ten devices" for a while after gospel's five had
made it fifteen. The sweep is the only thing that knows.

**That guard was the one real bug, and a test caught it.** It compared roots
only, so it suppressed `G7` in front of `Gm11 → Cmaj7` — where Gm11, G7,
Cmaj7 is an ordinary move and one of the first things to show a player. It
compares root *and* quality now. The reharmoniser's own version is root-only,
which is defensible there because the bar's chord is the one being replaced;
here both chords stay.

**And `common` survives every style filter**, which cost a measurement to
notice. `ReharmStyle::common` means *belongs to no particular vocabulary, offer
it whatever was asked for*, and `Reharmonizer.cpp` has always filtered that
way. Filtering it out instead took the plain V out of the bebop set, so
`Dm7 → Cmaj7` led with a tritone ii-V and never mentioned G7 at all. Two tests
pin both halves: the plainest device survives every filter, and nothing from
another vocabulary gets through.

### Two things in here are stronger than the rest

**The diminished partition theorem**, as `diminishedRelationTo`. The three
diminished-seventh collections are the residue classes mod 3, so for any target
root `T` the notes `T−1`, `T` and `T+1` are three consecutive residues and fall
one into each. Every diminished seventh therefore has **exactly one** relation
to any target: leading-tone, common-tone, or upper neighbour. Checked
exhaustively over all 144 pairs, because that is the only honest way to hold a
claim of the form *exactly one, always*. It closes the gap the one primary
source in that research reported unsolved — Pardo & Birmingham's stepwise rule
leaves a four-way tie for a chord that does not resolve by step, the
common-tone diminished being their example.

**The altered dominant into a minor target**, which is the project owner's own
answer to `Gm11 → Fm11` and the only device here backed by a voicing somebody
plays. The test measures the reason rather than trusting it: four of
`C7♯9♯5`'s five notes are already tones of `Fm11`, because the alterations are
chosen *as* the target's notes — the ♯5 is its ♭3 and the ♯9 is its ♭7. A ♭9
would be the target's ♭6, which a minor 11th does not contain. Minor targets
only, so the narrow structural claim is encoded and gospel pedagogy's much
broader *"altered dominants resolve to minor chords"* is not, since altered
dominants into major tonics are everywhere in bebop.

### Marking it: a naming, never a score

`recogniseTransition` names what was played in the gap, and three things about
it are rules rather than choices.

**It returns every survivor and never one.** Part three of the research proves
the collision is unavoidable: the 3rd and ♭7 of the dominant a fifth above a
target are the same two pitch classes as those of the dominant a semitone above
it, **for every target**. Checked over all twelve. So `F B` into `Cmaj7` is the
V and its tritone substitute at once, and nothing about the target separates
them. What the app says then is the **function** — *a dominant into Cmaj7* —
and it lists what it cannot choose between. That is the one claim part three
licenses: *"your tool can name the function with confidence… it can name the
device only if a bass note was played."*

That function is a function and **not a family**, which cost a wrong test to
find out: the secondary dominant is tagged `dominantFunction` and the chromatic
approach dominant `passingChord`, so a shared-family test is false exactly where
the claim is most useful. `allLeadWithADominant` is derived from the inserts'
qualities instead, and a diminished seventh counts, because a rootless dominant
with a ♭9 is what it is.

**There is no number, and that is an existing invariant applied rather than a
new decision.** A number needs a standard the player chose; a style key is a
filter on a vocabulary and states nothing measurable, unlike a
`CompStyleDefinition` and its slots. So this is the same kind of thing as
`saysTheChord`, which is not a pass mark either. A test asserts the wire carries
no `score` and no `fit`.

**A near miss is offered only when nothing matched.** Part three supplied the
counterexample against its own rule: a voicing a semitone from one device is
often exactly another device — `G7` moved up a semitone is `A♭7`, a valid
tritone substitute of `D7`. Calling that "nearly right" would correct a player
who chose differently and correctly, which is the failure these invariants exist
to prevent. The guard is in `recogniseTransition` and asserted both ways.

### Segmenting it, without a clock

A transition is several chords and `analyseVoicing` reads one attack, so
something has to decide where one chord ended. Two findings made that much
cheaper than expected.

**Seven of the seventeen devices need no segmentation** — six insert a single
chord and one inserts nothing at all — and for those the voicing under the hands
*is* the gap. Eight insert two chords and two insert three.

**And the drill frame has no clock on purpose.** `applyFrame` stops the
transport and hides the strip on the way in, because *a drill is one question
with nothing counting* — so "do it In time and let the bars segment it" is not
available here, and reversing that would be reversing a decision whose reason
still holds: a pair is not a chart to roll through. A two-chord answer is
committed with a **press** (*Add this one and play another*) rather than a gap
heuristic, which is exact instead of tunable and works for every input — the
on-screen keys latch rather than releasing, so there is no release to read there
at all.

Either way the engine never learns any of it. It receives the voicings in order
as data, because segmenting a performance is a judgement about *when* and the
engine has no clock and must never get one.

**The reach and the strictness are hidden for a pair**, because neither reaches
the engine on either transition call. A control that does nothing is worse than
one that is missing.

**`TransitionSet` is a different type from `DrillTask`**, which is the same
call `readLinePlacement` made: four of `DrillTask`'s six fields would be dead
in a pair, and `tasksWithin` would filter pairs by a hand span that means
nothing to them — quietly dropping pairs anybody can play.

**And `substitutionsFor` asks this function rather than keeping its own copies**,
which it did until the merge. Five rules lived in both places — the secondary
dominant, the chromatic approach dominant, the chromatic ii-V, the backdoor ii-V
and the diminished passing chord — all keyed off the *next* chord's root, which
is what gave them away. The mapping back is exact rather than approximate:
nothing to insert is skipped, because replacing a bar with itself is not a
substitution; one chord splits the bar, the original keeping the first half; two
chords replace it, because three in one bar is more than it holds. That
reproduces all five old behaviours, which is why this was a merge and not a
rewrite.

It ran **both** ways: `Chromatic ii-V approach` came *from* the reharmoniser,
which had it when this file did not — easy to confuse with the tritone ii-V and
not the same chord, so both now sit beside each other with the difference
written down.

**Two gates widened, and one of them had never been pinned.** The chromatic
approach dominant gains its `♯11`, which this file always gave it and the inline
copy did not. And the backdoor was gated on *the bar being a dominant a fourth
below a major target*; it is now gated on *the target being major*, which is the
predicate about the device rather than about the bar — the `♭7` falls to the
target's 3rd whatever precedes it. The old test passed the merge untouched
because its negative case was a *minor* target, so it was only ever checking the
half that survived; the widened case is pinned now rather than left to be
noticed. A bar therefore gains five devices, which is the trade the merge makes
and the reason it needed asking about first.

## Gospel, the second vocabulary

Five devices, all from `docs/research/TRANSITIONS.md` — part one gives gospel the
longest style section in the file and part two names which of its moves is
irreducible. Every offset was checked against the research's own worked example
before it was written, and each comes out verbatim: `Bb/D C/E`, `Ddim7 Edim7`,
`F#dim7 C/G G7`, `Gm9 C7b9b13`.

**Four of the five are gated on the root interval**, which is what keeps them
out of bars they have nothing to say about. The two walk-ups want the bass
rising a fourth into the target; the sharp-four return wants a fourth above it.
Only the 2-5 and *suspend it, then alter it* are target-anchored.

**The walk-up is irreducible, and part two says so**: "needs at least three bass
steps", so one inverted triad is not a walk-up. That is why it is two inserts
rather than one and why it cannot be reduced the way the others can. It is also
the only device here that is a *bass* device, so its test pins the bass notes
rather than the roots — asserting the roots alone would pass a voicing that
walks nowhere.

**Gospel's 2-5 is a separate rule from bebop's ii-V, and that is not
duplication.** The project owner's call was a named rule per vocabulary rather
than one rule retagged, and the research is what makes it honest: bebop's is a
plain `Gm7 C7`, gospel's is `Gm9 C7b9b13`. Same two roots, different chords —
the relationship `Tritone ii-V` and `Chromatic ii-V approach` already have. A
test asserts the roots match and the chords do not, which is what would catch a
later attempt to merge them.

**Three tags were wrong first time and the tests caught all three.** *Suspend
it, then alter it* was `extension`, which is the **first** family in the enum
and means "same chord, richer colour" — a pair of inserted chords is neither, so
it led every pair and won every recognition tie. And both it and the 2-5 were
`safe`, when `advanced` is the enum's own word for "tritone subs, **altered
dominants**, chromatic approaches" and both carry a dominant with two
alterations. Three failures, one cause, and the sort order was right all along.

### The sixth device, and what had to be fixed before it could exist

The **augmented line cliché** — `C → C+ → C6 → C7 → F`, the 5th climbing
`G–G♯–A–B♭` over a bass that never moves — belongs in that list and was absent
for a reason that had nothing to do with gospel: **the voicing generator could
not voice an augmented triad.** `idiomaticVoicings (G+, rootlessLeftHand)`
offered `B3 E4 A4`, and that E is in neither G augmented nor the whole-tone
scale, so the round trip rejected the device exactly as it should — the app
would have been offering a move it could not read back. A correctly played
`G B E♭` always scored 100, so nothing was ever wrong with the reading.

**What the fix turned out to be is not what the absence note predicted**, and
the difference is the lesson. The note blamed `seventhOf` returning 9 for a
chord with no seventh and proposed that every shape honour `hasASeventhSlot`.
Measured, that was both too narrow and too blunt. Too narrow because the sweep
found **four** chords failing, not one — `C+`, `C7♯9`, `C7♭5` and `Cm7♭9`, 162
of 2088 offered voicings — with a single cause: the generator picked its tensions from
the symbol's extensions and never asked the scale the analyser judges them
against. Too blunt because `hasASeventhSlot`'s own doc comment *defends* the
colour a blanket guard would strip, the rootless 3-6-9 over a bare C being
ordinary pianism.

So the rule is **a tension takes the form the chord's own scale has**, which
leaves the bare C alone — C Ionian holds both its A and its D, so the 3-6-9 is
untouched — and empties the upper slot for a `C+`, whose whole-tone scale holds
the 9th but has no 6th at all, so it comes back `E A♭ D` rather than `E A D`.
On the altered dominants it gives the voicing a pianist actually plays: `B♭ E A♭`
over a C7♯9 rather than `B♭ E A`.
Only "returning 8 is not the fix" survived from the original note, and it is
still true — it duplicates the ♯5, and `C+` root position came out twenty-eight
semitones wide and misclassified as a *solo* voicing. The trap is now written
into `upperSlotOf`'s comment rather than into a doc nobody reads first.

**The device is one of only two in `Transitions.cpp` built from `from`.** The
other fifteen are anchored on the target, because that is what most of them key
on; this one cannot be, since the whole figure sits on the chord you are leaving
and what makes it a *line* is that its root does not move. It is gated on the root
rising a fourth, like gospel's other four, and additionally on `from` being
majorish — the line starts by raising a major triad's fifth, and a minor or
dominant chord has no such fifth to raise. Its family is `passingChord` and
**not** `bassMotion`, which it sits beside and reads like: that family means
"same harmony, different note underneath", and here the bass is the one thing
that stays.

## The third question: a scale, and the order it is in

A voicing is one attack and a transition is two or three. A scale is seven to
fifteen **single** notes, which makes it the first thing this engine has had to
read as a *sequence* — nothing here compared a played run of single notes
against an expected one before `ScalePractice.h`. `recogniseTransition` matches
an ordered run of *voicings*; `LineAnalyzer` is purely descriptive and holds no
expected note at all; `readLinePlacement` reads a line against a style rather
than against a target. The only ordered note-by-note comparison in the
repository was the writer/reader round trip in `LineWriterTests.cpp`.

### A set of notes cannot mark a scale, and `modesOf` is the proof

The obvious reading is the wrong one. Ask whether the player touched the seven
pitch classes of D Dorian and nothing else, and **C Ionian passes**, and so does
A Aeolian, and so do the other four modes of C major: they are the same seven
pitch classes. The mode drill is the headline set, so the obvious reading fails
exactly where the feature is pointed.

The engine does not merely imply this, it is built on it. **`modesOf` is
implemented by mask equality** — finding a scale's modes *is* finding the other
definitions and tonics that share its mask. The operation that would have been
the way to mark a scale is the operation used to find the scales a mark has to
tell apart. `ScalePracticeTests` asserts both halves of that on D Dorian against
C Ionian, equal masks and different cycles, so the rejected design is recorded
where somebody would otherwise reintroduce it.

### Ordered, tonic-anchored, octave-blind

> The played pitch classes must follow the scale's own cycle **from its tonic**,
> and the attempt passes once every degree has been played.

Each of the three was chosen and each is load-bearing:

- **Ordered**, because the set cannot separate the modes.
- **Tonic-anchored**, which is that reason one step further: the modes share a
  *cycle* too, as rotations of it, so only where you started separates D Dorian
  from C Ionian.
- **Octave-blind**, because no fingering or register was ever asked for, and the
  rule is that a number needs a standard the player chose. The task names a
  scale; it does not name an octave. The same scale is the same scale wherever
  the hand is, and a drill that marked the register would be marking something
  nobody set.

**Measured, 348 distinct cycles from 29 definitions across 12 tonics, with no
collisions at all** — so a complete run always names exactly one scale. That is
the `diminishedRelationTo` precedent: a claim of the form *"always
distinguishable"* is only worth holding if it was checked exhaustively, and the
test is written to record the answer rather than to assert a wish. If a shape
is ever added that shares another's interval set, it will collide at every
tonic, the test will name both, and the reading already returns a list — so what
would change is the copy on the page, not the design.

One consequence is worth stating rather than discovering: **direction comes from
the cycle walk, not from pitch.** A player who plays D and then the E *below* it
is still ascending as far as this reading is concerned. That is the price of
octave-blindness and it is the right price.

### Diverged, keep going

The first version ended a run at the first wrong note, so the only way on was
*Clear*. For a seven-note mode that is tolerable; for a fourteen-note pentatonic
up and down it means starting the whole shape again over one fumbled finger. So:

> A played note that is not the one the cycle wants next is a **slip**: it is
> recorded and the cycle **does not advance**. The next right note carries on
> from where the cycle already was.

**And a slip never passes.** Those are one decision rather than two, and
together they are what holds the mode distinction without a special case
anywhere. Forgiving a wrong note *and* passing the run would let C major played
from C complete a D Dorian task — the opening C excused and the other six in
order — so a tolerant reader that still passed would have needed a rule
protecting the first note by hand. Withholding the accept instead means the
first note is an ordinary position and there is one rule for all of them.

That is why `played()` is the accept and **`complete` is not**: reaching the end
of the shape is worth telling a player and is not a performance of the scale.
The page says so and keeps the tick back.

| Task | Run | Reading |
|---|---|---|
| D Dorian | `D E F G F♯ A B C` | 7 of 7, 1 slip — not played |
| D Dorian | `C D E F G A B` | 6 of 7, 1 slip (C major from C) |
| D Dorian | `C D E F G A B C` | 7 of 7, 1 slip — **not** played |
| C Ionian | `D E F G A B C` | **1 of 7, 6 slips** |
| D Dorian | `D E F G A B C` | 7 of 7, clean — **played** |

**The narrowing is provably unchanged.** `couldBe` keeps the candidates tied for
the **fewest** slips, so while any candidate is still clean the survivors are
exactly what an elimination would have kept — tolerance only engages once
everything has slipped.

#### The count cascades, and aligning would be the wrong fix

Because the cycle holds, one raised degree slips more than once: `G A B C♯ D E F`
over G Mixolydian is **four** slips, not one, since C never arrives and every
note after it is also a note the cycle did not want. That reads badly as a
number, which is why the page leads with the **first** slip and what was wanted
there.

The obvious repair is an edit distance over the run, and it is wrong here.
Measured on both cases: alignment calls the raised degree one edit — and it also
calls **D Dorian's notes read against a C Ionian task one edit with the end of C
Ionian reached**, because omitting the leading C lets the other six line up.
That is the anchor sliding, which is the thing this whole reading exists to
prevent. A reading anchored on the tonic cannot be an alignment, so the cascade
is the price of the diagnosis and the count is not the thing to show.

#### Two leniencies, and they are different

An **immediate** repeated note is tolerated and costs nothing: `D D E E F` is a
finger bouncing, not a wrong note. A **slip** costs the tick. A note that repeats
later in the run is a slip, not a repeat — the free one is immediate and
deliberately nothing more.

#### Spelled by the scale, not by the reply

A note read against a scale is named by **the degree it displaced**, through
`Scale::spell`. Raise the 4th of C Ionian and the app says *F♯ is not in C
Ionian — F comes next*, because F was what the cycle wanted; a bare pitch class
spelled flat would call it G♭, which reads as a different degree.

This has to be relative. A blanket "spell a chromatic note sharp" gives ♯1 ♯2
♯4 ♯5 ♯6 over a major scale where the convention is ♭2 ♭3 ♯4 ♭6 ♭7 — right once
in five — and "always flat" gets the one case anybody actually meets wrong. The
same pitch class played where a G was wanted is G♭, not F♯, and that is the
point rather than an inconsistency.

An in-scale note is spelled by the scale too, so the 6th of F♯ Locrian natural
2 is `G♯` and not the `A♭` a pitch-class name gives it. The run readout uses
the same spelling as the sentence above it: the engine sends each scale note
beside the pitch class it belongs to, because guessing that order from `cycle`
would break the moment a task asks for a descending run.

**Where the spelling is still chosen rather than derived**, `noteNames` takes a
preference, and both shells give it `ChordSymbol::accidental()` — the field
`toString` already reads, rather than sniffing a '#' out of a display string. A
seven-note scale **ignores** the preference, since its letters are derived.

#### The eight scales that carry a letter pattern

A scale with more or fewer notes than letters has no arithmetic that settles
its spelling — minimising accidentals ties — so eight of them carry a pattern
in `scaleCatalogue()` saying which letter each degree takes. **A pattern, not a
list of names**, so one entry covers all twelve keys: bebop dorian's
`0 1 2 2 3 4 5 6` reads `C D E♭ E F G A B♭` from C and `D E F F♯ G A B C` from
D, the repeat moving with the key.

This is **content with a source**, on `VoicingCatalogue.h`'s terms, and the
catalogue carries the reasoning beside each entry. The pentatonics are
derivations rather than choices — the major without its fourth and seventh, the
natural minor without its second and sixth. Two were genuinely contested and
the project owner settled them: **bebop major's added note is a ♯5**
(`C D E F G G♯ A B`), **the blues scale's blue note a ♭5** (`C E♭ F G♭ G B♭`).
Both are pinned by name in a test.

**Whole tone has no pattern, and it is the one that shows why a pattern is not
always possible.** Six notes over seven letters leaves one unused, and which
one depends on the key, because a symmetric scale has no parent to inherit
degree names from. Measured, fixing it was worse in eight keys of twelve.

**Two guards** send a pattern back to plain names where the key outruns it: a
**double accidental**, and a **tonic** spelled less plainly than its pitch
allows. The second exists because the first alone made things worse — B bebop
major lost its `F𝄪` candidate and kept `C♭ D♭ E♭ F♭ G♭ G A♭ B♭`, a correct
spelling of a scale nobody would title that way.

The cost, kept visible: a pattern is consistent rather than idiomatic in remote
keys, so B♭ blues reads `B♭ D♭ E♭ F♭ F A♭`.

#### A slip knows whether it was even in the scale

`Scale::contains` — the one membership test there is — says whether the note is
in the scale at all, which is the difference between two different mistakes and
two different sentences: *F♯ is not in C Ionian* against *right notes, wrong
order — F comes before G*. Getting that wrong is not hypothetical: the first
draft of the page said "D is not C Ionian" about a D played first, and D is in C
Ionian. It was played in the wrong place, which is a different thing.

### Two prompts, one type

`ScaleTask` holds a scale **or** a chord, exactly one, and a test pins that: a
task with neither has no answer and a task with both has two. The two are
different skills. Naming the scale asks whether you know the shape; giving a
chord asks whether you can *find* it, and there **any** scale `ScaleSuggester`
offers passes, with the reading naming the one that came out. That is
`TransitionReading::couldBe`'s philosophy one domain over: several scales
genuinely fit a Dm7, and picking one for the player would be marking them
against a preference nobody stated.

Non-rooted pentatonics are off for a drill (`ScaleSuggester::with (false, n)`),
which is the one place this differs from the bar dialog reading the same chord.
"D minor pentatonic over Cmaj7" is a colour choice rather than the scale the
chord is asking for, and a drill that accepts fifteen answers teaches nothing.

### A separate type, for the reason `TransitionSet` gives

Of `DrillTask`'s five fields, a scale task would leave **four** dead: `shape`,
`anchorNote`, `reachSemitones` and `allowExtraExtensions` all describe a
simultaneity. `tasksWithin` would filter scales by a hand span that means
nothing for one note at a time, so the engine applies no reach to these sets and
reports no `outOfReach` for them — and the page hides *Your hands* and the
looseness setting, because a control that does nothing is worse than one that is
missing.

### One call, which is both the mark and the answer

`drillScaleAttempt` handed an **empty run** comes back with every acceptable
scale and `expectedNext` set to their tonics, which is exactly what *Show me
one* needs. So there is one export rather than two, and the scale the app shows
cannot drift from the one it marks against — the property `meets` has for
voicings, arrived at by having one endpoint rather than by keeping two in step.
`expectedCycle` is public for the same reason: the keys are lit in the order the
reading marks.

### The buffer, and why the page needed a new one

A scale is **struck**, not held, so it cannot be read from anything the page
already kept. Both candidates were checked and neither works:

- **`state.heldNotes` is sorted on every note**, which destroys the one thing
  this reading needs.
- **`midi.chord` is reset the moment everything is released**, so a non-legato
  scale on a MIDI keyboard never accumulates past one note — while the on-screen
  keys latch and would accumulate the lot. The two inputs would have behaved
  differently, which is the one thing the one-input-interface rule forbids.

So `drill.run` holds the notes in strike order, fed by `drillNotePlayed` — the
third sibling of `soloNotePlayed` and `compNotePlayed`, which exist for exactly
this reason.

### A bug this uncovered: the frame lost its notes to the clock

Routing the run turned up something already broken. `applyFrame` leaves In time
and the mode **exactly as the player set them** — a frame is somewhere you go and
come back from — but both input handlers tested `transport.inTime` and
`state.mode` *before* they tested the frame. With In time armed, every note
struck in the drill frame went to the comping evaluator and **the drill saw
nothing at all**; in solo mode it went to the line reader. A drill has no clock
and no band, so it cannot be the comp's note however the transport is set. The
frame is now asked first in both handlers, and the smoke test arms In time on
purpose, because the bug is invisible otherwise.

## Progressions: a field, not a type

`rootless-ii-v-i` was always a progression and nothing in the data said so, so a
shell could only offer "5 of 12" — which says nothing about the thing being
practised. `DrillSet::progressionLength` says how many consecutive tasks are one
progression, and the page names the progression's chords beside the one being
asked for.

**A field rather than a type, because the question has not changed.** It is
still *play this chord as this shape*, one chord at a time, marked exactly as
before. Where the question genuinely differs the type differs, and `ScaleTask`
in the same change is the evidence that the rule is still being kept.

**`tasksWithin` had to be taught about it, and the failure was silent.** It
dropped tasks one at a time, so one chord of a ii-V-I out of reach left a
two-chord progression behind and shifted every group after it: the page would
label the wrong chord and nothing would look broken. A progression is now kept
whole or dropped whole — a player who cannot reach the V cannot practise the
ii-V-I, and saying so is the honest answer. A test asserts the grouping divides
evenly at every reach a hand might have.

## Four calls, and what each refuses

`DrillApi.cpp` is the wire's fifth domain file. All three calls are stateless —
a drill's task is in the question and its verdict is settled by the notes, so
the solo take stays the one stateful corner of that API.

- **`drillSets (reach)`** — the catalogue, with the tasks that hand can play.
  Each set carries `outOfReach`, how many were dropped, so a shell can say why
  a set looks short instead of quietly showing less; a set whose every task was
  dropped still comes back, empty, because a menu wants to say *this is out of
  reach* rather than show nothing.
- **`drillAttempt (…)`** — one attempt. `met` is `spellsTheChord && isTheShape`
  and all three cross, because the halves fail for different reasons.
- **`drillHints (…)`** — what *Show me one* answers, searched rather than looked
  up, filtered through the same `meets` the attempt is marked by.
- **`drillTransitions (from, to, style)`** — the ways across a pair. Both chords
  are refused rather than defaulted, for the reason the shape is: *what goes
  between nothing and nothing* has no answer. An unknown style key **widens
  rather than empties**, so a newer page keeps working against an older engine —
  and "common" is not a key, because `ReharmStyle::common` is a tag on a rule
  rather than a row in `reharmStyles()`.

The transition **sets** ride on `drillSets`' own answer rather than getting a
call of their own, because that call answers *what can I practise* and these are
an answer to it. They are a separate array and not more `sets`, so no shell ever
reads a `shape` off something that has none.

The reach is **clamped rather than refused**, which is the opposite of what
`numberIn` does to a tick and right for the opposite reason: a tick of 900 is a
message that did not mean what it says, and a reach is a preference with no
wrong answer. Its floor is below any real hand, because clamping *upwards*
would hand somebody tasks their hand cannot do — a floor of 7 had quietly made
the honest "this set is out of reach" answer impossible to get, since 7 is also
where the rootless ii-V-I becomes playable.

The shape is the one input that **is** refused. "Play a Gm11" has no honest
answer on its own, so choosing a shape on the page's behalf would be the app
inventing the exercise it then marks.

## A related gap, written down rather than fixed

`ChordIdentifier::identify()` takes a voicing and **nothing else**. It is the
one place in the app that genuinely faces the F9sus4-or-Fm11 ambiguity, and it
resolves it context-free — which is why it names the quartal voicing F9sus4.
Whether `F C G B♭ E♭` is an Fm11 or an F9sus4 depends on what surrounds it: a
C7 before makes it a sus almost always, a Gm11 before or a B♭7alt after makes
it minor, a C7alt before is genuinely ambiguous.

Rules get first crack at it — *prefer the name that voice-leads best from the
previous chord*, which is `voiceLeadingCost` and already written. It does not
block drills, because **a drill always knows which chord it asked for**, so
function never has to be inferred. See `docs/HANDOFF.md`.

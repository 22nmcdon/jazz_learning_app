# Research: how two chords are joined

**What this file is.** Three research reports the project owner commissioned on
how a player gets from one chord to the next, kept here whole. They are
transcribed from the conversation in which they were delivered; if a discrepancy
ever matters, that conversation is the original.

- **Part one** is a style-by-style survey, delivered first and unprompted by any
  question of ours.
- **Part two** answers the gaps part one left, for a tool that is handed two
  chords and no key: the `Gm11 → Fm11` pair and six others, applicability as a
  predicate, one-chord against two-chord inserts, reversibility, and the
  common-practice tradition part one omitted entirely.
- **Part three** answers the inverse question — naming a device from the notes
  somebody played — which neither of the others addresses.

**What this file is not.** Authority. The bar for anything here reaching the
engine is in `CLAUDE.md`:

> A rule enters the engine when it is **structurally derivable** or **confirmed
> by a counterexample somebody played**. Research is evidence, not authority.

That bar is unusually easy to apply to parts two and three, and the reason is
worth stating: **most of what they claim is pitch-class arithmetic.** Part three
says so of itself — *"most of the collision analysis is pitch-class arithmetic
(grade e)… but no source I read enumerates these collisions as a set."* A claim
of that kind needs no provenance, because it can be checked. Several were, and
the results are below.

**Two of the six vocabularies act on it now, and the rest deliberately do not.**
This preface said "nothing acts on any of it yet" for as long as that was true,
and it stopped being true when the transition trainer shipped — bebop first,
then gospel, with the styles taken one at a time and each asked about first.
What is built from this file:

- **Part two's predicates**, as `transitionsBetween`'s seventeen devices —
  `Transitions.cpp` cites the report at each one, and the gospel section's
  **augmented line cliché** (§ *Chromatic approach chords and augmented passing
  chords*, and item 6 of its list) was the last of them to land. It arrived
  late because the engine could not voice an augmented triad, which is a bug
  this file predicted nothing about and `docs/DRILLS.md` records.
- **The diminished partition rule**, checked over all 144 pairs and kept as
  `diminishedRelationTo` — a theorem rather than a heuristic, which is what the
  bar above means by *structurally derivable*.
- **Part three's collision finding**, as `alsoSpells`: a measured 35 ties where
  two devices name the same notes, which is the set part three said no source
  enumerates.
- **The `suspended`/`minorMajor` gap** part two left, as `canBeApproached`.

What is **not** built, and is not merely unfinished: the four remaining hints —
*classical*, *traditional harmony*, *jazzy* and the one-chord/two-chord
split — because much of common-practice harmony turns out to be key-bound and a
drill has no key. That is the entry in the table below rather than a gap in the
research. Part three's wording for naming a device from a voicing is this
project's own invention, since part three found no published pedagogy for it;
the order it uses is a synthesis its own author graded as inference.

---

## What the three reports answered

The four gaps this file's first preface recorded, and where each was closed:

| Gap recorded against part one | Closed by | What the answer was |
|---|---|---|
| Common-practice harmony absent entirely, though *classical* and *traditional harmony* are two of the six hints the feature was specified with | Part two §6 | Answered, **and it cost the feature something**: much of common-practice harmony is key-bound by nature, so pivot-chord modulation, diatonic planing, diatonic fills, the Neapolitan's function and the 6-4's quality cannot be offered without a key. *Traditional harmony* is read as key-bound functional motion — the one reading that needs what a drill does not have |
| Every worked example a cadence onto a tonic; `Gm11 → Fm11` unaddressed | Part two §1–2 | Answered in full, with the owner's own `C7♯9♯5` evaluated and seven style answers for the pair — including **two plain negatives**, fusion having no native answer and common practice having no stable 11th chords |
| One chord against two never labelled | Part two §4 | Answered per style, with the minimum insert, the canonical two-chord form, what cannot reduce to one chord, and **how much musical time each needs** — which rules several devices out of a two-beat gap |
| Production-only; no account of recognising a device from what was played | Part three | Answered, and the headline is a limit rather than a method: **no published pedagogy exists for naming a device from a voicing without a key** |

Part two also answered the central ask that was not a gap — applicability as a
testable predicate — and added reversibility, which nobody had asked for.

---

## What is ready to enter the engine, having been checked rather than trusted

Four claims were verified here, by arithmetic, not by trusting the grade:

- **The diminished partition rule** (part three, Collision 13). The three
  diminished-seventh collections are the three residue classes mod 3, so for any
  target root `T` the notes `T−1`, `T`, `T+1` fall one into each. Therefore
  **every diminished seventh has exactly one relation to a given target**:
  contains `T−1` → the dominant family, contains `T` → common-tone, contains
  `T+1` → upper neighbour or descending passing. Checked exhaustively over all
  twelve targets and all three collections. Three lines of arithmetic, no
  sourcing needed, and it closes the gap the one grade-(a) source in either
  report reported as unsolved.
- **The V7 / subV7 shell identity is an involution.** The 3rd and ♭7 of the
  dominant a fifth above `T` are the same two pitch classes as the 3rd and ♭7 of
  the dominant a semitone above `T`, for **every** `T`. Checked over all twelve.
  So a rootless shell cannot be told apart by the target chord, ever — this is a
  proven limit, not a missing heuristic, and it applies to the most common device
  in the vocabulary.
- **The target-anchored predicate shape.** Part two's finding that most
  single-chord inserts ignore the first chord entirely —
  `(*, Q2, *)` plus a fixed offset from the target's root — is already how one
  rule in this engine works: `Reharmonizer.cpp` computes
  `secondaryDominantRoot = toPitchClass (next->root() + 7)` from the target
  alone. The research independently derived the shape of existing code.
- **The `C7♯9♯5` analysis**, including the respelling: hold the hands still and
  move the bass from C to G♭, and the same upper notes spell `G♭13♯11`. Verified,
  and it follows from the shared E/B♭ tritone.

## What must not enter the engine on this sourcing

The parts graded weakest are the parts that would need crediting rather than
deriving, which is the same split `OMISSION.md` recorded:

- **Fusion and neo-soul**, by both reports' own admission — fusion
  *"essentially all construction"*, neo-soul *"lesson blogs only"*. Neither may
  become an attributed catalogue entry on this evidence.
- **Everything attributed to Levine**, which is second-hand throughout part
  three, including the upper-structure count (five-plus-five against six, and
  unresolvable from what was read).
- **The disagreements that rest on forum posts**: the scope of the descending
  passing diminished (a 2005 forum post), what a sus chord is (a forum reader's
  report of Levine), whether ♭VII7 is a dominant or a minor-iv colour. Part
  three lists these as splits rather than resolving them, which is the right
  handling — they stay splits here too.

## Two things the checking turned up that no report raised

**The quality taxonomy does not cover this engine's.** Both reports work in six
quality families — maj, min, dom, hdim, dim7, aug. `ChordQuality` has **eight**,
and the two left over both matter. `suspended` is its own quality here rather
than a flavour of dominant, so every `(*, Q2, *)` predicate has an undefined
answer for a `C7sus4` or `G13sus4` target — and both reports lean on sus chords
repeatedly. `minorMajor` gets no predicate at all, while part two's own answer
for `Fmaj7 → Fm7` is `Fm(maj7)`. Any transcription of these predicates has to
settle both first.

**The shape a drill asks for already decides whether recognition is possible.**
`VoicingAnalyzer::expectsRoot` answers whether a shape puts a root underneath,
and part three establishes that the bass is what resolves most collisions. So a
transition task asking for a shape with a root is one the app can name; a
rootless one is one it mostly cannot. `DrillTask::shape` is not only about what
is being practised — for transitions it governs what the app is able to say back.

## Three corrections the research made to our own premises

The prompt that commissioned part three offered three collisions as examples.
**All three were wrong**, and part three corrected them with arithmetic that was
then checked here:

- **Rootless `G7♭9` is `B°7`, not `C♯°7`.** `G7♭9` minus its root is
  `B D F A♭`; `C♯°7` is `C♯ E G B♭`, which is rootless `A7♭9`. They are in
  different collections entirely and share no notes.
- **`Cm6` and `Am7♭5` are the same four pitch classes, and are therefore the
  same chord** — not "the same six". With the 9th and 11th added it is five.
- **`D♭7♯11` and `A♭m7/D♭` are different chords**, differing in F (the 3rd)
  against G♭ (the 4th). The genuine collision is the third-less
  `D♭ A♭ C♭ E♭`, which belongs to both.

Recorded because the point of this shelf is the distance between the document and
what we believed, and in this instance the document was right and we were not.

---
# Part one: how jazz styles move between two chords


Every jazz-derived style answers one question differently: how do you get from one chord to the next? Bebop answers with dominant-function substitution and guide-tone voice leading. Gospel fills the gap with bass-led passing chords. Bossa nova moves inner voices chromatically over a slow bass. Modal and fusion music swap function for color, moving whole voicing shapes (planing, slash chords, quartal stacks). Neo-soul layers gospel's passing-chord habits on top of modal stasis and a hip-hop sense of time. Learning the "two-chord transition" in each style mostly means learning which voice does the moving: the guide tones, the bass, an inner voice, or the whole hand-shape.

## TL;DR
- **Each style has its own engine for the move.** In swing/bebop, two guide tones (3rds and 7ths) move by half-step under ii–V–I logic, with tritone, backdoor and diminished substitutes. In gospel, a walking or chromatic bass carries a stream of passing chords into the target (I–IV is a classic). In Brazilian music, single inner voices slide by semitone while the bass descends. In modal, fusion and post-bop, entire voicing shapes are planed or re-based with slash chords, often with no functional pull at all.
- **The famous players are defined by which variable they move.** Bill Evans moves inner voices inside rootless A/B voicings. Herbie Hancock suspends function with 7sus chords and pedal points. McCoy Tyner strikes root-and-fifth, then answers with parallel fourths. Wayne Shorter gives roots priority over chord quality. Jobim writes descending chromatic voice leading. Robert Glasper re-spells functional chords as major-7 and minor-11 colors over a Dilla-inflected groove.
- **For a producer, the practical toolkit is a menu of ways to get from Dm7 to G7 to Cmaj7.** The table at the end gives one version per style. The best results come from picking one "mover" per passage (bass, inner voice, or shape) and keeping everything else still.

## Key Findings

1. **Bebop/swing transitions are about resolving tendency tones.** In a ii–V–I, the 7th of each chord falls a half step to become the 3rd of the next. Rootless voicings keep three of four voices fixed from ii to V. Tritone substitution works because a dominant and its tritone sub share the same 3rd and 7th. The backdoor (iv–♭VII7–I) is a modal-interchange alternative that Jerry Coker named.
2. **Gospel transitions are bass-first.** Walk-ups (1–2–3–4 with inverted triads), diminished walk-ups (I–♯i°7–ii–♯ii°7–iii), the "2-5 into the 4", and the shout-music chromatic bass (scale degrees 3–4–♯4–5–6–♭7–7–1) are the core of the vocabulary. Academic work by Will Boone (UNC, 2013), Braxton Shelley (Oxford UP, 2021) and Clifford Bond (Berklee, 2017) now documents these practices.
3. **Brazilian (Jobim) harmony is built from voice leading.** Chords change because one or two voices descend by half-step, and the bass often descends chromatically. Analysts describe "Corcovado" as Am6 moving to G♯°7, then Gm7, then C7, with two or three voices sinking by half-step at each step.
4. **Modal and post-bop players replaced function with color and root motion.** The "So What" voicing (three perfect fourths plus a major third) can be planed. Tyner's quartal language pairs a low root-fifth strike with a quartal stack in the middle register. Patricia Julien's dissertation describes Shorter as "granting functional primacy to chord roots over chord quality."
5. **Fusion pushed non-functional movement furthest.** Corea favors chromatic-mediant and ♯11-colored major-7 chords. Zawinul shifts harmony against static pedal riffs. Allan Holdsworth's progressions are explicitly non-functional and built from scales, with "keyboard-like" voicings.
6. **Neo-soul fuses gospel's passing chords with modal stasis and Dilla's time-feel.** Glasper's "Afro Blue" (Black Radio, 2012) recasts a 3/4 modal tune in 4/4 C minor over Abmaj7–Fm7–Ebmaj7–Dbmaj7–Cm7. The tonic is voiced as Cm11 with the third omitted.

## Details by Style

### 1. Swing / Bebop: Guide Tones, Substitutes, and Coltrane's Bridge to Post-Bop

**Guide-tone (shell) voice leading.** The skeleton of every bebop transition is the movement of 3rds and 7ths:

| Chord | 3rd | 7th | Motion into next chord |
|---|---|---|---|
| Dm7 | F | C | C falls to B (7th of ii becomes 3rd of V) |
| G7 | B | F | F falls to E (7th of V becomes 3rd of I); B holds |
| Cmaj7 | E | B | resolved |

Shell voicings in the left hand (root–3–7 or root–7–3) alternate so that one voice moves by half-step and the other holds. Every richer bebop voicing is built on this.

**Rootless A/B voicings.** Mark Levine's teaching, and the earlier Mehegan codification (1965, with an introduction by Bill Evans), describe two positions. The A position puts the 3rd on the bottom (3–5–7–9). The B position puts the 7th on the bottom (7–9–3–5, with the 13 replacing the 5 on dominants). A ii–V–I alternates them:
- **A-form path:** Dm9 (F–A–C–E) → G13 (F–A–B–E) → Cmaj9 (E–G–B–D). From ii to V only C moves, to B. Into I, three voices settle by step.
- **B-form path:** Dm9 (C–E–F–A) → G13 (B–E–F–A) → Cmaj9 (B–D–E–G).

**Tritone substitution.** G7 and D♭7 share the tritone B/F (C♭/F), so D♭7 can replace G7. The bass then slides by half step into the target: Dm7 → D♭7 → Cmaj7. A related move is the full tritone ii–V: Dm7 → A♭m7 → D♭7 → Cmaj7.

**Backdoor progression.** The progression iv7–♭VII7–I borrows from the parallel minor. Jerry Coker described it as "a cell made up of IV-7 and ♭VII7 chords, leading to I," and it is heard in standards such as "Stella by Starlight" and "Lady Bird." In C: Dm7 → Fm7 → B♭7 → Cmaj7. The best voice leading runs the ♭7 of B♭7 (A♭) down to G, the 5th of C, and the 5th of B♭7 (F) down to E, the 3rd of C.

**Passing diminished chords.** A °7 chord a half-step below the target acts as a rootless dominant (♭9). Two examples: Cmaj7 → C♯°7 → Dm7 → D♯°7 → Em7 (ascending), and Cmaj7 → C♯°7 → Dm7 → G7 → Cmaj7.

**Upper-structure triads over V.** Bebop and hard-bop pianists color the dominant with a triad over the tritone:
- A/G7 gives G13(♯11).
- E/G7 gives G13(♭9).
- E♭/G7 gives G7(♯9,♭13).
- D♭/G7 gives G7(♭9,♯11).

Moving from one upper structure to another (for example E♭/G7 → E/G7) creates a chromatic top-voice line over a single bass note.

**Coltrane changes as a bridge to post-bop.** Coltrane replaced the fifths-based ii–V–I with key centers a major third apart. The standard substitution over a four-bar ii–V–I in C turns Dm7 | G7 | C | C into **Dm7 E♭7 | A♭ B7 | E G7 | C**. "Giant Steps" and "Countdown" (a reharmonization of "Tune Up") are the canonical examples. The bridge of "Have You Met Miss Jones?" is often cited as a precedent. This marks the point where bebop transitions stop being local: the move from Dm7 to C becomes a tour of three tonal centers.

**Rhythm and feel.** Swing comping places the transition on anticipations (the "and" of 4). The new chord often arrives an eighth note early, so the voice leading happens ahead of the bass player's downbeat.

### 2. Gospel / Church Harmony: The Bass Leads, Passing Chords Fill

**The basic I→IV walk-up.** The classic 1–4 walk-up in C is **C → B♭/D → C/E → Fmaj7**. The bass rises through scale degrees 1–2–3–4 while the right hand plays inverted triads. Piano-ology's teaching describes the bass as "moving linearly up or down through the major scale" with the right hand "framed in repeating octaves with an inner voice." The walk-down simply reverses it: F → C/E → B♭/D → C.

**Diminished walk-ups.** The diminished walk-up puts a fully diminished chord on each passing bass note: **C → D°7 → E°7 → F**, or the chromatic version **C → C♯°7 → Dm7 → D♯°7 → C/E → F**. A teaching version in B♭ runs B♭ – B°7 | Cm7 – C♯°7 | Dm7 – G7 | Cm7 – F7 (I – ♯i°7 – ii7 – ♯ii°7 – iii7 – VI7 – ii7 – V7). Each diminished chord is "a dominant in disguise."

**The "2-5 into the 4".** Gospel players routinely tonicize IV with its own ii–V: **C → Gm7 → C7(♭9 or 13) → Fmaj7**. Hear and Play's Jermaine Griggs puts it this way: "the 2-5-1 chord progression to any tone of the scale provides you with passing chords to that tone." Clifford Bond's July 2017 Berklee Valencia study, "Harmonic and Compositional Tendencies in Contemporary Gospel Music," covers "five Contemporary Gospel artists/composers" (Kirk Franklin, Donnie McClurkin, Marvin Sapp, Fred Hammond, Hezekiah Walker). He found "the use of inversions" and harmonic walk-ups to be "an integral part of this music." For example, in Franklin's "He's Able" he identifies the I → I/3 walk-up through ♯ii°7 (in C: C → D♯°7 → C/E) and V7/vi → vi7 (E7 → Am7).

**Returning from IV to I.** Players use the ♯iv° passing chord: **F → F♯°7 → C/G → G7 → C**.

**Chromatic approach chords and augmented passing chords.** Gospel approaches almost any target from a half-step away, above or below, usually with a dominant or diminished quality: **C → E7(♯9)/G♯ → Am7**, or **C → D♭7 → C**. Augmented chords appear as rising inner-voice line clichés: **C → C+ → C6 → C7 → F**. In that sequence the 5th rises G–G♯–A–B♭ and makes I into V7/IV.

**Dominant tonic and upper structures.** Gospel I chords are often dominant 13ths rather than major 7ths. A JEN 2022 clinic on jazz-gospel harmony notes "I chord often dominant, 13th very common." The same clinic flags an upper-structure moment in Kirk Franklin's "Hero": "E13(♭9)… C♯ major triad over E7 chord." It also cites Andraé Crouch's "I Don't Know Why" for a "walk up from ii to I6/4."

**Shout music / "Holy Ghost" / praise break.** Will Boone's UNC dissertation (2013) describes the signature move. The "organist chromatically walks up the bass, scale degrees 3 – 4 – ♯4 – 5 – 6 – ♭7 – 7 – 1." He calls it "one of the most recognizable musical tropes in ecstatic African American worship," and during it congregants "burst into the vigorous dance known as 'shouting'" over "quick double-time rhythms." In C that bass is **E–F–F♯–G–A–B♭–B–C**, looping a blues-derived I7–IV7 (–V7) cycle.
- Teaching sources describe a "war cry" variant moving to the minor vi: in B♭, **B♭ → Gm6 → E♭ → B♭**.
- They also describe half-step modulations "for intensity."
- Commercial teaching sites put praise-break tempos at roughly 140 BPM and up, in cut time or 6/8. That figure comes from educators, not peer-reviewed work.

**Gospel reharmonization of a simple I→IV (C to F), from plain to "churchy":**
1. C → F (plain)
2. C → C/E → F (inversion walk-up)
3. C → B♭/D → C/E → F (classic walk-up)
4. C → C♯°7 → Dm7 → D♯°7 → C/E → F (diminished walk-up)
5. C13 → Gm9 → C7(♭9,♭13) → Fmaj9 (2-5 into the 4)
6. C → C+ → C6 → C7(♭9) → Fmaj7 (augmented line cliché)
7. C → E7(♯9) → Am11 → D9 → Gm9 → C13(♭9) → Fmaj9 (a chain of secondary dominants into IV, typical of a vamp build)

**Richard Smallwood and Kirk Franklin.** Smallwood (who died December 30, 2025) trained classically at Howard University. He said: "My favourite classical composer on the planet is Johann Sebastian Bach." He also recalled his mother bringing home Rachmaninoff's Second Piano Concerto. Braxton Shelley's *Healing for the Soul: Richard Smallwood, the Vamp, and the Gospel Imagination* (Oxford UP, 2021) theorizes the vamp, "a repetitive musical cycle known by names including the run, the drive, the special", as the formal engine that "turns song lyrics into something more potent."

In "Total Praise" (1996, D♭ major), transcriptions show a walking inverted bass with first-inversion secondary dominants, for example Gb – Db/F – B♭7/D → E♭m. They also show back-cycling dominant chains into IV and a minor iv (G♭m) in the "Amen" coda. Those chord symbols come from fan and auto-generated transcriptions and should be checked against published scores. Robert Glasper credits Franklin's 1993 debut with having "blurred the lines, between gospel music and everything else."

### 3. Fusion / Jazz-Rock: Slash Chords, Planing, Vamps, Non-Functional Motion

**Slash chords as re-spelled function.** Fusion keyboardists often think of a ii–V–I as triads over bass notes:
- Dm11 = **C/D**
- G9sus4 = **F/G**
- Cmaj7(♯11) = **D/C**

The progression C/D → F/G → D/C is functionally ii–V–I, but it sounds like floating triads over a moving bass. This is the core fusion sound.

**Quartal voicings and constant-structure planing.** One quartal or So What shape is moved in parallel, so the transition is a transposition of a shape rather than a resolution. Examples: Dm11 (D–G–C–F–A) → E♭m11 → Em11, or planing a fourths stack chromatically into the target. Chick Corea absorbed this from McCoy Tyner. Tyner's voicings were an early influence on Corea's "Steps" and "Matrix" (*Now He Sings, Now He Sobs*, 1968). Daniel Alan Duke's 1996 LSU DMA dissertation, "The Piano Improvisations of Chick Corea: An Analytical Study," links Corea's quartal harmony to sources "as diverse as Alban Berg, McCoy Tyner, Horace Silver, and Paul Hindemith."

**Chick Corea (Return to Forever).** The Bowling Green State University thesis "Where Have I Known This Before? An Exploration of Harmony and Voice Leading in the Compositions of Chick Corea" finds that he "often uses chromatic mediants" as embellishing chords and as large-scale key relationships. It also finds a preference for major-seventh chords in T3/T9 (minor-third) relations, with chords "all decorated with ♯11s" in passages of "Chelsea Shuffle." In another passage it notes that Corea "treats the A♭m7/D♭ as an altered tritone-substitute dominant." Illustrative Corea-style transitions to Cmaj7:
- Cmaj7(♯11) → E♭maj7(♯11) → Cmaj7 (chromatic mediant, minor third)
- Dm7 → A♭m7/D♭ → Cmaj7 (minor-7-over-bass as altered tritone sub)

**Joe Zawinul / Weather Report.** A 1986 Jazz Journal review of Zawinul's *Di•a•lects* describes how "most of the tunes are based around some sort of modal riff... change is effected by shifts in harmony, melody, rhythm or volume against that static pedal motif." That is the Zawinul transition model: the bass riff holds and the upper harmony shifts. A thesis on Zawinul's compositions notes that "there is no emphasis on dominant harmony" and describes passages where over "descending bass notes Zawinul superimposes a series of dominant seventh chords."

**Allan Holdsworth.** Holdsworth is the extreme case. Nicholas Freer's 2021 University of Melbourne PhD thesis, "Allan Holdsworth: Principles of Harmonic Organisation in Selected Compositions," uses pitch-class set theory and identifies "the utilisation of non-functional harmonic succession(s)" and "an expansion of chord-scale principles." He built chords from scales and described his voicings as "very keyboard-like." He rejected "the kind of Jazz Book One or Jazz Book Two or Jazz Book Ten types of chords" (Guitar Player, 1982). Transitions move between scale-derived clusters such as E melodic minor → C Lydian → A♭ Lydian, with no dominant connecting them.

**Pat Metheny.** Metheny's harmonic world is tied to Brazilian music, especially Toninho Horta (see below). Typical Metheny-style moves are Lydian major-7 chords and triad-over-bass slash chords moving by step or by third. His sustained guitar-synth and Lyle Mays keyboard textures make the transition sound like a gradual shift of color rather than a cadence.

### 4. Brazilian: Bossa Nova, Samba, MPB

**Jobim's principle: chromatic voice leading drives the changes.** The monograph *The Music of Antonio Carlos Jobim* says it is "the harmony, more than the melody, that drives the piece." It also says Jobim "became quite enamoured with the sound of successive chords with roots forming a chromatic descending bassline," with a "predilection for highlighting descending chromatic relationships between chords." A University of Southern Mississippi thesis analyzing "Chega de Saudade," "Corcovado," "Insensatez" and "Garota de Ipanema" uses voice-leading reduction to show the logic. In "Corcovado," for example, "the harmony progresses all the way to V only to avoid I."

**Characteristic progressions (common lead-sheet versions; published versions vary):**
- **"Corcovado"**: Am6 (or D7/A) → A♭°7 → Gm7 → C7 → Fmaj7 → Fm6 ... Players describe the A♭°7 as a rootless G7(♭9) that resolves to G minor, a Jobim habit of moving from G dominant to G minor. In iii7–♭iii°7–ii7 form, one or two voices sink by half-step at every change.
- **"Wave"**: Dmaj7 → B♭°7 → Am7 → D7(♭9) → Gmaj7 → Gm6 → ... A diminished chord on ♭VI connects I to the ii–V of IV. The bridge uses a tritone-substitute dominant in Jobim's characteristic half-step dominant motion.
- **"Desafinado"**: Fmaj7 → G7(♭5) → Gm7 → C7 → Am7(♭5) → D7(♭9) → Gm7 ... The opening II7(♭5) is the famous "out-of-tune" sound. A secondary dominant with a lowered fifth descends by half-step in two voices into ii.

**Jobim's Dm7 → G7 → Cmaj7:** Dm9 → D♭7(♯11) → Cmaj9. Keep the 9th (E) on top as a common tone and let the 7th and 3rd slide by half-step. Alternatively, Dm7 → G7(♭9,♭13) → C6/9, with the ♭13 (E♭) resolving to the 9th (D). Over a static bass, Cmaj7 → C7 → F/C → Fm6/C is an inner-voice line cliché on one bass note (B–B♭–A–A♭).

**Feel.** In bossa nova the guitar's syncopated batida often anticipates the next chord by an eighth note, while the bass stays on 1 and 3. The voice leading therefore arrives early in the inner voices and is "confirmed" by the bass.

**Later figures.**
- **Ivan Lins.** Known for lush harmony. One signature voicing is "the delayed addition of a ♯11 to a sus13 chord, or the delayed addition of a ♭9 to a sus13 chord." The transition happens inside the chord as a tension is added late.
- **Toninho Horta.** Pat Metheny wrote that Horta "writes chord progressions that defy gravity—sometimes his chords ascend just when you think they're going to descend." Horta says that early on he "fell in love" with the Am7(♭5) chord. A study of his albums *Diamond Land* (1988), *Moonstone* (1989) and *Once I Loved* (1992) finds "unorthodox chord extensions and voicings, along with inventive voice leading choices for common progressions."
- **Egberto Gismonti.** Gismonti extends this into a more classical, pianistic and guitaristic modal language. His transitions tend toward ostinato and pedal-based writing rather than song-form cadences. Sourcing on his specific harmonic devices was thin in this research.

**Corpus evidence.** Almada, Carvalho and Martins's 2026 arXiv paper "The MPB Corpus" (500 pieces by 10 composers, including Tom Jobim and Caetano Veloso) found that across composers "I and V (in this order) are significantly more common" than other functions, and that these basic functions "solidly ground the 'harmonic mass' of MPB music shared by all the composers." It suggests that "rarer chromatic, eccentric chords – particular 'spices' – can be associated with individual stylistic preferences." Brazilian harmony is functional at its core. The distinctiveness lies in how the transitions are voiced.

### 5. Modal Jazz / Post-Bop

**"So What" (Miles Davis, *Kind of Blue*, 1959).** The tune spends 16 bars on Dm7, 8 on E♭m7, then 8 more on Dm7. The only "transition" is a half-step planing of the whole tonality. The So What chord stacks three perfect fourths plus a major third (for example E–A–D–G–B as an Em11). Bill Evans used it in the "amen" response figure. It can be diatonically planed within D Dorian (E–A–D–G–B → D–G–C–F–A), which is how modal pianists "move" without changing the chord symbol. Frank Mantooth calls it the "Miracle voicing."

**McCoy Tyner.** Tyner's transition device is sequential: "The left hand hits low down on the first beat (an octave, or an octave with the fifth added), and then, after it, the same hand throws a three-note stack of fourths into the middle register." He moves identical quartal shapes in parallel, for example up a minor third, from a D quartal stack to an F quartal stack, for a modal shift. A UNT dissertation (2020) on "Effendi," "Cousin Mary" and "Newport Romp" argues that Tyner's early style balanced "bebop syntax, pentatonic melodies, and quartal harmonies." Practical Tyner transitions over a ii–V: stack fourths from the 3rd, 13th, 9th or 7th, and use the "♭II pentatonic from II" for side-slipping.

**Wayne Shorter.** Patricia Julien's University of Maryland dissertation (2003) on Shorter's 1959–63 compositions identifies his "general practice of granting functional primacy to chord roots over chord quality." Root motion carries the logic even when the chord quality contradicts function. Steven Strunk identified Shorter's frequent "non-functional neighbour chords." A 2011 *Jazz Perspectives* article describes "harmonic plateaus" in "El Toro": functional within each plateau, "while the nonfunctional relations between the plateaus result in a nontonal composition." A 2019 *Music Theory Online* article on "E.S.P.," "Infant Eyes" and "Virgo" uses a twelve-note stack of fourths to explain chords that are "tonally ambiguous." A Shorter-style move to Cmaj7: **Dm7 → D♭maj7(♯11) → Cmaj7**. The tritone-sub root is kept, but with major-7 quality, so it works as a neighbour chord rather than a dominant.

### 6. Neo-Soul / Jazz-R&B Crossover

**Glasper's harmonic recipe.** Glasper says he learned his own way of hearing harmony in church. He insists the influences are blended: "It's not like one of those things where you're a gospel musician and everything you play sounds like gospel." He has also said: "I'm influenced by gospel, but I'm also influenced by RnB, hip hop and Jazz. Everything I play doesn't sound like gospel, it doesn't sound like a gospel cat trying to play Jazz."

**"Afro Blue" (Black Radio, 2012, feat. Erykah Badu).** A York University thesis notes that the song "is put into common time and transposed to C minor" with a hip-hop feel. Its main progression is **Abmaj7 → Fm7 → Ebmaj7 → Dbmaj7 → Cm7**. The thesis argues that each change keeps "two common notes" (C and G) while their function shifts ("tonal repositioning"). It adds that had the root been C♭, the chord "would have been the dominant chord's tritone substitute spelled out as a Major 7 chord." Another analysis notes the tonic is voiced as Cm11 omitting the minor 3rd, deliberately blurring the mode.

**The neo-soul ii–V–I.** Typical options:
- Dm11 → G13sus4 → Cmaj9 (sus replaces the dominant)
- Dm9 → D♭maj7(♯11) → Cmaj9 (tritone sub re-spelled as major 7)
- Dm11 → Fm9/B♭ → Cmaj9 (backdoor as a sus-like slash chord)
- Minor-11 planing: Ebm11 → Dm11, two So What shapes a half-step apart

**The Dilla influence.** J Dilla's "drunk" or "Dilla feel" microtiming changed how musicians "feel time." In practice, a Glasper-style chord change is often placed slightly behind or ahead of the grid, and chords are left to ring as long, spread voicings. Live reviews describe "sublime spread 9th and sus chords" on "Dillalude." Fewer notes and more space are typical. Glasper relates that Q-Tip would cue harmony directly in rehearsal ("let's go to that D-flat major chord"), which shows how hip-hop collaborators treat chord color as an arrangement element.

### 7. Other Distinctive Approaches

- **Latin / Afro-Cuban jazz.** Transitions are cyclical two- or four-chord montuno vamps (for example I–IV–V–IV, or i–iv–V). The bass tumbao anticipates each change, usually by sounding the new root on the "and" of beat 2 and on beat 4, so the harmony seems to land before the downbeat. Coverage of specific sources here was thinner.
- **Cool jazz.** Cool-jazz transitions tend toward close, often parallel, section-style voicings and contrapuntal lines, with fewer altered dominants.
- **Thelonious Monk.** Monk favors half-step dominant motion, whole-tone dominants and minor-second clusters. He often resolves by sliding a dominant chromatically (for example F7 ↔ G♭7 in "Well, You Needn't").
- **ECM / European jazz (Keith Jarrett, etc.).** Long pedal points and diatonic or folk-like triadic vamps, where transitions are bass-pedal shifts beneath hymn-like or rock-ballad triads. Specific sourcing was thin.
- **Snarky Puppy / Cory Henry.** Henry, raised in a Brooklyn Church of God in Christ congregation and playing B3 organ from age two, brings gospel reharmonization into fusion. His 2014 "Lingus" solo on *We Like It Here* is famous partly for its chordal reharmonized intro. Keyboardist Nick Semrad says Henry "is merely playing chord combinations that he thinks sound great together…. that's it," rather than thinking analytically. Henry's album *Church* (released February 2024) won Best Roots Gospel Album at the 67th Grammy Awards in 2025, his first Grammy win, per grammy.com.
- **Jacob Collier.** Collier popularized "negative harmony," the reflection of chords across an axis, which turns major chords minor and ascending voice leading descending. The term came from Steve Coleman, building on Ernst Levy's harmonic dualism. In his "In the Bleak Midwinter" arrangement he modulates from E major to what he calls "G half-sharp major," using microtonal voice leading. Fan analysis suggests a held B rises gradually across several chords, but that is unverified.

## Artist Case Studies

### Bill Evans
- **Voicings.** Evans is the figure most associated with left-hand rootless A/B voicings: 3–5–7–9 and 7–9–3–5, typically four notes in the mid-register. Some theorists note exceptions where roots are included, for example in half-diminished chords and maj7(♯11) chords.
- **Inner-voice movement.** In "My Foolish Heart" (*Waltz for Debby*, 1961), an analysis of Evans and Schenkerian theory shows him adding "counterpoint… in the alto voice, moving from G♯ through G♮ to F♯," with the G♯ and G♮ functioning as sixth tensions over the chordal fifth. That is the Evans transition: the bass and melody hold, and an inner voice walks chromatically to recolor or create the next chord.
- **Reharmonization.** A dissertation on his improvisation documents his reharmonization of "I Should Care." Analysts list his devices as "substitute chords, voice leading, chord anticipations, fills, chromatic approach chords, left hand lines… contrary motion and use of changing key centers." Cannonball Adderley said Evans could "make his conception of a standard seem the definitive way to play it."
- **Practical Evans Dm7–G7–C.** Dm9 (F–A–C–E) → G13 (F–A–B–E) → G7(♭13) (F–A–B–E♭) → Cmaj9 (E–G–B–D). The E falls to E♭ and then to D as an inner chromatic line.

### Herbie Hancock
- **Sus chords and "Maiden Voyage" (1965).** Hancock's own site says the harmony "is based on what jazz musicians call 'sus chords'… based on the dominant seventh." The sound came from the coda of "Eighty-One" (*E.S.P.*), where Hancock lands on F7sus and repeats the rhythm. The form: A = D7sus4 / F7sus4, B = E♭7sus4 / D♭7sus4. The transitions are parallel moves of the same sus structure by minor third and half-step, so nothing ever "resolves." One blog's claim that this was the first jazz piece built only on sus7 chords is not verified.
- **"Dolphin Dance."** One analysis divides the tune between "traditional V-I motion in various temporary keys and a new level of abstraction in chromatic modal harmony." After the climax, in bars 27–30, the harmony "alternates between two consonant chords on an E pedal, an E9(sus4) and a CMa7 in first inversion." A G altered dominant then leads back to Cm7. Hancock cited Basie's "Shiny Stockings" as an inspiration.
- **Comping with the Second Quintet (1963–68).** Fritz Byers, writing in WGTE's "Miles Davis at 100 – Part 3: The Second Great Quintet," says that "Herbie, liberated from conventional comping responsibilities, did things on the piano closer to orchestration than accompaniment – voicings that appeared and dissolved." On "My Funny Valentine" (1964), "Hancock defies all tradition and plays a D-flat Phrygian chord (rather than the indicated C minor)." The same writer notes that many Hancock voicings combine diminished chords, "sometimes even all eight notes of the octatonic scale," and that "Hancock also likes to play a half-step above the original harmony."
- **Later funk/fusion.** On *Head Hunters* (1973) and after, the transition becomes a vamp. "Chameleon" is a two-chord minor groove (B♭m7 → E♭7, a Dorian i–IV). "Cantaloupe Island" moves Fm7 → D♭7 → Dm7: a non-functional step from a ♭VI dominant up a half-step to a new minor chord. Hancock re-recorded "Maiden Voyage" and "Dolphin Dance" for solo piano on *Dedication* (1974).

### Robert Glasper
- **Roots.** Church first, his mother's jazz and blues singing, then the New School and the neo-soul/hip-hop scene (Bilal, Mos Def/Yasiin Bey, J Dilla). His trio debut *Mood* (2004) and *In My Element* (2007, with "J Dillalude") led to *Black Radio* (2012).
- **How he moves.** He holds common tones while major-7 and minor-7 roots shift beneath them (the "Afro Blue" principle). He re-spells dominants as major-7(♯11) colors, leaves the minor-11 thirdless, and lets chords breathe over Dilla-style time. His stated philosophy: "It's about freeing your mind and not strict adherence to changes or showing off your knowledge of harmony."

### McCoy Tyner, Wayne Shorter, Chick Corea, Antônio Carlos Jobim
These are covered in their style sections above. In short:
- **Tyner:** root-fifth strike, then quartal answer and pentatonic right hand.
- **Shorter:** root priority over quality, non-functional neighbour chords, tonal plateaus.
- **Corea:** chromatic mediants, ♯11 major-7s, quartal voicings influenced by Tyner.
- **Jobim:** descending chromatic bass and inner voices.

### Thelonious Monk, Keith Jarrett, Brad Mehldau, Kenny Barron, Oscar Peterson
- **Monk:** chromatic dominant slides and dissonant seconds.
- **Jarrett:** pedal-point vamps and gospel/folk triads in solo concerts.
- **Mehldau:** extends Evans's inner-voice counterpoint into two-handed contrapuntal textures and pop-song triads.
- **Barron and Peterson:** represent the virtuosic bebop mainstream, with chromatic approach chords, block chords, and fast guide-tone movement.

This research did not gather primary analytical sources for these five, so treat these summaries as orientation rather than documented findings.

### Cory Henry and Jacob Collier
Both are described in Section 7. Henry represents gospel organ reharmonization transplanted into fusion. Collier represents systematic reharmonization: negative harmony, microtonal pivots, and dense vocal voice leading.

## Recommendations (for a producer/composer)

1. **Pick the mover.** For each transition, decide whether the bass (gospel), an inner voice (Evans or Jobim), the guide tones (bebop) or the whole shape (modal or fusion) carries the change. Mixing all four at once tends to sound busy rather than sophisticated.
2. **Build a "Dm7 → Cmaj7 palette" in your DAW.** Program the progressions in the table below as MIDI clips and audition them under the same melody. It is the fastest way to hear stylistic identity.
3. **Use rhythm placement as part of the transition.** Anticipate by an eighth note for swing and bossa, push the bass anticipation for Afro-Cuban, and nudge the chord change slightly late for Dilla-style neo-soul.
4. **For gospel credibility, voice the I chord as a 13th and walk the bass.** Use the ♯i°7 / ♯ii°7 / ♯iv°7 passing chords before reaching for exotic extensions.
5. **For modal and fusion credibility, stop resolving.** Plane one quartal or sus shape, or re-base a triad over new bass notes (C/D → F/G → D/C).
6. **Study primary analyses.** The most useful are Boone (2013) and Shelley (2021) for gospel, Julien (2003) and the MTO Shorter articles for post-bop, the USM Jobim thesis for bossa nova, and Levine's *Jazz Piano Book* / *Jazz Theory Book* for voicings.

## Caveats
- **Lead-sheet versions differ.** Chord symbols for Jobim, Hancock and Glasper tunes vary between fake books and transcriptions. Smallwood's "Total Praise" symbols here come from fan and auto-generated transcriptions.
- **Some claims rest on teaching sites or blogs.** Gospel tempos, the "war cry," and the claim that "Maiden Voyage" was the first all-sus composition come from educators or blogs rather than peer-reviewed work.
- **Some areas were thinly sourced.** Latin/Afro-Cuban, ECM, Gismonti, Monk, Mehldau, Barron and Peterson received less primary sourcing. The descriptions there reflect standard pedagogy.
- **Musicians often don't think in these terms.** Players such as Cory Henry often do not think analytically about these moves, so theoretical labels describe the result rather than the musician's process.

## Comparison Table: How Each Style Gets from One Chord to the Next

| Style | Primary "mover" | Core techniques | Typical voicings | Rhythm / feel | Dm7 → G7 → Cmaj7 example | Signature progressions / recordings |
|---|---|---|---|---|---|---|
| Swing / bebop | Guide tones (3rds and 7ths) | ii–V–I, tritone sub, backdoor, passing °7, upper structures | Shells; rootless A/B; UST over V | Swing 8ths; comping anticipations on "and" of 4 | Dm9 → D♭7(♯11) → Cmaj9; or Dm7 → Fm7 → B♭7 → C | Rhythm changes; "Stella by Starlight"; "Lady Bird" |
| Coltrane / post-bop bridge | Key centers (major thirds) | Coltrane substitution | Close tertian, often root-position | Fast swing; two beats per chord | Dm7 E♭7 \| A♭ B7 \| E G7 \| C | "Giant Steps," "Countdown" |
| Gospel / church | Bass line | Walk-ups/downs, ♯°7 passing chords, 2-5 into IV, chromatic approach, augmented line clichés, shout bass 3–4–♯4–5–6–♭7–7–1 | Inverted triads with octave RH; dominant 13 on I; upper structures | Shuffle, 12/8, double-time shout (~140+ BPM); half-step modulations | Dm9 → D♯°7 → C/E… or Dm11 → G13sus → G7(♯5♯9) → C13 | 1–4 walk-up; "Total Praise"; Kirk Franklin "He's Able," "Hero" |
| Brazilian (Jobim / MPB) | Inner voices plus descending chromatic bass | Half-step voice leading, ♭II7/tritone subs, °7 connectors, II7(♭5) | Drop-2 guitar voicings, 6/9 and maj9 chords, sus13 with added tensions (Lins) | Bossa batida with eighth-note anticipation; bass on 1 and 3 | Dm9 → D♭7(♯11) → Cmaj9 (E held on top) | "Corcovado," "Wave," "Desafinado," "Chega de Saudade" |
| Modal / post-bop | Whole tonality or root | Half-step planing, quartal stacks, root primacy, non-functional neighbours | So What chord; quartal 3-note stacks; Tyner root-5th plus fourths | Long static areas; Elvin/Tony-style polyrhythm | Dm11 (So What) planed → G7sus (quartal) → Cmaj7(♯11); or Dm7 → D♭maj7(♯11) → C | "So What," "Impressions," "Speak No Evil," "E.S.P." |
| Hancock sus / pedal | Sus shape and pedal bass | 7sus planing, pedal points, octatonic voicings, half-step "above" comping | 7sus4, maj7/3rd over pedal | Straight-8th or open swing; ostinato | Dm7/G (G9sus4) → G7(♭9) → Cmaj7/E | "Maiden Voyage," "Dolphin Dance," "Cantaloupe Island" |
| Fusion / jazz-rock | Shapes over bass (slash chords) | Slash chords, constant-structure planing, chromatic mediants, modal vamps over pedal riffs | Triad-over-bass; quartal; ♯11 maj7; Holdsworth scale-derived clusters | Rock/funk straight 8ths and 16ths; odd meters | C/D → F/G → D/C | RTF "Light as a Feather"; Weather Report riffs; Holdsworth |
| Neo-soul / jazz-R&B | Common tones held while roots shift | maj7 re-spellings of dominants, thirdless m11, sus dominants, gospel passing chords | Spread 9ths, m11, maj7(♯11), 13sus | Dilla-style behind/ahead-of-grid microtiming; space | Dm11 → G13sus → Cmaj9; or Dm9 → D♭maj7(♯11) → Cmaj9 | Glasper "Afro Blue": Abmaj7–Fm7–Ebmaj7–Dbmaj7–Cm7 |
| Latin / Afro-Cuban | Bass tumbao anticipation | Two- to four-chord montuno vamps | Octave-doubled montuno patterns | Clave-based; bass anticipates the downbeat | Dm7 → G7 vamped as montuno, resolving on the anticipated "and" | Montuno vamps (i–iv–V, I–IV–V–IV) |
| Contemporary (Henry / Collier) | Reharmonized melody notes | Gospel reharm chains, negative harmony, microtonal pivots | Dense close-voiced vocal and organ clusters | Gospel/funk grooves; rubato a cappella | Dm7 → G7 reflected via negative harmony → Fm6 → Cmaj7 | "Lingus"; "In the Bleak Midwinter" |

---

# Part two: between two non-tonic chords


Your `C7♯9♯5` works for a reason any program can check. It is the dominant whose root is a perfect fifth above `Fm11`. Its two alterations (♯5 = A♭, ♯9 = E♭) are the third and seventh of the target, so going into `Fm11` only one upper voice has to move, by one semitone. That makes it a mechanism, and it can be offered from the two chord symbols alone. The cost is that it makes `Fm11` sound like a local tonic.

## TL;DR

- **Your answer is a mechanism, not a mystery.** The insert is V7 of the target, with root = target root + 7. ♯9 and ♯5 are the chosen alterations because both are chord tones of a minor-seventh target. In the voicing given below, `Gm11 → C7♯9♯5` moves three upper voices by one semitone each and holds two, and `C7♯9♯5 → Fm11` moves one upper voice by one semitone. Hear and Play's gospel material names this exact chord type: "If an altered chord is played over G… for example the G dom7#9#5 chord… it will resolve to a C minor chord… or C min11 chord" (grade c). I found no source naming this exact pair, so treat the exact pair as constructed and the device as documented.
- **Most single-chord inserts are pinned to the target and ignore the first chord.** Their predicate is `(*, Q2, *)` plus a fixed offset from the target's root: V7 at +7, tritone sub at +1, vii°7 at −1, backdoor ♭VII7 at −2, descending passing diminished at +1. Only a few devices need both chords. Constant structure and planing are interval-agnostic but need matching qualities. The dim7 axis needs root intervals of 3, 6 or 9. The staggered semitone needs interval 0. The omnibus needs (dom, dom, 3/6/9).
- **For a chord-symbol parser, the German sixth and the tritone substitute are the same object with the same predicate:** a dom7 a semitone above a major target, bass falling a semitone, "seventh" rising as a leading tone. Common practice adds rules jazz drops: no parallel fifths (planing breaks this constantly), the augmented sixth must expand to an octave, the cadential 6-4 must go to its V, and the leading tone may not be doubled. Those prohibitions are what a *classical* hint should add. *Traditional harmony* most plausibly means key-bound functional moves without jazz substitution.

## Conventions used throughout

- **Triple** = `(quality of A, quality of B, root interval A→B in semitones upward, 0–11)`. `*` = any. Quality families: **maj** (triad, 6, maj7, maj9, 6/9), **min** (m, m6, m7, m9, m11), **dom** (7, 9, 13, alt, 7sus), **hdim** (m7♭5), **dim7**, **aug**. rB = root of B.
- **Insert root offsets** are given relative to rB, because most devices only care about the target.
- **Voices** are given as actual notes, low to high, with C4 = middle C. Movement into the target is given per voice in semitones (+ up, − down, 0 held). "Bass" means the bassist, or the pianist's left-hand fifth finger in solo playing.
- **Provenance grades**: (a) primary analytical source read and quoted; (b) primary source reported second-hand; (c) teaching source; (d) standard pedagogy; (e) my own inference or construction. Almost everything I quote is from open textbooks or lesson sites (c). I read no standard printed text (Aldwell & Schachter, Kostka/Payne, Laitz, Caplin, Levine, Chediak) directly. See "What I did not read".
- **MECHANISM** / **PRACTICE** tags mark the kind of claim, as you asked.

---

## 1. `Gm11 → Fm11` — the specified pair, triple `(min, min, 10)`

### 1.1 Evaluating `C7♯9♯5`

**Function.** C is a fifth above F, so `C7` is V7 of `Fm`. With it inserted the pair becomes G–C–F, a descending-fifths ii–V–i. The ii is minor-seventh (Dorian, D natural), not the half-diminished ii a minor key would supply. **MECHANISM** (e): the insert has an ordinary function, but only relative to B. That has a side effect your tool should know about. A pair that implied no tonic now implies one: `Fm11` is heard as a local i. If the point of a drill is "no tonic", V-of-B devices quietly break it.

**Why ♯9 and ♯5 specifically.** **MECHANISM** (e), checkable: C7♯9♯5 is {C, E, G♯/A♭, B♭, D♯/E♭}; Fm11 is {F, A♭, C, E♭, G, B♭}. Four of the five pitch classes of the insert (C, A♭, B♭, E♭) belong to the target. The only foreign tone is E, and it sits a semitone from two target tones (F and E♭). Rule a program can check: *for a minor target, choose the dominant alterations that are chord tones of B; for root rB+7 those are ♯5 (= B's ♭3) and ♯9 (= B's ♭7).* ♭9 (D♭) would be B's ♭6, which an m11 does not contain. Teaching sources back the habit of pairing altered dominants with minor targets. Piano With Jonny calls E7(♯9♭13) "an altered dominant sound which is particularly fitting when resolving to a minor chord" (c). Hear and Play states "altered dominant chords resolve to minor chords" and calls the device "chord 5 of 2 / 5 of 3 / 5 of 6" (c, gospel pedagogy). That last statement is overstated as a rule: V7alt → Imaj7 is everywhere in bebop. See Disagreements.

**Voicing and voice-leading (piano with bass; solo variant noted)** (e):

| Chord | Bass | LH | RH |
|---|---|---|---|
| `Gm11` | G2 | F3 B♭3 | D4 A4 C5 |
| `C7♯9♯5` | C3 | E3 B♭3 | E♭4 A♭4 C5 |
| `Fm11` | F2 | E♭3 *or* F3 *or* G3 | B♭3 · E♭4 A♭4 C5 (B♭3 stays in LH) |

- `Gm11 → C7♯9♯5`: bass +5; F3→E3 −1; B♭3 0; D4→E♭4 +1; A4→A♭4 −1; C5 0.
- `C7♯9♯5 → Fm11`: bass −7; E3→E♭3 −1 (jazz guide-tone, 3rd of V → 7th of i; Ligon: "thirds resolve to sevenths, sevenths to thirds", c), *or* E3→F3 +1 (classical leading tone), *or* E3→G3 +3 (adds the 9th, so every Fm11 pitch class is present); B♭3, E♭4, A♭4, C5 all 0.
- What the insert actually does: the direct move `Gm11 → Fm11` takes F→E♭ (−2) in one voice. `C7♯9♯5` splits that whole step into two semitones (F→E→E♭), and adds D→E♭ and A→A♭ as semitone motions. **MECHANISM** (e).
- Solo piano: put the bass in the LH and give the LH's upper note to the RH thumb (G2 F3 | B♭3 D4 A4 C5). That RH spans a ninth.

**Hidden identity worth encoding.** **MECHANISM** (e): leave the hands where they are and change only the bass from C to G♭. The same upper notes (E/F♭, B♭, E♭, A♭, C) then spell `G♭13♯11` (♭7, 3, 13, 9, ♯11). That is the tritone substitute, and it gives the bass line G–G♭–F. C7alt and its tritone sub share the tritone E/B♭, so this follows. In other words, your answer and the Brazilian/neo-soul answers below differ only in the bass note.

**Verdict.** A documented device (V7alt into a minor target, grade c) applied to a pair nobody documents. Call it a constructed application of a documented mechanism. Needs: nothing but the two chords.

### 1.2 One answer per style (notes low → high)

| Style | Insert | Voicing (bass · LH · RH) | Into `Fm11` | Idiomatic? |
|---|---|---|---|---|
| **Bebop** | `C7♭9` | C3 · E3 B♭3 · D♭4 | Bud-style shells; target read as Fm6: F2 · D3 A♭3 · C4. E→D −2, B♭→A♭ −2, D♭→C −1 | ii–V–i is idiomatic. m11 spellings are not bebop vocabulary: a bebop player reads `Gm7 → Fm7`. (d) |
| **Gospel** | `C7♯9♯5` (Hear and Play shape: LH "E maj7sus♯4" + RH "A♭ major triad") | C2 · E3 B♭3 E♭4 · A♭4 C5 E♭5 | E3→F3 +1, all else 0 | Idiomatic: this is the "5 of 2/6" passing move (c). The pair itself is not a gospel staple. |
| **Brazilian** | `G♭7(9,♯11,13)` (SubV7 with ♯11) *or* `G♭°7` (descending passing diminished) | G♭2 · E3 B♭3 · E♭4 A♭4 C5 — or — G♭2 · E♭3 A3 · C4 | SubV: bass −1, all else 0 as above. Dim: G♭→F −1, A→A♭ −1, E♭ 0, C 0 | Both are Chediak-school devices, reported second-hand (b). Guest may restrict the descending diminished to IIIm7–♭III°–IIm7 (see Disagreements). Guitar (violão) practice uses four-voice versions of the same shapes. |
| **Modal / post-bop** | `G♭m11`, planed | So What shape: G2 C3 F3 B♭3 D4 → G♭2 B2 E3 A3 D♭4 → F2 B♭2 E♭3 A♭3 C4 | every voice −1 | Idiomatic: constant-structure semitone planing (Rawlins & Bahha's definition in *Jazzology* (2005), via Wikipedia, b). |
| **Fusion** | `E/F♯` (triad over bass), planed between `F/G` and `E♭/F` readings | F♯2 · E3 G♯3 B3 | every voice −1 | **No native answer.** Fusion does not have a characteristic move between two minor 11ths a whole step apart; this is planing in slash-chord clothing (e). A Phrygian `G♭maj7♯11` approach is a stretch (e). |
| **Neo-soul** | `G♭maj9` (chromatic approach from above with a quality change) *or* `G♭13♯11` | G♭2 · B♭3 D♭4 F4 A♭4 | G♭→F −1, B♭ 0, D♭→C −1, F→E♭ −2, A♭ 0 (from Gm11 G2 · B♭3 D4 F4 A4: −1, 0, −1, 0, −1) | Plausible: neo-soul teaching describes loops that "slide by half steps" (c). Who uses it on this pair: (e). |
| **Common practice** | `C7` (V7 of F minor) | SATB: Gm = G2 D3 B♭3 G4 → C7 = C3 E3 B♭3 G4 → Fm = F2 F3 A♭3 F4 | B −7, T +1, A −2 (7th falls), S −2. Complete V7 → incomplete i, root tripled | **Stretch.** CP has no stable 11th chords. In F minor the ii is G–B♭–D♭ (ii°/iiø6/5), not G minor. The CP-native way to join two minor triads a step apart is a sequence: parallel 6/3s, B♭3 D4 G4 → A♭3 C4 F4, all −2 (fauxbourdon; OMT, c). |

---

## 2. The six further pairs (brief)

For each pair: what is shared, the zero-insert option, the best one-chord and two-chord inserts, and the classical reading.

**`Cmaj7 → E♭maj7` (maj, maj, 3).** Shared: G. Zero insert is a documented **PRACTICE**: Dameron's *Lady Bird* turnaround; Learn Jazz Standards gives "The original is: Cmaj7-Eb7-Abmaj7-Db7" and the "Common way: Cmaj7-Ebmaj7-Abmaj7-Dbmaj7… as played in Miles Davis' 'Half Nelson'" (c). Peter Spitzer's blog (16 Jul 2012) reports an auction chart reading "| C Ebmaj | Abmaj Dbmaj ||" that a catalogue implied was Dameron's hand but which Spitzer judged "probably in [Coltrane's] handwriting"; from the recordings he favours "| Cmaj7 Eb7 | Abmaj7 Db7 ||" (c; split noted).
- One chord, **backdoor `D♭9`** (dom at rB−2): Cmaj9 B3 D4 E4 G4 → D♭9 B3 E♭4 F4 A♭4 (0, +1, +1, +1) → E♭maj9 B♭3 D4 F4 G4 (−1, −1, 0, −1) (e).
- One chord, **`B♭13`** (V at rB+7): Cmaj9 → B♭13 A♭3 C4 D4 G4 → E♭maj9 G3 B♭3 D4 F4 (−1, −2, 0, −2).
- Two chords: `Fm7–B♭7` or backdoor `A♭m7–D♭7`.
- Classical: a chromatic-mediant common-tone move holding G (OMT/Mount, c).

**`Am7 → A♭maj7` (min, maj, 11).** Shared: C, G. Zero insert: A→A♭ −1, E→E♭ −1. That is a two-voice staggered semitone and needs nothing.
- One chord, **`A7♯9`** (tritone sub of E♭7: dom at rB+1). From Am7 add only C♯ (the C stays as ♯9). A7♯9 → A♭maj7: A −1, C♯→C −1, E −1, G 0, C(♯9) 0.
- One chord, **`E♭13`**: Am9 C4 E4 G4 B4 → E♭13 D♭4 F4 G4 C5 (+1, +1, 0, +1) → A♭maj9 C4 E♭4 G4 B♭4 (−1, −2, 0, −2) (e).
- Two chords: `B♭m7–E♭7`, where the side-step into the ii raises every voice +1.
- Classical: A7 respelled as a German sixth resolving to A♭ (= V of D♭) is the same object (see §6).

**`Dm7 → E♭m7` (min, min, 1).** Zero insert: semitone side-slip (planing).
- One chord, **`B♭7`** (V at rB+7): RH D4 F4 A4 C5 → D4 F4 A♭4 B♭4 (0, 0, −1, −2) → E♭m9 D♭4 F4 G♭4 B♭4 (−1, 0, −2, 0); bass D2→B♭1→E♭2 (e).
- One chord, **`E9`** (subV at rB+1): D4 F♯4 G♯4 B4 from Dm7 (0, +1, −1, −1) → D♭4 F4 G♭4 B♭4 (−1, −1, −2, −1).
- One chord, **`D°7`** (vii°7 at rB−1), which shares D and F with Dm7: D3 F3 A♭3 B3 → E♭3 G♭3 A♭3 B♭3 (+1, +1, 0, −1), giving E♭m(add11), no 7th.
- Classical: vii°7/x.

**`C7 → F♯7` (dom, dom, 6).** Shared: the tritone E/B♭(A♯). Zero insert: E and B♭ held, so only the bass and the colour tones move (this *is* the tritone-sub relation).
- **Dim axis**: rootless C7♭9 (E G B♭ D♭) and rootless F♯7♭9 (A♯ C♯ E G) are the same four pitch classes. **MECHANISM**.
- One chord, **`C♯°7`**: lower C♯→C and you get C7; lower G→F♯ and you get F♯7. Wikipedia's modulation article: "lowering any note of a diminished seventh chord by a half tone leads to a dominant seventh chord" (b). So C7 → C♯°7 (C→C♯ +1) → F♯7 (G→F♯ −1).
- One chord, ii of target **`C♯m7`**: C→C♯ +1, G→G♯ +1, B♭→B +1, E 0; then a ii–V.
- Long form: a two-segment converging omnibus (§6).
- Classical: no natural direct answer. The romantic answer is the diminished-seventh pivot or the omnibus.

**`Fmaj7 → Fm7` (maj, min, 0).** Zero insert: A→A♭ −1, E→E♭ −1. Neo-soul teaching describes exactly this: "From Fmaj9 to Fm9, A and E each drop a half step" (veena.studio, c).
- One chord, staggered: **`Fm(maj7)`** (A→A♭ first, then E→E♭) — the minor line-cliché order (d) — *or* **`F7`** (E→E♭ first, then A→A♭).
- Classical: IV→iv mixture, or a pedal 6-4 over F: F A C → F B♭ D♭ (A +1, C +1) → F A♭ C (B♭ −2, D♭ −1).

**`Bm7♭5 → B♭maj7` (hdim, maj, 11).** Shared: D, F, A, which is three of four notes. Zero insert: B→B♭ −1, the only motion. The minimum insert is no chord at all (e).
- One chord, **`B7`** (subV, rB+1): D→D♯ +1, F→F♯ +1; then B −1, D♯ −1, F♯ −1, A 0.
- One chord, **`F7`** (V, rB+7): B→C +1, D→E♭ +1, F 0, A 0; then E♭→D −1, C→B♭ −2.
- Classical: in D minor this is the chromatic lament bass under a held D-minor triad (B♮ = raised 6̂, B♭ = ♭6̂). That bass line is where the omnibus came from (Wikipedia, b).

---

## 3. Applicability predicates

### 3.1 Your two guesses

- **Backdoor: target must be major-quality.** *Confirmed for jazz naming,* with a caveat. The insert is a dom7 at rB−2 (`(*, maj, *)`, insert root = rB+10). The same chord into a minor target (B♭7 → Cm7: A♭→G −1, D→E♭ +1, B♭ 0) is common Aeolian ♭VII–i motion, but nobody I read calls it "backdoor". Encode it as a separate, weaker device, not as an exception (e).
- **Tritone sub: target sits a semitone below the substitute's root.** *Confirmed:* insert dom7 at rB+1; direct pair predicate `(dom, maj|min|dom, 11)`. Correction: a chord a semitone *below* can also approach a target. Wikipedia's approach-chord example uses "A♭m being the half-step to Am" (b/c). But a dom7 a semitone below shares no tritone with V of the target, so it is a different device (chromatic approach) with a different rationale (parallel motion). It is not a tritone sub.

### 3.2 Interval-agnostic and quality-agnostic devices

- **Interval-agnostic: constant structure / chromatic planing.** The constraint is quality, not interval. A pure instance needs Q(A) = Q(B) (Wikipedia's "Constant structure" article, citing Rawlins & Bahha's *Jazzology* (2005): "three or more chords of the same type or quality", "popularized by pianists Bill Evans and Herbie Hancock", b). What else constrains it: (1) any melody note must survive the parallel move — with no melody, nothing; (2) the root path is chosen (stepwise or symmetric). Hancock on *Maiden Voyage*: "that chord moves up a minor third… It doesn't have any cadences" (b). With Q(A) ≠ Q(B), planing cannot land on B without a final quality change. Flag that case.
- **Interval-agnostic: quartal planing.** *Diatonic* quartal planing needs a scale, which means a key or mode, so your tool cannot offer it. *Chromatic* quartal planing needs nothing, but a quartal stack only spells certain chords: the So What shape is a root-position m11, and is a sus/maj6-9 colour over other bass notes. So the constraint is "B must be spellable by the shape". It is not quality-agnostic.
- **Interval-agnostic: linear-intervallic fills** (parallel 10ths, 6/3 chains). They fit any interval, but the number of chords grows with the bass distance, and a *diatonic* fill needs a scale.
- **Quality-agnostic as to A** (A is never consulted): every target-anchored insert (V7, subV7, vii°7, CT°7, descending dim, backdoor, cadential 6-4).
- **Genuinely unconstrained:** the common-tone hold, but only in the trivial sense that it requires at least one shared pitch class. Most chord pairs your tool will deal satisfy that.

### 3.3 Where devices do not apply (negative space)

- **V7/B, vii°7/B:** not when B is dim7 or aug. In CP not when B is hdim either, because a diminished triad cannot be tonicised (OMT/LearnMusicTheory: the tonicised chord must be major or minor, c). Pointless when A already is that chord, e.g. A = dom at rB+7.
- **Tritone sub:** rare into hdim/dim7.
- **Backdoor:** not into min (by name), hdim, dim7.
- **CT°7:** CP use is before major or dominant targets; a minor target shares two tones (Musical Harmony site says it occurs, c).
- **Dim axis:** only intervals 0, 3, 6, 9 between two dominants.
- **Omnibus:** only (dom, dom, 3/9 per segment).
- **Pedal 6-4, staggered semitone:** only interval 0.
- **Passing 6-4 and chromatic voice exchange:** need inversions (slash chords). Root-position symbols cannot trigger them.
- **Pivot-chord modulation:** needs two keys. Not offerable.

---

## 4. One chord or two, and how much time

| Style | Minimum single insert | Canonical two-chord form; what chord 2 buys | Irreducible insert | Time needed |
|---|---|---|---|---|
| Bebop | V7(♭9) of B, or subV7 | ii–V of B: a guide-tone chain (7→3) across two root motions, and a rhythmic pickup | none characteristic | 2 beats per chord standard; ii–V = 1 bar (1+1 beat at fast tempos) (d) |
| Gospel | V7(♯9♯5) / V13 of B | V9sus4 → V7alt (suspension then alteration), or the "2-5 trick" (Piano With Jonny, c) | **walk-up** (needs ≥3 bass steps); 6-2-5-1 turnaround | passing chords on 8th/16th subdivisions: ½–1 beat each (c/e) |
| Brazilian | SubV7(♯11) or descending °7 | II cadencial + SubV7 (Chediak-school, b) | Jobim inner chromatic line (already in your guide) | half-bar in 2/4 typical (e) |
| Modal/post-bop | same-quality chord a semitone off B | two planed chords (approach from a minor third or a tone away) | quartal *diatonic* planing (one chord isn't heard as planing) | can be ½ beat (anticipations) (e) |
| Fusion | triad-over-bass a semitone off | triad pair over a pedal | pedal-point vamp with shifting upper triads | variable; often a bar+ (e) |
| Neo-soul | chromatic approach (maj9 or 13 a semitone above B) | iv borrowed then approach | staggered grace-note slides (one voice at a time) | 1 beat at 70–90 BPM is long in seconds (e) |
| Common practice | V(7) or vii°7 of B | predominant + dominant (iv6–V, N6–V) | **cadential 6-4 → V** (the 6-4 is a double suspension and cannot stand alone), Ger+6 → 6-4 → V, omnibus, LIPs | 6-4 on the *stronger* beat; ≥1 beat per chord (c) |

A two-beat budget rules out walk-ups, the omnibus, LIP fills and Ger+6–6-4–V. Inside two beats, offer one chord, or two chords at one beat each.

---

## 5. Reversibility

- **Target-anchored inserts** (V7, subV7, vii°7, CT°7, backdoor): the *device* survives reversal, but the *chord* changes because it is re-computed against A. Exception: vii°7 symmetry. The dim7 at rB−1 equals the dim7 at rA−1 when rA−rB ∈ {0, 3, 6, 9}, so `C7 ↔ F♯7` uses the same °7 both ways. **MECHANISM**.
- **Backdoor reversed** only works when A is major.
- **Descending passing diminished:** directional. `Fm11 → Gm11` needs the *ascending* passing °7 (F♯°7), a different device with a different motion (bass +1, upper voices +1).
- **Planing / constant structure, staggered semitone, common-tone hold, dim axis:** reversible. A staggered move reverses in mirrored order.
- **Omnibus:** reversible. Converging and diverging forms are both documented (OMT, c).
- **Cadential 6-4, augmented sixths, Neapolitan:** directional. A 6-4 must fall to its own V. An augmented sixth must expand; reversed it contracts and resolves nothing.
- **LIPs:** directional in suspension-based forms (7-6 chains descend; 5-6 chains usually ascend); parallel 10ths reverse freely.

---

## 6. Common-practice and "traditional harmony"

**Are they distinct?** The sources I found use "traditional harmony" to mean the *classical* curriculum, seen from inside jazz. Berklee's guitar text: "To those of you who have already been initiated into the world of traditional harmony, this might sound like heresy" (about jazz parallel voice-leading, c). Berklee Online: "You may have already learned about the modes if you have studied traditional harmony" (c). Fabbri and co-authors (arXiv:1412.6853, "Musical elements in the discrete-time representation of sound") write that "The 'traditional harmony' comprises conventions and stylistic techniques to create progressions with such chords" while "The 'functional harmony' ascribes functions to the three main chords" (c). None of these defines a jazz-internal "plain diatonic" tradition. My recommendation (e): implement **classical** as CP voice-leading norms (rules and prohibitions). Implement **traditional** as key-bound functional moves: secondary V, vii°7, ii–V, no tritone subs, no backdoor, no planing, triads or plain sevenths. The second kind *needs a key*, so your tool can only offer the key-free subset.

### Device notes

- **Applied dominant / secondary vii°7.** V7/x: dom at rB+7. vii°7/x: dim7 at rB−1. Target major or minor (c). Voicing (into Dm): A7 = A2 G3 C♯4 E4 → Dm = D3 F3 D4 F4? No: the cleaner form is A2 E3 G3 C♯4 → D3 D3? Use: A2 · C♯3 G3 E4 → D3 · D3 F3 F4 is poor. Use this: **A7 A2 E3 G3 C♯4 → Dm D3 D3? ** ⟶ final form: **A7: A2 · G3 C♯4 E4 → Dm: D3 · F3 D4 F4** (bass +5, G→F −2, C♯→D +1, E→F +1). Rule exception (OMT): "when the tonicized chord is itself a seventh chord… the secondary leading tone may resolve down by semitone into the seventh" (c). One-chord insert between arbitrary chords? Yes (it depends only on B).
- **Neapolitan sixth.** ♭II in first inversion, a predominant leading to V (often through the cadential 6-4). In C minor: D♭/F = F3 · A♭3 D♭4 F4 → (C/G) → G. Seen from the target, its root is rB+6. **How it differs from the tritone sub:** both have their root a semitone above the *tonic*, but N6 goes to **V** and has no seventh, so no tritone. SubV7 (D♭7 = D♭ F A♭ C♭) carries B/F and goes straight to **I**, with its C♭ acting as the leading tone. The jazzguitarlessons.net blog post "Chord Substitutions" calls the tritone sub "the classical Neapolitan Sixth for dummies. Uh, I mean, for jazz musicians!" (c). I hold that this conflates two functions (e). One-chord insert? Mechanically yes (target = major/dom); the Neapolitan *effect* needs a key.
- **Augmented sixths.** All three have their bass at rB+1, the augmented sixth's top note at rB−1, and a C at rB+5. The bass falls a semitone and the top rises a semitone, so the sixth expands to an octave on V (or on V's cadential 6-4). Pitches toward G:
  - It+6 = A♭2 C3 F♯3 (as a chord symbol: A♭7 no 5).
  - Fr+6 = A♭2 C3 D3 F♯3 (= A♭7♭5 = D7♭5).
  - Ger+6 = A♭2 C3 E♭3 F♯3 (= A♭7).

  OMT: "Dominant-seventh chords and German (and Italian) augmented-sixth chords are enharmonically equivalent". The difference is voice-leading: "seventh resolving down by step, augmented sixth resolving outward to 5̂" (c). **For your parser:** `A♭7 → G` is simultaneously Ger+6 → V and subV7 → I-of-G, with identical predicate (dom at rB+1 → maj) and identical voice motion. Encode one device and attach two style labels. CP-only requirements: the target is a V, usually without a seventh at arrival; the augmented sixth must expand; and Ger+6 → V gives parallel fifths (A♭–E♭ → G–D), which are usually avoided through the 6-4. Counterexample: Mount shows a Mozart sonata where the German sixth "resolves directly to V… the parallel fifths are concealed" (c). The writeup of Monahan's lecture quotes him saying the must-use-6-4 rule is "not true at all" (c). Fifths of this kind are known as "Mozart fifths" (Wikipedia, b).
- **Diminished seventh as pivot.** Any dim7 resolves as vii°7 to four roots, each a semitone above one of its notes, major or minor (OMT: "they can resolve four different ways into four different keys", c). It is a one-chord insert between *arbitrary* chords: choose the dim7 at rB−1. A is free. The "pivot" reading (a dim7 belonging to A's key) needs keys; the mechanism does not.
- **Pivot-chord modulation:** needs both keys, so the tool cannot offer it. **Common-tone modulation:** needs only |pcs(A) ∩ pcs(B)| ≥ 1, with the common tone held in the same register. Zero insert. Chromatic mediants: (maj, maj, 3|4|8|9) share exactly one tone.
- **Cadential 6-4:** the 6-4 is the target's root in the bass with a 4th and 6th above, i.e. the triad on rB+5 in second inversion. It resolves 6→5 and 4→3 (each −1 or −2) and sits on the stronger beat (c). Into G: G2 · C4 E4 G4 → G2 · B3 D4 G4 (C −1, E −2). Its major/minor quality follows the mode, which is a key decision. **Passing 6-4** (I – V6/4 – I6) joins a chord to its own inversion, with the bass stepping through a third. **Pedal 6-4** (I – IV6/4 – I) holds the bass. Neither can be triggered from root-only symbols, except the pedal 6-4 at interval 0.
- **Chromatic voice exchange and the omnibus.** OMT's converging omnibus starts from a root-position dom7: "The bass moves upward by semitone, while the voice with the leading tone moves downward by semitone… The remaining two upper voices maintain common tones" (c). G7 = G2 D3 F3 B3 → B♭7/A♭ = A♭2 D3 F3 B♭3 → Dm/A = A2 D3 F3 A3 → B♭7 = B♭2 D3 F3 A♭3. Predicate per segment: (dom, dom, 3) with two inserts. Diverging form: (dom, dom, 9). Twice in a row gives `C7 → F♯7`, with 5 inserts. Each step moves exactly two voices by ±1 and holds two.
- **Linear intervallic patterns.** Parallel 10ths between bass and soprano, or chains of 6/3 chords, *fill* a bass gap. OMT builds the Rule of the Octave from "parallel 6/3 chords only… nothing grammatically incorrect" (c). Mount names 6-10 and 10-7 LIPs (c). Number of chords = steps − 1. A diatonic fill needs a scale. Chromatic parallel 6/3s (OMT "parallel chromatic sequences") need nothing.

### Where common practice forbids what jazz does

1. **Parallel fifths and octaves:** forbidden. That outlaws So What planing and constant-structure root-position planing. Parallel 4ths are allowed only inside 6/3 chains (Wikipedia, b).
2. **Doubled leading tone:** forbidden. The applied chord's temporary leading tone is not doubled (c). Jazz voicings rarely double the 3rd either, but a jazz C7♯9 carries E against E♭, a cross-relation CP would reject.
3. **Augmented sixth:** must expand to the octave on V. Jazz lets the identical sonority land on I as a subV with no expansion rule.
4. **Sevenths resolve down by step:** jazz holds them (B♭ held as 11 in `C7♯9♯5 → Fm11`). CP would take B♭→A♭.
5. **Cadential 6-4 = dominant:** jazz has no equivalent obligation.

---

## 7. Summary records

Format: **Name** — Inserts — Explanation — Applies when — Needs — Style — Attribution/source — Voices into target.

1. **V7 of target (applied dominant)** — dom7 at rB+7 — "Play the dominant of where you're going." — `(*, maj|min|dom, *)`; not B ∈ {dim7, aug}; CP not hdim — nothing (the name "secondary" needs a key) — all styles — OMT "Applied chords" (c) — 3rd of insert +1 (to root) or −1 (to ♭7 of a dom/min target); 7th −1/−2 or held; bass −7/+5.
2. **Altered V into minor (`C7♯9♯5`)** — dom7(♯9,♯5) at rB+7 — "Make the dominant's tensions the target's chord tones." — `(*, min, *)`, best when A = min at rB+2 — nothing — gospel/jazz — Hear and Play (c); Piano With Jonny (c); pair-specific: (e) — one upper voice ±1 (E→E♭ or F); four held; bass −7.
3. **Tritone substitute** — dom7 at rB+1 — "Dominant a half step above, bass falls into the target." — `(*, maj|min|dom, *)`; direct pair `(dom, *, 11)` — nothing — bebop onward — Wikipedia "Tritone substitution" (b) — bass −1; 3rd/7th hold or ±1; colour tones −1.
4. **German sixth** — same pitches as #3 — "Augmented sixth expands to the octave on V." — `(*, maj, *)` CP: B must be V — key (for the name) — common practice — OMT; Mount (c) — bass −1, F♯ +1, C −1 (or held into 6-4), E♭ −1 (parallel fifths).
5. **French / Italian sixth** — A♭7♭5 / A♭7(no5) at rB+1 — as #4 — `(*, maj, *)` — key (for the name) — CP — Mount (c) — Fr: D held.
6. **Backdoor ♭VII7** — dom7 at rB+10 — "Approach from a whole step below." — `(*, maj, *)` (minor: separate Aeolian device) — nothing — jazz — your guide; (d) — 7th −1, 3rd +1/0, 5th −1/−2.
7. **Secondary vii°7 / dim-pivot** — dim7 at rB−1 — "Lead-tone diminished; four possible targets." — `(*, maj|min, *)` — nothing — CP, jazz, gospel — OMT (c) — root +1, 7th −1, others ±1/±2.
8. **Descending passing °7** — dim7 at rB+1 — "Diminished a half step above, everything slides down." — `(*, *, *)` (Chediak) vs `(min, min, 10)` only (Guest, per a forum report); best at i = 10 — nothing — Brazilian — Chediak/Guest via theses and a forum (b) — two voices −1, two held (minor target).
9. **Common-tone °7** — dim7 containing rB — "Hold the root, neighbour the rest." — `(*, maj|dom, *)`; min: split — nothing — CP, jazz ("Mood Indigo") — OMT (c) — root 0, others ±1.
10. **Dim axis (7♭9)** — none, or the shared °7 — "These dominants share one diminished chord." — `(dom, dom, 0|3|6|9)` — nothing — jazz — (e) — upper four 0; bass only.
11. **ii–V of target** — m7 at rB+2, dom7 at rB+7 — "Approach the target by its ii–V." — `(*, maj|min, *)` (hdim ii for minor in CP) — nothing — all — (d) — 7→3 chain.
12. **Chromatic planing / constant structure** — same quality at rB±1 — "Slide the whole shape." — `(Q, Q, any)` — melody (if present) — modal, neo-soul — Rawlins & Bahha, *Jazzology* (2005), via Wikipedia (b) — all −1 or +1.
13. **Quartal (So What) planing** — quartal shape at rB±1 — "Slide the fourths stack." — `(min-11-spellable, min-11-spellable, any)` chromatic; diatonic needs scale — key for the diatonic form — modal — your guide; (d) — all ±1.
14. **Staggered semitone (line cliché)** — Fm(maj7) or F7 — "Move one voice, then the other." — `(maj, min, 0)`, `(min, maj, 0)` (reverse order) — nothing — jazz/standards — (d) — one voice −1, then the other −1.
15. **Direct chromatic mediant (Dameron)** — none — "Just go; the common tone carries it." — `(maj, maj, 3|8)` — nothing — bebop — Learn Jazz Standards (c) — G held; others ±1/±2.
16. **Common-tone modulation** — none — "Hold the shared note." — `|pcs(A)∩pcs(B)| ≥ 1` — nothing — CP — OMT (c) — common tone 0.
17. **Neapolitan sixth** — maj triad at rB+6, 1st inversion — "Predominant; ♭2̂ falls to the leading tone." — `(*, maj|dom, *)` — key (for the effect) — CP — Wikipedia (b) — ♭2̂ −2 (dim. 3rd), ♭6̂ −1, bass +2.
18. **Cadential 6-4** — triad on rB+5, 2nd inversion — "Double suspension over the target's bass." — `(*, maj|dom, *)` — key (6-4 quality) — CP — OMT/learnmusictheory (c) — 6th −1/−2, 4th −1/−2, bass 0.
19. **Pedal 6-4** — maj/min triad on rB+5 over rB — "Upper neighbours over a held bass." — `(*, *, 0)` — nothing — CP — (c) — two voices ±1/±2, bass 0.
20. **Passing 6-4 / voice exchange** — V6/4 between I and I6 — "Bass passes, a top voice swaps." — needs inversion data — bass line — CP — (c) — bass ±1/±2 steps.
21. **Omnibus** — two chords per segment (B♭7/A♭, Dm/A pattern) — "Bass and one voice converge chromatically; two hold." — `(dom, dom, 3)` converging, `(dom, dom, 9)` diverging, `(dom, dom, 6)` twice — nothing (≥1 bar) — CP/romantic — OMT (c); Telesco via Wikipedia (b) — two voices ±1 per step, two 0.
22. **LIP fill (10ths, 6/3)** — n chords — "Parallel tenths fill the gap." — any; n = steps−1 — scale (diatonic) / none (chromatic) — CP — OMT, Mount (c) — all voices by step.
23. **Sus → alt (gospel two-chord)** — V9sus4, V7alt at rB+7 — "Suspend, then alter." — `(*, min|maj, *)` — nothing (≥2 beats) — gospel — Motifkit (c); pairing: (e) — 4th −1 to 3rd, then 3rd ±1.
24. **Chromatic approach from below** — Q(B) at rB−1 — "Parallel slide up into the target." — `(*, *, *)` — melody — jazz/pop — Wikipedia "Approach chord" (b) — all +1.

---

## Counterexamples to keep in the rule base

- Secondary leading tone *down* into a seventh (OMT, D7–G7–C) (c).
- Ger+6 directly to V, without the 6-4 (Mozart, per Mount; Monahan) (c).
- V7alt into a *major* target (G7alt → Cmaj7 is standard bebop vocabulary), against Hear and Play's "altered → minor" rule (d).
- `B♭7 → Cm`: the backdoor chord into minor (d).
- Approach chords from *below* (Wikipedia) (b).
- Hancock planes *up a minor third* (b).

## Disagreements between sources (encode as splits)

1. **Ger+6 resolution.** Textbook norm is via the cadential 6-4 (Wikipedia, Mount). Direct to V is attested (Mozart per Mount; Monahan).
2. **Descending passing °7 scope.** Chediak: any target a half step below. Guest: only IIIm7–♭III°–IIm7. The source for this split is a 2005 Cifra Club forum post, unverified (b).
3. **Augmented sixth function.** Predominant (OMT, Mount) vs "more like a tritone sub for V of V" (Usenet poster citing two disagreeing harmony books); Piston compares it to V/V (via Wikipedia).
4. **Neapolitan vs tritone sub.** Equated by the jazzguitarlessons.net "Chord Substitutions" post; distinguished by the activemelody forum, by VI-Control forum user "prodigalson" ("the Neapolitan 6th doesn't contain a tritone… it couldn't be considered a substitute dominant"), and by me (e).
5. **Altered dominant targets.** Gospel pedagogy says minor only (Hear and Play); jazz practice allows both.
6. **Lady Bird turnaround qualities.** Major 7ths ("common way") vs E♭7/D♭7 ("original"), per Learn Jazz Standards' turnaround workout.

## What I did not read / thin coverage

- **Not read at all:** Aldwell & Schachter, Kostka/Payne, Laitz, Caplin, Levine (only via Rawlins's MTO review), Mulholland & Hojnacki, Tymoczko's *A Geometry of Music* (only secondary descriptions), Goldenberg, Cohn, Telesco, Yellin, Ligon (snippets only), Chediak and Guest (second-hand only; the subagent found no scan), Griggs (only a Hear and Play page by Chuku Onyemachi), Kevin Gray, Shedrick Mitchell, Glasper analyses, Bruno Johnson, Collier, Holdsworth, Corea.
- **How I read what I did read:** OMT, Mount and Hear and Play passages were read from search excerpts or a partial fetch, not full chapters.
- **Thinnest areas:** fusion (essentially all construction), neo-soul (lesson blogs only), the Brazilian rules (no primary text), and every pair-specific attribution, since no source discusses these exact pairs.
- **Guitar:** practice differs. Four-voice drop-2 shapes force omissions, so the "one voice moves" counts above assume piano's five or six voices.
---

# Part three: recognising transition devices from MIDI notes


Most of the devices you list cannot be told apart from pitch classes alone. Your tool knows the target chord, and it can treat the pianist's lowest note as the bass, and those two things settle most of the collisions. What remains is one stubborn family: rootless dominant voicings, where a tritone sub and its original dominant, and the four dominants sharing one diminished-seventh collection, really are the same notes. The tool should name both readings there, not break the tie. I also found no published pedagogy for identifying a device from a voicing without a key. Ear-training curricula do teach recognition, but through the bass line and through hearing chords against a known key, and your tool has only the first of those.

**Legend.** Every substantive claim has a tag. **[M]** = MECHANISM: a structural fact that holds in every key and can be implemented. **[P]** = PRACTICE: a convention or habit that can only be quoted with attribution. After the tag comes a provenance grade: **a** = primary source read directly and quoted; **b** = primary source reported second-hand, or read only as a search excerpt; **c** = teaching source; **d** = standard pedagogy, no specific source; **e** = my own inference. Where (e) rests on pitch-class arithmetic, you can check it yourself. Examples are written low to high, with the chord symbol beside them.

## TL;DR

- **Most collisions resolve from things your tool already has.** The pianist's lowest note settles 6ths vs m7s, m6 vs m7♭5, sus vs slash, and upper structure vs its tritone mirror. The target chord settles common-tone vs dominant diminished, German sixth vs V7, Neapolitan vs subV, and chromatic mediant vs secondary dominant [M·e].
- **The real ambiguities are rootless dominants.** For any target T, the shell of V7/T and the shell of subV7/T are the same two notes. One diminished-seventh collection is also the rootless 7♭9 of four dominants a minor third apart, and with target C three of them (V, subV, backdoor ♭VII) plus vii°7 all resolve to C. Your tool can name the *function* (dominant into C) with confidence. It can name the *device* only if a bass note was played. The answer to ship is "both, and only the bass tells them apart" [M·e].
- **I found no pedagogy of identifying devices from voicings without a key.** Berklee's catalogue lists passing diminished chords, substitute dominants and upper-structure triads as ear-training topics. Radley's text, Coker's method and Karpinski all teach recognition through the bass line and the key or known tunes, and none of the sources I checked gives a device-specific "how to hear it" cue. For near misses, the transferable material is aural-skills grading practice: credit the right bass and the right function, and treat octave errors as minor [P·b].

## 1. What identifies each device from the pitches alone

**Ground rules your tool can implement.**

- **MIDI carries no spelling.** A♭ and G♯, or F♯ and G♭, are the same note number. So every distinction classical theory makes by spelling has to be made from motion and context instead: augmented sixth vs minor seventh, German sixth vs dominant seventh [M·e]. Temperley's pitch-spelling model makes the same point from the other side. Its third rule tells the system to "prefer TPC representations which result in good harmonic representations", which means spelling is an *output* of harmonic analysis, not an input [M·b, quoted via Meredith & Wiggins].
- **"Bass" means the lowest sounding note.** It is a physical fact of the MIDI [M·e]. Whether that note is the root the player *intended* is a convention. Levine's *Jazz Piano Book* "generally assumed that a bass player will be present to provide a root for the voicings" [P·c, encyclopaedia summary of Levine]. Your tool never has a bass player, so a rootless voicing is either a deliberate imagined-bass voicing or an omission. The notes cannot tell you which [M·e].
- **Pitch-class templates are definitional, not heuristic.** Pardo & Birmingham: "templates are not heuristic: the pitch relationships described in the template must hold for the tonal structure it models, by definition" [M·a]. A device, however, is a *relation* between a chord and its neighbours. So most device signatures need the target chord, which your tool does have [M·e].

**Feature matrix.** ✔ = the signature depends on this; (✔) = needed only to break a collision.

| Device | Pitch classes | Bass | Register / voicing order | Rhythm / placement | Next chord |
|---|---|---|---|---|---|
| Tritone substitution | ✔ dominant quality | ✔ root a semitone above target | (✔) lowest note vs ♯11 on top | — | ✔ root falls a semitone |
| Backdoor ♭VII7 | ✔ dominant quality | ✔ root a whole step below target | — | — | ✔ root rises a whole step |
| Secondary dominant | ✔ dominant quality | ✔ root a fifth above target | — | — | ✔ root falls a fifth |
| Passing diminished | ✔ dim7 set | ✔ chromatic bass line | — | (✔) weak-beat placement | ✔ plus the source chord |
| Common-tone diminished | ✔ dim7 set containing target root | (✔) | — | (✔) | ✔ |
| Chromatic approach / side-slip | ✔ same structure as target | — | ✔ parallel voice motion | (✔) short, pre-beat | ✔ |
| Upper-structure triad | ✔ triad plus shell | ✔ | ✔ triad on top, shell below | — | (✔) |
| Sus dominant | ✔ 4th present, 3rd absent | ✔ root | — | — | (✔) |
| Chromatic mediant | ✔ same quality | ✔ roots a M3/m3 apart | — | — | ✔ (relation of two chords) |
| Constant-structure planing | ✔ identical set-type, ≥2 chords | — | ✔ identical intervals between voices | ✔ succession | ✔ |
| Augmented sixths / Neapolitan / vii°7 / cadential 6/4 | ✔ | ✔ | (✔) | ✔ for cadential 6/4 | ✔ |

**What the target chord gives you, as one rule [M·e].** For a dominant-quality chord before target root T, the root interval defines the device. Root a fifth above T: secondary dominant (or V). Root a semitone above T: tritone sub. Root a whole step below T: backdoor. This test is decisive *only if a root is present*. A rootless voicing passes all three tests at once, because they share pitches (Collisions 1–3).

**What the source chord gives you [M·e].** The previous chord in your description is the chord *before the first chord on screen*, and that you don't have. But for the transition itself, the source chord is the first of the two chords you asked for, and you do have it. That is what separates an ascending passing diminished chord (bass line source–dim–target in semitones) from a secondary 7♭9.

## 2. The collisions

**A correction to two of your three examples first [M·e]:**

- **Rootless G7♭9 is B°7, not C♯°7.** G7♭9 is G B D F A♭, so rootless it is `B D F A♭`, which is B°7 (= D°7 = F°7 = A♭°7). C♯°7 (`C♯ E G B♭`) is rootless *A7♭9* (A C♯ E G B♭). The collision you have in mind is real, but it belongs to the other two diminished collections.
- **Cm6 and Am7♭5 share four pitch classes, not six.** `C E♭ G A` = `A C E♭ G`. With the ninth/eleventh added (Cm6/9 = Am11♭5: C D E♭ G A) it is five.
- **D♭7♯11 and A♭m7/D♭ are different chords.** D♭7♯11 is `D♭ F A♭ C♭ G`. A♭m7/D♭ is `D♭ A♭ C♭ E♭ G♭`, which is D♭11, a sus chord, in the same way that Dm7/G is G9sus. They differ in F (the third, dominant) against G♭ (the fourth, sus). The genuine collision is the third-less voicing `D♭ A♭ C♭ E♭`, which belongs to both (Collision 3b).

### Why this matters for your tie-break

Pardo & Birmingham ran into your problem in MIDI chord labelling and documented it. "If two templates generate the same score, they form an equivalence class, and the winner may be selected using any tie-resolution rule" [M·a]. They tested three rules: root weight, prior probability, and a diminished-seventh resolution rule. Together the three cut multiply-labelled segments from 9.45% to 1.68%, and raised mean accuracy from 84.54% to 88.66% [a]. But "tie breaking actually lowered the labeling score on excerpts 2, 16, and 20" [a]. Their prior-probability rule picked C major over C minor from corpus frequency, and "had the passage been in a minor key, 'C major' would have still been selected, and the result would have been incorrect" [a]. That is exactly what your conservative-first ordering does: a prior disguised as a decision [P·e]. Their own error analysis puts a ceiling on what tie-breaking can do: perfect tie-breaking "can be expected to eliminate three of the error classes… for a total 26% of the errors" [a]. Their grading also gives a precedent for naming both readings: "If the program returns multiple answers and the correct answer is among them, the point is divided by the number of guesses taken" [a].

Human experts don't converge on one label either. In Koops et al.'s expert annotations, agreement "decreases with increased chord granularity and is significantly lower when inversions are taken into account" [b]. A 2025 ISMIR paper by Poltronieri, Serra & Rocamora (Universitat Pompeu Fabra), citing Koops et al., reports "an inter-annotator agreement rate of 76% for the root note on four different annotations of a 50-song subset of the Billboard dataset", within a cited range of "76% [8] to 92% [9]". It also finds that "when annotators disagree, their chord labels tend to be harmonically related rather than randomly different" [b]. These are audio pop annotations, not jazz piano MIDI, so treat them as an existence proof that disagreement is built in, not as a rate for your setting [e].

### Enumerated collisions

Each entry gives: the notes, the readings, the classification, how it changes without a bass player, and the "what would have to be different" sentence.

**Collision 1. One diminished-seventh collection = four rootless 7♭9 dominants = vii°7.**
`B D F A♭` (B°7) = rootless G7♭9 = rootless B♭7♭9 (D F A♭ C♭) = rootless D♭7♭9 (F A♭ C♭ E♭♭) = rootless E7♭9 (G♯ B D F) [M·e].
- **The scale behind it.** These are the dominants a minor third apart inside one octatonic collection. Tymoczko lists the octatonic scale as containing "four dominant seventh chords, four minor seventh chords, four half-diminished seventh chords, two diminished seventh chords, two French-sixth chords" [M·b, excerpt].
- **Classification: genuinely ambiguous when no root is played.** With target C, four readings resolve to C: G7♭9 (V), D♭7♭9 (subV), B♭7♭9 (backdoor) and B°7 (vii°7) [M·e]. One forum teaching post lists the same family of resolutions to C (G7, B♭7, D♭7 and E7 from one diminished chord) [P·c, forum]. E7→C is the weakest of these as a "device" [P·e].
- **What does resolve.** Adding a bass note does.
- **Without a bass player.** This is your normal case. If the left hand's lowest note is one of B/D/F/A♭, the bass rule picks vii°7 or an inversion of it. That is a valid answer, but it may not be what the player meant [e].
- **Sentence:** "As played, this is B°7, a dominant into C. For the tritone sub, the bass needs to be D♭. For the backdoor, B♭. For a plain V7♭9, G."
- **Same mechanism in the other two collections [M·e].** `C♯ E G B♭` = rootless A7♭9 / C7♭9 / E♭7♭9 / F♯7♭9. `C E♭ G♭ A` = rootless D7♭9 / F7♭9 / A♭7♭9 / B7♭9.

**Collision 2. Tritone pair, guide-tone shell.**
`F B` = G7 shell (7, 3) = D♭7 shell (3, 7 = C♭).
- **Classification: genuinely ambiguous without a root, for every target [M·e].** The shell of V7/T is always the shell of subV7/T. So for target C, G7 is V and D♭7 is subV. For target G♭, D♭7 is V and G7 is subV. The target never breaks this tie. It only confirms dominant function.
- **What does resolve.** The bass does.
- **Sentence:** "This is the dominant into C either way. If you meant the tritone sub, put D♭ underneath. Over G it's the ordinary V."

**Collision 3a. Altered dominant vs lydian-dominant tritone sub.**
`F A♭ B E♭` = rootless G7(♭9,♭13) = rootless D♭9 (3, 5, 7, 9) [M·e].
- **The scale behind it.** G altered (G A♭ B♭ C♭ D♭ E♭ F) and D♭ lydian dominant (D♭ E♭ F G A♭ B♭ C♭) are the same seven notes: A♭ melodic minor [M·e]. Even the "root" doesn't help unless it is lowest. `F B E♭ G`, with G on top, is G7♭13 with the root on top, or rootless D♭9♯11. Only the lowest note counts [M·e]. That a root placed on top is not heard as the root is a register convention [P·d].
- **A source that agrees.** Wikipedia's "Tritone substitution" article says "the alt chord is equivalent to the tritone substitution with a sharp–eleventh alteration" [P·c].
- **Classification: genuinely ambiguous rootless; resolvable from the lowest note.**
- **Sentence:** "Same notes as D♭9♯11. To make it the tritone sub, the lowest note has to be D♭. With G lowest it's an altered V."

**Collision 3b. Third-less dominant vs sus.**
`D♭ A♭ C♭ E♭` = D♭9 (no 3rd) = D♭9sus (no 4th) = A♭m/D♭ [M·e].
- **Classification: genuinely ambiguous.** The target doesn't help, because both readings resolve the same way.
- **Sentence:** "Add F for a dominant, or G♭ for a sus. As it stands, it's both."

**Collision 4. Half-diminished / minor sixth / rootless ninth.**
`A C E♭ G` = Am7♭5 = Cm6 = rootless F9 [M·e].
- **A teaching source that states it.** One forum teacher states the parallel identity "Bm7b5 = Dm6 = G7" [P·c, forum].
- **Classification: resolvable from the bass** (A, C or F).
- **What the target does.** Target B♭ favours F9 (V). Target D7 leaves Am7♭5 (iiø of G minor) vs Cm6 (iv6 of G minor) genuinely ambiguous. They are also functionally equivalent predominants, so naming both costs nothing [M·e].
- **Sentence:** "If you meant the half-diminished ii, put A in the bass. With C lowest it's the minor-iv sound. Either way it sets up D7."

**Collision 5. Major sixth / minor seventh / rootless maj9.**
`A C E G` = Am7 = C6 = rootless Fmaj9 [M·e].
- **Classification: resolvable from the bass.** Before D7, Am7 (ii) and C6 (IV) are a functionally equivalent tie [M·e].

**Collision 6. Sus dominant, slash chord and the missing bass.**
`G F A C D` = G9sus = Dm7/G. F/G is the same object without the D [M·e].
- **Not really a collision.** Same pitch classes plus same bass means the same object. The names differ by convention.
  - Levine reportedly equates Gsus with F/G, which confused at least one reader who learned sus as "third replaced by fourth" [P·b, forum report of Levine].
  - A teaching site gives "F/G = LH: G · RH: F-A-C" and "Dm7/G = LH: G · RH: D-F-A-C" as sus voicings [P·c].
- **The real collision is without the G.** `D F A C` = Dm7 = F6 = rootless G9sus = rootless B♭maj9 [M·e].
- **Classification: resolvable from the bass if the player played one. If not, genuinely ambiguous** between "stayed on Dm7" and "G9sus with an imagined bass." With target C the dominant reading is more plausible, but not decisive [e].
- **Smaller case.** `G C D` (Gsus4) = `C D G` (Csus2), resolved by the bass [M·e].
- **Sentence:** "You played Dm7. If you meant the sus dominant, put G underneath it."

**Collision 7. Upper-structure triads and their tritone mirrors.**
`C E B♭ D F♯ A` = C13♯11 (US II over the C7 shell). Remove C and `E B♭ D F♯ A` = G♭7alt: the D triad is ♭VI of G♭ over the G♭ shell B♭/F♭ [M·e].
- **Classification: genuinely ambiguous rootless; resolvable from the bass.** With target F, C13♯11 is V and G♭7alt is subV [M·e].
- **Same mirror elsewhere [M·e].** `G B F E♭ G B♭` = G7♯5♯9 (US ♭VI). An E♭ triad over the F–B tritone is equally D♭13♯11 (US II over D♭).

**Collision 8. Upper structure vs slash chord vs inversion.**
`C D F♯ A` (D/C) = D7 in third inversion = C(add9,♯11) = a C-lydian colour [M·e].
- **A teaching source that flags it.** One teaching source: "D/C might imply D7 in 3rd inversion (C–D–F♯–A) or the polychord D major (D–F♯–A) over C major (C–E–G)" [P·c].
- **Classification: resolvable from the target and the voicing order.** Target G/B (bass C falls to B) makes it D7/C. A left hand of `C E B♭` under a D triad makes it US II on C7.
- **Notation differs between authors [P·c].** Terefenko: "A diagonal slash indicates that an upper-structure triad… is superimposed over a single bass note; a horizontal slash indicates that an upper-structure triad… is superimposed over a chord."

**Collision 9. German sixth = dominant seventh = tritone sub of V/V.**
`A♭ C E♭ F♯` (Ger+6 in C) = A♭7 [M·e].
- **What separates them.** A teaching text names the voice leading as the distinction: "seventh resolving down by step, augmented sixth resolving outward to 5̂… is the fundamental distinction" [M·c]. MIDI can't spell the F♯, so only the motion is visible [M·e].
- **Classification: resolvable from the target.** Target G: Ger+6, which is also A♭7 as subV/V, the same event in two vocabularies. Name it "tritone sub (German sixth in common-practice terms)." Target D♭: A♭7 as V [M·e].
- **Sentence:** "Into G this is the tritone sub of D7, which classical theory calls a German sixth. Into D♭ it's a plain V7."

**Collision 10. French sixth = two 7♭5 chords a tritone apart.**
`A♭ C D F♯` = A♭7♭5 = D7♭5 in second inversion = Fr+6 in C [M·e]. One encyclopedia source describes the French sixth as "the second inversion of II7♭5" [c].
- **Classification: genuinely ambiguous between subV/V and V/V, even with target G.** Both resolve to G. Only the bass separates them: A♭ lowest gives Fr+6 = A♭7♭5, D lowest gives D7♭5 [M·e].

**Collision 11. Whole-tone dominants.**
The collection C D E F♯ G♯ B♭ supports a 7♯5/9♯5 chord on all six roots [M·e]. `E G♯ B♭ D` = rootless C9♯5 = rootless F♯9♯5 (7, 9, 3, ♯5) [M·e].
- **Classification: genuinely ambiguous rootless** (V vs subV into F); **resolvable from the bass.**
- **How jazz uses it.** Tymoczko observes that "in jazz the acoustic and whole-tone scales almost invariably have dominant function" [P·b, excerpt]. So naming the function is safe and naming the root is not [e].

**Collision 12. Passing diminished = secondary 7♭9 = vii°7/x.**
`C♯ G B♭ E` (C♯°7) between C6 and Dm7 = rootless A7♭9 = vii°7/ii [M·e].
- **Classification: resolvable from the bass plus the source chord, both of which you have.** A bass line C–C♯–D makes it a passing diminished. Bass A makes it A7♭9 [M·e].
- **Three vocabularies, one function.** The jazz names (passing °7 / V7♭9 of ii) and the classical name (vii°7/ii) all describe a dominant into D [P·d].
- **Sentence:** "As a passing diminished chord this works only with C♯ in the bass between C and D. Over A it's the V of Dm."

**Collision 13. Common-tone diminished vs dominant diminished.**
`C E♭ G♭ A` (C°7) before C [M·e].
- **The rule that sorts every case.** The three diminished collections split the twelve pitch classes into three groups of four. The three notes T−1, T and T+1 around any target root fall one into each group. So every diminished seventh has exactly one relation to a given target [M·e]:
  - It contains T−1: the leading-tone/dominant family.
  - It contains T: common-tone.
  - It contains T+1: upper neighbour or descending passing.
- **Classification: resolvable from the target.** Before C, C°7 is common-tone, because its rootless-dominant readings (D, F, A♭, B) don't resolve to C.
- **Precedent.** Pardo & Birmingham's stepwise rule failed on exactly this case. It leaves "a tie between the four possible roots" when the chord "does not resolve by step (e.g., common-tone diminished chord)" [M·a].

**Collision 14. Chromatic approach / side-slip vs tritone sub.**
`D♭ F A♭ C♭` → `C E G B♭` (D♭7 → C7). The pitches are compatible with both readings [M·e].
- **What separates them.** With a C7 target, both shell voices fall a semitone (F→E, C♭→B♭), so even the voice leading is identical. That makes it **genuinely ambiguous** [M·e].
- **When the target is Cmaj7.** The guide tones behave like a tritone sub (F→E, C♭→B) [M·e]. If the player instead slides an exact copy of the target's structure (`D♭ F A♭ C` → `C E G B`), call it planing or chromatic approach: every voice moves −1 with identical intervals [M·e].
- **Classification:** resolvable from the voicing order plus the target, except when the target is itself a dominant.
- **Naming practice.** Calling D♭maj7→Cmaj7 a "tritone sub" is loose usage [P·d].

**Collision 15. Chromatic mediant vs secondary dominant triad.**
`E G♯ B` after C [M·e].
- **Classification: resolvable from the target.** If the next chord is A minor (a fifth below), call it V/vi. If not, chromatic mediant. A seventh (E7) tips it to dominant [M·e].
- **What can't be computed.** "♭VI modal interchange" vs "chromatic mediant" for A♭ after C depends on a key, which you don't have. Stop there and name the root relation [M·e].

**Collision 16. Quartal (So What-type) stacks.**
`E A D G B` = Em11, = A9sus over E, = G6/9 without G in the bass, = rootless Cmaj9(13), = D6/9sus [M·e].
- **Classification: genuinely ambiguous for intended root without a bass.** The lowest note gives "Em11" by rule only [M·e]. Report the structure ("quartal stack") plus the lowest-note reading [e].

**Collision 17. Neapolitan vs subV triad.**
`F A♭ D♭` (N6 in C) [M·e].
- **Classification: resolvable from the target.** Target G (or a cadential 6/4) gives N6. Target C gives ♭II→I, a tritone-sub triad [M·e]. The labels themselves are convention [P·d].

**Collision 18. Cadential 6/4 vs sus-type dominant.**
`G C E` (C/G) before G7 [M·e].
- **Classification: needs rhythm** (strong-beat placement) **plus the next chord.** Without meter it is genuinely ambiguous in label but not in function: both prolong the dominant [M·e]. Classical sources disagree on whether it "is" tonic or dominant, which I did not verify from primary texts [P·d].

**Collision 19. vii° triad vs rootless V7.**
`B D F` = B° = rootless G7 [M·e].
- **Classification: resolvable from the bass; same function.**

### Pattern across the list [M·e]

Every collision that survives the target chord is a symmetry. Either a tritone (V vs subV) or minor-third symmetry (octatonic/diminished), or a missing root. Once a root is present and lowest, nothing on this list survives the target-chord test, except the French-sixth pair, Collision 14 with a dominant target, and the cadential 6/4 (which needs rhythm).

## 3. Is there a pedagogy of identifying, rather than producing?

**Short answer: thin, and not in your form.** Recognition pedagogy exists for diatonic and common-practice harmony (harmonic dictation). It extends to jazz devices at the level of course catalogues. But nothing I found teaches how to name a device from a voicing without a key [P·b/e].

- **Karpinski (classical aural skills).**
  - In Deyoe's summary, Karpinski says the student "should be listening for harmonic progressions and function rather than trying to hear four separate melodies and should be able to strongly build things from the bass line" [P·b].
  - Timothy Chenette (*Music Theory Online* 27.2, 2021) writes that "a listener would hear each chord as a Gestalt rather than as a collection of separate notes; Karpinski 2000 describes this kind of hearing as the intended endpoint for training in harmonic hearing" [P·b].
  - The Texas State University thesis "Aural Skills Pedagogy: From Academic Research to the Everyday Classroom" disputes how much method there is: "Harmonic dictation: There is no procedure outlined for how to learn this skill," and "Karpinski fails to articulate an effective way to teach harmonic dictation" [P·c]. *Disagreement, see below.*
- **Berklee.**
  - The online course "details a step-by-step 'vertical' (from the root up) and 'horizontal' (using the song's key as a reference point) approach to hearing chord changes" [P·a]. The horizontal half needs the key your tool doesn't have [e].
  - The catalogue entries name the devices but not the cues:
    - ET-331: "secondary and extended dominants, II-V patterns, and passing diminished chords. Chord voicings containing one tension will also be covered."
    - ET-332: "substitute dominants… Voicings containing multiple tensions and upper structure triads will also be covered" [P·b, via subagent fetch].
  - These are the closest match to your question, but they list *what* is taught, not *how* a student identifies it [e].
- **Radley, *The "Real Easy" Ear Training Book* (Berklee's required text).**
  - The table of contents covers bass line, vertical and horizontal approaches, "The Vsus4 Triad," "The Tritone Interval" (the 3–7 interval, not tritone substitution), secondary dominants and modal interchange.
  - It does not mention tritone substitution, backdoor, passing diminished or upper structures [P·b].
  - Its method is bass-first: "Play the chords as you sing the root motion… Don't be surprised if a few non-diatonic chords throw you off track" [P·b].
- **Coker, *Hearin' the Changes*.**
  - Recognition comes through association with known repertoire. It codifies "harmonic traits" across hundreds of tunes so the student can "cognize progressions by ear" [P·b, publisher text].
  - Coker also coined "backdoor" for iv7–♭VII7–I [P·b]. The method depends on tune context, which your tool excludes [e].
- **Bruce Arnold, Aebersold, Wyatt/Schroeder.**
  - The Muse Eek pages describe key-centre-based drills ("hearing even complicated chord progressions in one key center") [P·b].
  - Aebersold's ear-training CD runs from intervals to "chord changes and progressions" [P·b].
  - Wyatt/Schroeder/Elliott's MI course lists "Secondary Dominants," "Chromatic Progressions," "Non-Diatonic Chord Qualities" [P·b].
  - None of these sources names a device-specific cue.
- **Popular teaching sites.** The only explicit device cue I found anywhere is for the tritone sub, and only on teaching sites: the bass "falls by half step: ii – ♭II7 – I" [P·c]. That cue is useless in your tool when the player omits the root [e].
- **MIR / computational jazz harmony.** It works on chord *symbols*, after identification has already happened.
  - Rohrmeier says plainly: "complex chord forms and upper structures… are not the focus of this text" [P·a].
  - Granroth-Wilding & Steedman parse lead-sheet chord sequences ("76 songs, ∼3k chords") and stress "considerable ambiguity in the grammar" [P·a, excerpt].
  - The symbolic MIDI labellers (Pardo & Birmingham) use six classical template classes and no jazz vocabulary [P·a].
- **One useful theoretical frame.** Rohrmeier's account of interpretation supports your "name both" finding. "Differences in the interpretation may be expressed in different analyses of the same surface chord (for instance, I vs. V/IV)." He also writes that the framework's essence "is not normative and not to distinguish grammaticality from ungrammaticality, but to express the relation between syntactic structure and its corresponding interpretation that the music affords ('hearing as')" [P·a].
- **His "Rückung" concept covers planing between your two given chords.** Rohrmeier: "such cases of Rückungen often appear in chromatically or diatonically ascending (or descending) chord sequences linking two stable chords that provide an outer frame" [P·a]. That is precisely your two-chord frame [e].

## 4. Partial and wrong attempts

**What exists.** All of it is classical, college aural-skills grading practice. I found no jazz source on feedback for voicing near-misses [P·b].

- **Kleppinger (UNL).** On register: students may "notate one or both voices in the wrong octave. I choose to award credit despite this kind of error." On weighting: "confusing V6/4 with V4/3 is a significantly smaller error than, say, identifying the middle chord as ii (implying a harmonic retrogression) or as IV (which matches neither the played bass note nor the harmonic progression)" [P·b, excerpt].
- **Daniel Stevens, "Symphonic Hearing: Mastering Harmonic Dictation Using the Do/Ti Test" (*Journal of Music Theory Pedagogy* 30, 2016).** "I often give partial credit when an incorrect dominant-functioning harmony is given, as long as the correct bass note and plausible figures are included" [P·b].
- **Karpinski's correction order** (via Deyoe): "1. Correct and evaluate the rhythms first 2. Correct and evaluate the pitches in light of the corrected rhythms 3. Evaluate other details of notation 4. Look for obvious sources of errors and offer meaningful, usable feedback" [P·b].
- **Chenette** has a "Nearly correct" group and reports systematic confusions between similar chords: a chord "often confused with the rather similar vii°6 and V" [P·b].
- **Error-detection research.** Students in band and choral studies detect rhythm errors more reliably than pitch errors. Instrumentalists listen more for rhythm, singers more for pitch [P·b].

**Near-miss taxonomy your tool can compute [M·e].**

1. **Subset.** n−1 of the n notes of a candidate, especially when the missing note is the root or fifth. A missing third or seventh changes the identity.
2. **Right pitch classes, wrong lowest note.** An inversion or rootless voicing.
3. **Right voicing, wrong octave.** Same intervals, register shifted.
4. **Whole voicing shifted ±1 semitone** onto a candidate.
5. **One note a semitone off.** Changes quality, e.g. m3 for M3, or 4 for 3 (sus vs dominant).
6. **One extra note.**

**Suggested order of mention (my synthesis of the grading practices above) [P·e].**

1. **Function.** Did it lead into the target as a dominant or predominant? Praise this first, following the JMTP author's "dominant functioning" credit.
2. **Bass/root.** The single feature that separates the most collisions (§2), and the one the JMTP author credits first.
3. **Defining tone.** The device's characteristic note: ♭9 for diminished-family chords, 4th for sus, the guide tones.
4. **Colour tones.**
5. **Register and spacing.** Lowest priority, following Kleppinger's octave credit.

**Example sentences** for your generator:
- "Right idea, tritone sub, but your bass is a step high: D instead of D♭."
- "That's the sus sound, but the G is missing underneath, so as played it's Dm7."
- "Right shape, a semitone off: that's D7, the tritone-sub shape is a half step lower."

**Counterexample to the "semitone off" rule [M·e].** A voicing shifted by a semitone often lands on a *different legitimate device*. G7 shifted up is A♭7, which is a valid tritone sub of D7 and a German-sixth sonority. So only call something a near-miss when no device matches at full score. Otherwise you will "correct" a player who chose a different, valid device.

## 5. Per-device records

Each record: **Signature** · **Needs** · **Collides with → tell** · **Counterexample**.

**Tritone substitution**
- **Signature:** dominant-quality set (M3 + m7 over a root) with root a semitone above the target root. The 3rd and 7th are the 7th and 3rd of V/target. Example: `D♭ F C♭ E♭` (D♭9) → `C E G B` (Cmaj7) [M·e]. Teaching sources stress the shared tritone and the half-step bass [P·c].
- **Needs:** pitches + bass + next chord.
- **Collides with:** V7 (Coll. 2/3a) → bass. Backdoor, V and vii°7 via the diminished family (Coll. 1) → bass. Chromatic approach (Coll. 14) → guide-tone vs parallel motion. German sixth (Coll. 9) → same event, name both.
- **Counterexample:** `F A♭ C♭ E♭` over a G bass. The upper notes spell D♭9, but the bass makes it G7alt, a V.

**Backdoor dominant (♭VII7, often after iv)**
- **Signature:** dominant with root a whole step below target; guide tones are the target's ♭6 and 2/9. Example: `B♭ A♭ D G` (B♭13) → `C E G B` [M·e]. Coker's "backdoor ii–V" is iv7–♭VII7–I [P·b].
- **Needs:** bass + next chord.
- **Collides with:** its tritone partner E7alt (same shell D/G♯) → bass, and the target (E7→C is not a standard resolution) [M·e/P·e]. Rootless B♭9 (`D F A♭ C`) = Dø7 = Fm6, i.e. the iv chord itself [M·e]. This mechanically matches the view that "♭VII7 is just a sub for the IV minor" [P·c]. Diminished family (Coll. 1).
- **Counterexample:** `F A♭ C D` before C. This could be backdoor B♭9 without its root, or simply iv6. Without the bass, call it "minor-iv family."

**Secondary dominant**
- **Signature:** dominant with root a fifth above the target root, where the target is not the tonic. Example: `A G C♯ E` (A7) → `D F A C` (Dm7) [M·e].
- **Needs:** bass + next chord.
- **Collides with:** its tritone sub (Coll. 2) → bass. Passing diminished (Coll. 12) → bass + source chord. Chromatic mediant triad (Coll. 15) → seventh present / next chord.
- **Counterexample:** `C♯ E G B♭` before Dm: this is A7♭9 rootless, but over a C–C♯–D bass it's a passing diminished.

**Passing diminished (ascending/descending) and common-tone diminished**
- **Signature:** a dim7 set. Its relation to the target root is fixed by which of T−1 / T / T+1 it contains (Coll. 13) [M·e]. Ascending passing: bass moves source root → T−1 → T in semitones. Example: `C E G A` (C6) → `C♯ G B♭ E` (C♯°7) → `D F A C` (Dm7).
- **Needs:** pitches + bass + source and next chords. Weak-beat placement is typical [P·d].
- **Collides with:** rootless 7♭9 dominants (Coll. 1/12) → bass. vii°7 → same pitches and function, different vocabulary.
- **Counterexample:** a C°7 voiced over D (`D C E♭ G♭ A`) before G is D7♭9 (V/V), not common-tone.

**Chromatic approach chord (single chord a semitone from the target)**
- **Signature:** same set-type and voicing intervals as the target, transposed ±1, with every voice moving by the same semitone. Example: `D♭ F A♭ C` → `C E G B` [M·e].
- **Needs:** pitches + voicing order + next chord (as played). Short, pre-beat placement is typical [P·d].
- **Collides with:** tritone sub when the target is a dominant (Coll. 14) → genuinely ambiguous. Planing → length (one chord vs a succession).
- **Counterexample:** `D♭ F A♭ C♭` → `C E G B` is guide-tone resolution (C♭→B common tone), so tritone sub, not a parallel approach.

**Upper-structure triad**
- **Signature:** a major or minor triad in the top voices, whose notes are tensions over a lower shell (3–7 tritone, or root). Example: `C E B♭ D F♯ A` (C13♯11, US II) [M·e]. Counts differ: Terefenko gives "five major and five minor" [P·c]. A secondary site attributes "six common upper structures" per dominant to Levine [P·b].
- **Needs:** pitches + register/voicing order + bass.
- **Collides with:** tritone mirror (Coll. 7) → bass. Slash chord / inversion (Coll. 8) → left-hand content + target.
- **Counterexample:** `C D F♯ A` → `B D G` is D7/C resolving to G/B, not an upper structure on C.

**Sus dominant**
- **Signature:** root + 4th + ♭7 (often 9, 13), with no major 3rd. Example: `G F A C D` (G9sus) [M·e].
- **Needs:** pitches + bass.
- **Collides with:** Dm7/G and F/G → synonyms. Dm7 / F6 when G is absent (Coll. 6) → bass. Third-less dominant (Coll. 3b) → genuinely ambiguous. Cadential 6/4 (Coll. 18) → rhythm + next chord.
- **Counterexample:** `G C E` before G7 has a "4th" (C) over G, but it is the cadential 6/4.

**Chromatic mediant**
- **Signature:** two chords of the same quality, roots a M3/m3 apart, which (for major triads a M3 apart) share exactly one note and fit no single diatonic collection. Example: `C E G` → `E G♯ B` [M·e].
- **Needs:** bass + the neighbour chords (a relation, not a single chord).
- **Collides with:** secondary dominant triad (Coll. 15) → next chord. Modal interchange → needs key, stop [M·e].
- **Counterexample:** `C E G` → `A♭ C E♭` → `G B D F`. In a key-aware analysis A♭ is ♭VI predominant. Your tool can only report the mediant relation.

**Constant-structure planing**
- **Signature:** at least two consecutive chords with identical set-type and identical intervals between voices, roots moving by a constant interval. Example: `E♭ G♭ B♭ D♭` → `D F A C` (E♭m7 → Dm7) [M·e]. Rohrmeier's Rückung examples include the middle section of "Well, You Needn't" [P·a].
- **Needs:** pitches + voicing + succession (rhythm) + next chord.
- **Collides with:** chromatic approach (length). ii–V chains → quality changes in a ii–V and not in planing [M·e].
- **Counterexample:** `D F A C` → `D♭ F A♭ C♭` changes quality (m7→7), so it is a ii–subV, not planing.

**Common-practice devices**
- **German sixth:** `A♭ C E♭ F♯` → G (often via C/G). Collides with A♭7 → target; with subV/V → same event (Coll. 9). One encyclopedia source says the German sixth "is enharmonically equivalent to a dominant seventh chord though it functions differently" [P·c].
- **French sixth:** `A♭ C D F♯` → G. Collides with D7♭5 / A♭7♭5 → bass only (Coll. 10).
- **Italian sixth:** `A♭ C F♯` = A♭7 without the fifth [M·e]. Same as German sixth.
- **Neapolitan:** `F A♭ D♭`. Collides with subV triad → target (Coll. 17).
- **vii°7:** `B D F A♭`. Collides with rootless V7♭9 (Coll. 1). In jazz, adding the G bass "yields the seven flat-9 chord" [P·c].
- **Cadential 6/4:** `G C E` before G. Needs rhythm (Coll. 18).

## Recommendations

1. **Replace candidate-order tie-breaking with a stated cascade [P·e; each step is M]:**
   1. **Bass identity.** Does the candidate's root equal the lowest note?
   2. **Target-resolution test.** Does the root motion to the target match the device's definition (fifth down / semitone down / whole step up / diminished partition rule)?
   3. **Source-chord test** for passing chords.
   4. **Characteristic-tone presence** (3rd vs 4th, ♭9, triad-over-shell layering).
   5. **Still tied: emit all survivors** with the function they share and an "if you meant X, then Y" sentence for each.
2. **Do not use priors or "conservativeness" as a hidden tie-breaker.** Pardo & Birmingham's prior-probability rule picked major over minor regardless of key and sometimes lowered accuracy. If you need a display order, label it as a convention [P·a/e].
3. **Report function separately from device.** In Collisions 1, 2, 3a, 7, 10 and 11 the function is certain ("dominant into C") while the device is not. Ship the certain part as certain [M·e].
4. **Implement the diminished partition rule** (Coll. 13). It is three lines of arithmetic, and it closes the gap Pardo & Birmingham reported for common-tone diminished chords [M·e].
5. **Consider an explicit "imagined bass" setting.** Without a bass player, rootless voicings are ambiguous between intent and omission. Letting the player state "I'm voicing for a bassist" turns many genuine ambiguities into bass-resolvable ones. Whether pianists *should* play roots without a bassist is convention, not mechanism [P·d].
6. **Order feedback as function → bass → defining tone → colour → register.** Check exact device matches before calling anything a near-miss [P·e].

## Disagreements between sources (flagged, not resolved)

- **What a sus chord is.** Levine (as reported by a forum reader) equates Gsus with F/G. Other teachers define sus as "third replaced by fourth". One teaching site treats sus chords as substitutes "for ii or V7 chords", "half way between a ii… and a V7" [P·b/c]. This matters for whether the tool calls G9sus a dominant.
- **What ♭VII7 is.** Coker (via encyclopedia) treats it as a "backdoor" *dominant*. Forum teachers argue it belongs to the minor-iv family ("the bVII7 is in the iv chord bin"; "just a sub for the IV minor") [P·b/c]. Rohrmeier's grammar gives the backdoor dominant its own rule (19) [P·b, excerpt]. The term "backdoor" is also used by Shelton Berg for an unrelated progression [P·c].
- **Altered dominant vs tritone sub.** Wikipedia's "Tritone substitution" article says they are "nearly identical", and that the alt chord "is equivalent to the tritone substitution with a sharp–eleventh alteration". Mechanically they share a scale (Coll. 3a), but the bass makes them different events [P·c/M·e].
- **Number of upper structures.** Five major plus five minor (Terefenko) vs "six common" per dominant (attributed to Levine) [P·b/c].
- **Slash vs polychord notation.** Terefenko's diagonal/horizontal convention vs teaching sites noting polychord symbols "which resemble slash chords" [P·c].
- **Labelling V4/3 vs vii°6.** Pardo & Birmingham's answer key labels a V4/3 between I chords as vii°6. The authors note "both choices serve the same functional role" [P·a]. This is a common-practice cousin of your Collision 1.
- **Karpinski's harmonic-dictation method.** Summaries credit it with a bass-first, function-first approach. The Texas State thesis "Aural Skills Pedagogy: From Academic Research to the Everyday Classroom" says no procedure is outlined [P·b/c].

## What I did not read / thin coverage

- **Read directly:**
  - Pardo & Birmingham (2002), the labelling sections in full.
  - Rohrmeier (2020), the first ~14 pages. I did not read the substitution rules (tritone sub, rule 19 backdoor) in full; claims about them come from excerpts.
  - The Berklee Online course page.
- **Read as search excerpts or second-hand:**
  - Koops et al.
  - Temperley (via Meredith & Wiggins and Dannenberg's review).
  - Tymoczko (handouts and articles, not *A Geometry of Music*).
  - Harte et al.
  - de Haas / HarmTrace (documentation only).
  - Granroth-Wilding & Steedman (abstract and ICMC excerpt).
  - Karpinski (reviews and summaries, not the books).
  - Chenette.
  - Kleppinger and the Stevens JMTP article (excerpts).
  - Berklee catalogue entries, Radley's table of contents, Muse Eek and Aebersold listings (via subagent).
- **Not read at all:**
  - Ottman/Rogers.
  - Benward & Kolosick.
  - Hal Crook.
  - Levine's books, so all Levine claims are second-hand.
  - Wyatt/Schroeder beyond a retailer contents list.
  - Lucas Pickford / Open Studio.
  - Forte.
  - Cohn and neo-Riemannian theory.
  - Harasim's Jazz Harmony Treebank beyond an excerpt.
- **Thin areas:**
  - Device-specific aural cues: none found beyond the tritone-sub bass line.
  - Jazz-specific feedback on near-miss voicings: none found.
  - Any study of how listeners actually resolve these collisions in jazz piano: none found.
- **Most of the collision analysis is pitch-class arithmetic (grade e).** It is verifiable and key-independent, but no source I read enumerates these collisions as a set.
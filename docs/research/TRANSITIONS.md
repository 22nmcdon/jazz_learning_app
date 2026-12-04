# Research: how two chords are joined

**What this file is.** A research report the project owner commissioned on how
each jazz-derived style gets from one chord to the next, kept here whole. It is
transcribed from the conversation in which it was delivered; if a discrepancy
ever matters, that conversation is the original.

**What this file is not.** Authority, and not yet a specification either. The
bar for anything here reaching the engine is in `CLAUDE.md`:

> A rule enters the engine when it is **structurally derivable** or **confirmed
> by a counterexample somebody played**. Research is evidence, not authority.

**Nothing acts on it yet, and that is the honest state.** The transition
trainer is the one part of the drill plan still open, deliberately: the styles
are to be taken one at a time, each asked about first. So unlike
`research/OMISSION.md` — which arrived while the drill rule was already
shipping and could therefore be checked clause by clause against code — this
one is read in advance. What follows is the reading, not a verdict.

---

## What it corroborates: most of the device list is already in the engine

The report is organised by style. The engine is organised by *what a
substitution does*, and the two inventories overlap almost completely. Every
row below is a device the report names and a mechanism `Reharmonizer.cpp`
already holds:

| The report's device | What the engine already calls it |
|---|---|
| Tritone substitution — D♭7 for G7, sharing B/F | `Tritone substitution`, `Tritone ii-V` |
| The tritone sub re-spelled as a major 7th — Shorter's and Glasper's `D♭maj7♯11` | `Tritone major seventh` |
| Backdoor — `iv7–♭VII7–I`, Coker's cell | `Backdoor ii-V` |
| A diminished chord a semitone below the target, "a dominant in disguise" | `Diminished passing chord`, `Diminished-cycle dominant` |
| Approaching any target from a half-step away | `Chromatic approach dominant`, `Chromatic ii-V approach` |
| Gospel's "2-5 into the 4", and chains of them | `Secondary dominant` |
| A triad over the dominant — `A/G7` for `G13♯11` | `Upper-structure triad` |
| The sus dominant — `G13sus4` where `G7` was written | `Suspend the dominant` |
| Corea's chromatic mediants | `Chromatic mediant` |
| Borrowing from the parallel minor | `Modal interchange`, `Modal colour` |
| Inversions under held harmony | `SubstitutionFamily::bassMotion` |

That is a useful finding on its own: **the transition trainer is mostly a
re-aiming of machinery that exists**, which was the owner's own observation
about why `transitionsBetween` belongs in core rather than in a drill file.

**What is in the report and not in the engine**, for the record: Coltrane
substitution (key centres a major third apart), the gospel walk-up as a *chain*
of inverted triads under a rising bass, the augmented line cliché
(`C → C+ → C6 → C7`), constant-structure and quartal planing, slash-chord
re-spelling (`C/D` for a `Dm11`), the shout bass, and negative harmony.

**And one structural difference that no amount of device inventory closes.**
Every substitution in the engine *replaces a bar's chord*. A transition
*inserts between two chords that both stay*. The question changes with it: a
reharmonisation asks "what else could this bar be", a transition asks "what
goes in the gap, and how many chords have I got room for". That is the
generalisation `transitionsBetween` has to make, and the report's style-by-style
organisation does not make it — see below.

---

## What it does not cover

Four gaps, in the order they would block work. The first two are the serious
ones, and both come from the same cause: **the report is written for a
composer choosing a style, and a trainer is handed a chord pair.**

**1. Common-practice harmony is absent entirely.** The hint options the trainer
was specified with are *classical, jazzy, one chord, two chords, traditional
harmony, gospel*. Six styles; the report covers the jazz four and neither
classical one. There is no secondary dominant in the common-practice sense, no
Neapolitan sixth, no augmented sixth, no diminished seventh as a pivot, no
pivot-chord modulation, no cadential 6-4. The word "classical" appears three
times in the report and every one is biographical — Smallwood at Howard, Corea
reading Berg and Hindemith, Gismonti's pianism — never a device. A player who
picks *traditional harmony* would get nothing.

**2. Every worked example is a cadence, and almost every one lands on a
tonic.** The report answers `Dm7 → G7 → Cmaj7` eleven times over, once per
style, which is genuinely the right spine for a *reference*. But a trainer
deals arbitrary pairs, and the pair the owner specified it with is
**`Gm11 → Fm11`** — a whole step down, minor to minor, no tonic in sight, with
`C7♯9♯5` as their own answer. That pair, and non-cadential motion generally,
appears nowhere. Nothing in the report says which of its devices even *applies*
when the target is not a tonic: a backdoor needs a major target, a tritone sub
needs a target a semitone under the sub's root, planing needs nothing at all,
and the report does not sort them that way.

**3. One chord versus two is never labelled.** It is a hint option, and the
report's examples run from one insert (`C → D♭7 → C`) through two
(`C → B♭/D → C/E → F`) to six (the vamp build into IV) without ever saying
what the *minimum* is for a style — which is exactly what a trainer has to ask
for, because the room between two chords is a bar or two beats, not a
progression.

**4. It is production-only; the app also has to read.** The trainer's harder
half is marking: the player plays something between the two chords and the app
names what they did, which is what `recogniseSubstitution` already does for a
single bar. Naming a device from the notes is not the inverse of the report's
advice — several devices produce the same pitch classes, and the report never
addresses which are distinguishable from the sounding notes alone.

The prompt commissioning all four is in the conversation this file came from.

---
# How Jazz Styles Move Between Two Chords: A Style-by-Style and Artist-by-Artist Guide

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
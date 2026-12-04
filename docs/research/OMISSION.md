# Research: chord-tone omission

**What this file is.** Two research reports the project owner commissioned on
which notes of a chord may be left out, kept here whole so that the rules in
the engine can be checked against the evidence they came from. They are
transcribed from the conversation in which they were delivered; if a
discrepancy ever matters, that conversation is the original.

**What this file is not.** Authority. Both reports are candid that most of
their primary sources were not read directly, and the second one grades every
claim for provenance precisely so a reader can tell a documented practice from
an inference. The bar for anything here reaching the engine is in `CLAUDE.md`:

> A rule enters the engine when it is **structurally derivable** or
> **confirmed by a counterexample somebody played**. Research is evidence, not
> authority.

The second report adds the distinction that makes this usable at all, and it is
worth repeating before anything else: **"is this voicing idiomatic" and "do
these notes spell this chord" are different questions.** The engine answers the
second. Advice of the first kind is an annotation, and encoding it as an
identity rule is how a practice tool starts marking real playing wrong.

---

## What became code, and what did not

| Claim | What happened | Where |
|---|---|---|
| The 5th goes first; an altered or quality-defining 5th stays | already true — any non-natural 5th is `essential` and required | `ChordSymbol.cpp` |
| The root goes when a bass supplies it | already true, and sharper: the engine asks the *shape*, since a drill names it | `VoicingAnalyzer::expectsRoot` |
| Guide tones stay; the 6th stands in for the 7th on tonic chords | already true | `ChordSymbol::guideTones` |
| dim7 keeps all four notes | already true — all four are `essential` | `ChordSymbol.cpp` |
| Omit the 11th on a 13th chord | structurally true: `C13` carries no natural 11th at all | `ChordSymbol.cpp` |
| A dominant 11th's 3rd is omitted by default | **encoded.** Not required in either setting, gated on the 11th sounding | `eleventhStandsInForTheThird`, `Drill.cpp`, `VoicingAnalyzer.cpp`, `Voicing.cpp` |
| The natural 11 over a major 3rd is the textbook avoid note | **encoded** as a proximity-aware finding, named by interval | `VoicingAnalyzer.cpp` |
| m7♭5 with the 11th in place of the ♭3 is a documented variant | **encoded** as a loose-mode omission, the one case outside sus and the dominant 11 | `Drill.cpp` |
| m7♭5 required tones are ♭3 + ♭5 + ♭7 | already true, and the strict reading still demands all three | `Drill.cpp` |
| The 6th never substitutes for the 3rd | already true — nothing in the engine ever did | — |
| The 13th replaces the 5th, not the 7th | already true of the generator's slot patterns | `Voicing.cpp` |
| **"Replace, don't just delete"** (9 for the root, 4 for the 3rd, …) | **declined.** Requiring a 9th whenever the root is absent rejects `B♭–F–C` over Gm11, which the owner played, and `E♭–A–D` over F7, which is their most common F7 left hand — 7-3-13, no root and no 9th. The second report independently reaches the same conclusion | `DrillTests.cpp` |
| Keep the 5th on m6 / 6 chords | **declined** as a spelling rule. `Cm6` and `Am7♭5` are the same six pitch classes, so no single omission disambiguates them — the bass does. The engine accepts and names what the notes read as on their own | — |
| The Dorian 6th as an avoid note | **declined** — the first report flags it as contested and the second finds the sources split | — |
| ♭13 implies a natural 5th; ♯5 means there is none | **declined** for now: a notation question for the parser, and both reports say the two produce identical voicings in practice | `docs/HANDOFF.md` |
| The 3rd must sit below the ♯9 on a 7♯9 | **declined** — a register rule, and a drill deliberately does not mark register | — |
| A 9th, a 6th or a ♯9 standing in for the 3rd | **declined.** The second report finds no method-book support, and shows why: a ♯9 without the 3rd *is* a minor 3rd, so it spells m7 | — |
| Three verdicts — SPELLS / IMPLIES / SPELLS-SOMETHING-ELSE | **already the design**, expressed differently: met in strict / met in loose with the reason / rejected with `ChordIdentifier`'s own name for the notes | `Drill.cpp` |
| "Do not assume the bass is the root" (Levine) | **recorded.** It is the same gap as `ChordIdentifier` having no context | `docs/HANDOFF.md` |
| Sources disagree about whether a sus chord may hold its 3rd | **left as a disagreement.** The engine's strict reading follows Nettles/Graf and its loose reading follows Levine, which is the honest encoding of a split | `Drill.cpp` |

Two things the checking turned up that neither report raised, both fixed: a 6
alongside a seventh was tagged as a guide tone, so `C6maj7` answered with three
guide tones where `Cmaj13` answered with two; and excusing a dominant 11th's
3rd on the symbol alone let a plain C9 pass a strict C11 drill, which is why
every clause is gated on the 11th having actually sounded.

---

# Part one: chord-tone omission across chord types

*Which notes you can drop and why — jazz-focused reference.*

The short answer: in jazz the perfect 5th is the first note to drop, the root is
second (it can go whenever a bass player or the context supplies it), the 3rd
and 7th are kept by default, and upper extensions are dropped when they clash
with something more important. Every exception to this order comes from one
rule: **a note can be omitted only if the chord's quality and function survive
without it.** That is why an altered or quality-defining 5th (m7♭5, dim7,
augmented, 7♯5, m6) usually has to stay, and why the 3rd is dropped on purpose
in dominant 11 chords, sus chords and power chords.

## TL;DR

- **Omission order in jazz:** perfect 5th → root (when bass covers it) →
  non-defining extensions. The 3rd and 7th (guide tones) stay unless the chord
  is deliberately suspended. Open Music Theory says "omitting the fifth of the
  chord is almost always perfectly acceptable" and "the seventh and root are
  hardly ever omitted" — the latter meaning when no bass is present.
- **The 5th stays when it is altered or defines quality:** keep it in m7♭5,
  dim7, augmented, 7♯5/maj7♯5, 7♭5 and (preferably) m6. Drop the natural 5th
  whenever a ♯11 or ♭13 is present. The 3rd is dropped on purpose in dominant 11
  chords (→ 9sus4 or IV/V-type slash chords), sus chords and power chords. It is
  optional in m11, where the whole-step clash with the 11th is mild.
- **Each voicing system is an omission policy:** shells (1-3-7 / 1-7-3) drop the
  5th and extensions; Bill Evans/Wynton Kelly rootless A/B voicings (3-5-7-9 /
  7-9-3-5, or 3-13-7-9 / 7-9-3-13 on dominants) drop the root and swap the 9th
  for the root and the 13th for the 5th; big-band four-part writing keeps 3 and
  7 and spends the other two voices on tensions; classical SATB drops the 5th of
  a root-position V7 and doubles the root, and almost never drops the 3rd.

## Key findings

1. **The hierarchy of chord tones has one rationale: information content.** The
   3rd sets major or minor. The 7th (or 6th) sets the seventh-chord family and,
   on a dominant, forms the tritone with the 3rd that creates tension and
   resolution. The root names the chord and anchors it. A perfect 5th adds
   almost nothing that the root has not already given you: it is partial 3 of
   the root's harmonic series, so it "tends to strengthen the root of the chord
   without adding much character on its own" (Open Music Theory, Megan
   Lavengood).
2. **The bass player is what makes dropping the root possible.** Open Music
   Theory: "omitting the root runs the risk of destabilizing the entire chord.
   However, if there is a bass player in the performing ensemble, you may
   deliberately omit the root." Wikipedia's article on Levine's *The Jazz Piano
   Book* notes that in that book "it is generally assumed that a bass player
   will be present to provide a root for the voicings that are discussed."
3. **Extensions replace omitted chord tones one for one.** The 9th (or ♭9/♯9)
   replaces the root. The 13th (or ♭13, ♯5, ♭5, ♯11) replaces the 5th. The 6th
   can replace the 7th on major and minor chords. The 4th/11th or 2nd can
   replace the 3rd, which makes the chord suspended.
4. **Avoid notes drive the omission of extensions.** A natural 11 a minor 9th
   above a major 3rd is the classic clash. Common practice is to omit the 11th
   on dominant and major 13th chords, or to raise it to ♯11 on major chords.
5. **Classical part-writing agrees on the 5th and differs on the root and 3rd.**
   In SATB the 5th of a root-position V7 may be omitted with the root doubled.
   The 3rd is almost never omitted. Jazz routinely drops the root and sometimes
   deliberately drops the 3rd.

## Master reference table

Spellings on C. "Omitted" means commonly or acceptably omitted in jazz comping.

| Chord | Full spelling | Commonly omitted | Essential to keep | Notes |
|---|---|---|---|---|
| Major / minor triad | C E G / C E♭ G | 5th | R, 3rd | Never drop the 3rd: it is the only note setting major vs. minor |
| Power chord (C5) | C G (C) | 3rd (by definition) | R, 5th | Neither major nor minor; survives distortion |
| sus4 / sus2 | C F G / C D G | 3rd replaced; 5th optional | R, 4th (or 2nd) | Adding the 3rd makes it add4/add9 |
| Major 7 | C E G B | 5th; R with bass | 3rd, 7th | 6 often replaces maj7 on tonic chords |
| Dominant 7 | C E G B♭ | 5th; R with bass | 3rd, ♭7 (the tritone) | Rootless A 3-13-♭7-9, B ♭7-9-3-13 |
| Minor 7 | C E♭ G B♭ | 5th; R with bass | ♭3, ♭7 | The most forgiving chord; the 11th is not an avoid note here |
| Half-diminished | C E♭ G♭ B♭ | R (with bass) | ♭3, **♭5**, ♭7 | Without the ♭5 it is just a m7; guitar shells do this anyway |
| Diminished 7 | C E♭ G♭ A | usually nothing | all four | Symmetrical; every note is equally "root" |
| Minor-major 7 | C E♭ G B | 5th; R with bass | ♭3, maj7 | The 5th is often kept on a tonic minor |
| Augmented triad | C E G♯ | only R | 3rd, **♯5** | "The root is the only optional note in an augmented seventh chord" |
| 6 | C E G A | 5th (cautiously) | 3rd, 6th | Without R and 5, C6 reads as an Am7 inversion |
| Minor 6 | C E♭ G A | R with bass | ♭3, 6th (5th preferred) | The perfect 5th distinguishes m6 from Am7♭5 (same notes) |
| Dominant 11 | C E G B♭ D F | **3rd**; 5th; sometimes 9th | R, ♭7, 11 (+9) | Major 3rd vs. 11 = minor 9th; played as C9sus4 |
| Minor 11 | C E♭ G B♭ D F | 5th first; 9th often; ♭3 sometimes | ♭7, 11, ♭3 (preferably) | Without the ♭3 it equals C9sus4; minor comes from context |
| Maj7♯11 | C E G B F♯ | natural 5th (clashes with ♯11) | 3rd, 7th, ♯11 | The 5th omission is rarely written in the symbol |
| Dominant 13 | C E G B♭ D F A | **11th**, 5th, often 9th | 3rd, ♭7, 13 | Keep the 13 above the 7th or it reads as a 6 |
| 7alt | C E B♭ + alterations | **R and natural 5th** | 3rd, ♭7, ≥1 alteration | The altered scale has no natural 5th |
| 7sus4 / 9sus4 | C F G B♭ (D) | 3rd (by def.); 5th optional | R, 4, ♭7 | "Jazz sus" = ii-over-V in one chord |

## Voicing systems as omission policies

| System | Kept | Dropped |
|---|---|---|
| Shell (1-3-7 / 1-7-3) | R, 3, 7 | 5 and all extensions |
| Freddie Green three-note | R, 3, 7 — often just 3 or 7 sounding | 5; all extensions and alterations |
| Rootless A/B (Evans, Kelly, Garland; codified by Levine) | 3, 7 + 9 and 5-or-13 | R (and 5 on dominants) |
| So What / quartal | 1-4-♭7-♭3-5 | 9 (and 3 when re-rooted) |
| Drop-2 / drop-3 (guitar) | 3, 7 + two of R/5/extensions | 9 for R; 13/♭13/♯5 for 5; 6 for 7; 4/2 for 3 |
| Upper-structure triads | 3, 7 (± R) + triad | 5 |
| Big-band four-part block | 3, 7 + two tensions | R and 5 |

**Tritone substitution works because the guide tones are the essential notes.**
G7 and D♭7 share B and F, with the 3rd and 7th roles swapped. Once the root and
5th are omitted, a rootless dominant voicing is literally the same keys for both
chords; only the bass decides which you hear. That is the theoretical reason
rootless voicings exist at all.

## Recommendations the report made

- **Omission order as a default algorithm:** (1) drop the perfect 5th, unless it
  is altered or the chord is m6/dim7/augmented/m7♭5; (2) drop the root if a bass
  is present; (3) drop any avoid-note extension; (4) drop the least
  characteristic remaining extension. Stop before the 3rd and the 7th/6th,
  unless the chord is meant to be suspended.
- **Replace instead of just deleting.** Fill the root's slot with the 9, the
  5th's with the 13, the 3rd's with the 4 only if you intend a sus sound.
- **For m11:** default to ♭3-♭7-9-11 or the So What spacing. Omit the ♭3 only
  when the bass and function clearly establish minor.
- **For dominant 11:** omit the 3rd and write it as 9sus4 or a IV/V slash chord.
- **For notation:** write ♯5/♭5 when the altered 5th must sound, ♭13/♯11 when it
  is a tension over a (probably omitted) natural 5th.

## Caveats, in the report's own words

- Several requested primary texts (Levine's books, Ligon, Terefenko, DeGreg,
  Mantooth, Berklee's harmony texts, Aldwell & Schachter, Kostka & Payne) were
  **not read directly**. Their positions are reported through secondary
  channels: Wikipedia articles citing them, the *Music Theory Online* review of
  Levine, Learn Jazz Standards, and open textbooks in the same tradition.
  Attributions to Levine are secondhand.
- Forum and blog sources are cited only as evidence of practitioner habit, not
  as authority.
- "Commonly omitted" describes stylistic norms, not acoustic necessity.
- Register matters as much as omission. A full chord voiced low can sound worse
  than a three-note shell.

---

# Part two: guide-tone omission

*What still spells the chord, what only sounds idiomatic.*

Commissioned to answer the question part one left open: when may a **guide tone**
be omitted, and what can stand in for it? This is the report that changed a
verdict in the engine.

> The single most important finding is that only the m7♭5 has a documented,
> named practice in which the 3rd is dropped and the 11th takes its place:
> Earl MacDonald's "Bill Evans style" left-hand voicings, D–G–A♭–C or
> A♭–C–D–G on Dm7♭5. Even that practice keeps the root inside the voicing.
> Outside sus chords and that one m7♭5 case, I found no method-book or
> transcription support for any tone replacing the 3rd. The 6th stands in for
> the 7th, never for the 3rd, and only on tonic-type major and minor chords.

## How the report labels its own claims

**Claim type**
- **[SPELLING]** — a fact about which chords a pitch set literally names. The
  tool can encode these.
- **[IDIOM]** — a claim about what players do or recommend. The tool must not
  encode these as identity rules.

**Provenance**
- **(a)** a named, documented practice.
- **(b)** a transcription of a specific recording.
- **(c)** a method book actually opened, or an excerpt from one.
- **(d)** a teaching site, academic article or forum.
- **(e)** the report's own inference, including all pitch-set enumerations.

## Key findings

1. **No source treats the 3rd and 7th as freely omittable with any replacement
   except sus (4 for 3) and 6 for 7.** [IDIOM · c/d] Berklee's "basic chord
   sound" table (Randy Felts, *Reharmonization Techniques*, excerpt):

   | Chord type | Basic chord sound |
   |---|---|
   | Triads | 3, 5 |
   | 6th chords | 3, 6 |
   | 7th chords | 3, 7 |
   | Dominant 7sus4 | 4, 7 |
   | Minor 7(♭5) | ♭3, ♭5, ♭7 |
   | Augmented 7th | 3, ♯5, ♭7 |
   | Diminished 7th | ♭3, ♭5, °7 |

2. **The m7♭5 is the one chord type for which a documented left-hand system
   swaps the ♭3 for the 11th.** [IDIOM · d] MacDonald, in a signed 2011 comment:
   "many pianists play the following two half diminished voicings, for example:
   1 11 b5 b7 or b5 b7 1 11." A reading of his handout says the same: "When a
   voicing has a natural 11th … it appears instead of the 3rd. (This happens
   with one chord type, the half-diminished chord with natural 11th.)"

3. **The bass is not a reliable resolver, according to Levine.** [IDIOM · c]
   *How to Voice Standards at the Piano: The Menu* (Sher, 2014): "Don't think
   for a moment that a bass player's note determines whether the chord is
   intended to be D-7 or Bb… Bass players don't play the roots of chords all the
   time." **The tool should take the bass as an input but must not assume it is
   the root.**

4. **Sources disagree sharply on sus chords.** [IDIOM · c/d] Nettles & Graf
   (snippet): "The 3rd should not be in a suspended 4th chord." Levine: "It is a
   well-known myth that 'the 4th takes the place of the 3rd in a sus chord'…
   listen to Herbie Hancock playing an Ebsus chord on the bridge of Maiden
   Voyage, with G, the 3rd, on the top of the voicing." Rawlins, reviewing
   Levine in *Music Theory Online*: "If the third is present… it is not clear
   what justifies… calling it a sus chord."

5. **Several chord pairs are the same pitch set, and only the bass or the
   function separates them.** [SPELLING · e, confirmed by sources] m6 and m7♭5
   (Barry Harris: "Cm6 with the six in the bass gives the Am7b5 chord"); maj6
   and m7; m7♭5(11) and 7sus♭9 (MacDonald: "Dmi7(b5)/G = G Phrygian");
   MacDonald's five-way identity "F13 = Cmi6 = Ami7(b5) = Ebmaj7(#11) =
   B7(alt)".

## Case 1: m7♭5 with no ♭3 (G–A♭–C over Dm7♭5)

**Verdict: unconventional but used, and context-dependent.** It is a reduced
form of a documented voicing (D–G–A♭–C or A♭–C–D–G); the documented forms
include the root in the pianist's hand; no source shows G–A♭–C *alone* as a
half-diminished voicing.

**What G–A♭–C spells on its own** [SPELLING · e] — it is a complete subset of
A♭maj7 (missing the 5th), Fm9 (missing the root), Gsus4(♭9), D♭maj7♯11, B♭13,
E7alt, and Dm7♭5(11). "On its own, then, G–A♭–C is closest to A♭maj7(no 5) or
Gsus(♭9). It has no claim to Dø."

**Do ♭5 + ♭7 alone say half-diminished?** [SPELLING · e] "A♭–C is just a major
third. It is ♭5–♭7 only relative to a D that is assumed." **No.**

**With D in the bass**, D–G–A♭–C is also literally D7sus4(♭5), rootless B♭13,
rootless E7alt(♯9,♭13), A♭maj7♯11 over its ♯11, Fm6/9 without its root, and
G7sus♭9 voiced over D.

**Compare A♭–C–F** (♭5, ♭7, ♭3): with D in the bass this is the complete Dm7♭5.
"A♭–C–F + D *spells* Dø. G–A♭–C + D *implies* it."

**Counter-positions** [IDIOM · d]: Jazzadvice treats the ♭3 as essential
("b3-b5-b7"); Piano With Jonny's "rootless" m7♭5 voicings keep the root *and*
the ♭3; Berklee/Felts lists ♭3, ♭5, ♭7 as the basic sound.

**What must be true for G–A♭–C to read as Dø:** D must sound; no F♯ may sound;
the function should be iiø in a minor ii–V; the melody or soloist ideally
supplies F.

## Case 2: does a 4th/11th substitute for the 3rd generally?

| Chord | Status | What it literally spells |
|---|---|---|
| Dominant 7sus | **Standard** | C–F–B♭ over C = C7sus4 |
| m7 → "m11 no 3" | **Unconventional but used** (quartal, modal) | D–G–C over D = D7sus4 exactly |
| m7♭5 | **Unconventional but documented** (Case 1) | D–G–A♭–C = D7sus4(♭5) = rootless B♭13 |
| maj7 | **Wrong** (chord-scale avoid note) | a subset of G11 or F lydian |
| 6 | **Wrong / unattested** | C–F–G–A = F(add9)/C |
| dim7 | **Wrong** | destroys the symmetric dim7 |

Levine's canonical minor-11 structures all keep the ♭3 — the So What chord
(D–G–C–F–A), the Kenny Barron chord (D–A–E | F–C–G), stacked thirds. **"The
11th is therefore normally *added* to minor chords, not substituted."**
[SPELLING · e] Once the ♭3 is gone, "Dm11" and "D7sus" are the same pitch set
and only the chart distinguishes them.

## Case 3: when may the 7th be omitted?

- **Major tonic, 6 ↔ maj7: standard.** Levine, quoted by Henry Martin: "A C
  major 7th chord can be notated as Cmaj7, CM7, C6, C[6/9], or C∆, and they all
  mean pretty much the same thing." Mehegan (1959): "the seventh is omitted and
  the major sixth of the scale of the root is added."
- **Minor tonic, m6 ↔ m7: standard.** Barry Harris, via Vera Marijt: "The tonic
  in minor is generally not a minor 7th but a minor 6th chord."
- **Dominant: no — the 13th replaces the 5th, not the 7th.** Levine's left-hand
  G7 voicings are 3-13-7-9 and 7-9-3-13. [SPELLING · e] "Without the ♭7, a
  dominant is indistinguishable from a major triad or 6th chord."
- **Is the 6th the only legitimate stand-in?** "Yes, in every source I read, and
  only on major- and minor-tonic-type chords. No source endorsed any tone
  standing in for the ♭7 of a dominant, m7, m7♭5 or dim7."
- [SPELLING · e] C6 without its 5th is C–E–A = **Am/C** — "exactly the Martin
  warning, and the major-key twin of your m6/m7♭5 example."

## Case 4: quality-defining 5ths

- [IDIOM · c] Berklee/Felts: "Chord tone 5 is not considered part of the basic
  chord sound unless it has been raised or lowered (altered)… **Altered 5ths are
  always considered part of the basic chord sound.**"
- [SPELLING · d] Wikipedia on the augmented 7th: "The root is the only optional
  note… the fifth being required because it is raised."
- **Guitar practice is a genuine compromise**, and five teaching sites say the
  same thing in different words: a m7♭5 shell is a m7 shape, and "the
  Half-Diminished becomes a functional Minor." [SPELLING · e] A shell `D–C–F`
  on Dø spells **Dm7**. "It is not a spelling of m7♭5" — the chart, the minor
  ii–V and the soloist's A♭ repair it.
- [SPELLING · e] Any three notes of a dim7 are a rootless 7♭9 shell for four
  different roots, so omitting one leaves identity to the bass and the function.
- **Augmented: no source endorsed omitting the ♯5.** C–E–B♭ is just a C7 shell.

## Case 5: other substitutes for the 3rd

- **A 9th**: unconventional but used; never spells quality. [(b) via
  freddiegreen.org] "Easin' It", Count Basie Orchestra, 1962 European tour: at
  measure 10, "when the Gm triad on beat 4 is combined with the bass line, the
  result is a C9 chord" — G–B♭–D over C, 5-♭7-9, no 3rd, the bass completing it.
  [SPELLING · e] C–G–B♭–D is a subset of **both** C9 and Cm9.
- **A 6th**: wrong as a 3rd substitute; no source proposes it.
- **A ♯9**: no method-book support. [SPELLING · e] "C–E♭–B♭ with no E *is* a
  Cm7 shell. The ♯9 implies a minor 3rd only because it *is* that pitch."

## The report's recommendations

1. **Encode three verdicts, not two:** SPELLS (all identity tones present
   relative to the sounding bass), IMPLIES (a documented incomplete variant),
   SPELLS-SOMETHING-ELSE (report the alternative names).
2. **Required identity tones:** maj7 → 3 + 7 (6 equivalent on tonic, as a
   flag); dom7 → 3 + ♭7; 7sus → 4 + ♭7 (3rd optional, flag it, since Levine and
   Nettles/Graf disagree); m7 → ♭3 + ♭7 (6 on tonic minor as a flag); **m7♭5 →
   ♭3 + ♭5 + ♭7, with an IMPLIES-level variant of 11 + ♭5 + ♭7 + root
   sounding**; dim7 → ♭3 + ♭5 + ♭♭7; +7 → 3 + ♯5/♭13 + ♭7.
3. **Always run the alternative-name enumeration against the bass**, and expose
   collisions. **Do not assume the bass is the root.**
4. **Grade G–A♭–C on Dm7♭5 as IMPLIES** when D sounds, SPELLS-SOMETHING-ELSE
   when it does not.
5. **Keep idiom out of the identity rules.**

## Caveats, in the report's own words

- "Most evidence here is grade (c)-excerpt or (d). The only recording-level
  evidence is second-hand, through Levine's text and freddiegreen.org
  transcription notes. **I transcribed nothing.**"
- **Not opened:** Levine's *The Jazz Piano Book* and *The Jazz Theory Book*
  (seen only via Rawlins and Martin quotations; only *The Menu* excerpt was
  read), Mantooth, Dobbins, Haerle, DeGreg, Coker, Ted Greene, Joe Pass,
  Aebersold appendices, Real Book conventions.
- **Seen only in excerpts:** Nettles & Graf, Mehegan, Barry Harris, JB Dyas,
  Berklee harmony texts.
- **Not obtained:** MacDonald's handout PDF, and any transcription of Evans,
  Hancock, Kelly, Garland, Tyner, Barron, Hall or Montgomery playing a m7♭5
  without its ♭3.

## How the engine used this

The three-verdict recommendation turned out to be the design already in place,
expressed differently: **SPELLS** is met in strict, **IMPLIES** is met in loose
with the reason said out loud, and **SPELLS-SOMETHING-ELSE** is rejected with
`ChordIdentifier`'s own context-free name for the notes printed beside it.

So the m7♭5 finding needed one clause rather than a new verdict: with a natural
11th sounding in the 3rd's place, a half-diminished chord's ♭3 may go **in loose
mode only**. `DrillTests.cpp` holds the row, and its comment records that the
row was written rejected-in-both and changed by this report — the only time that
has happened.

The sus-chord disagreement was **left as a disagreement**: the strict reading
follows Nettles/Graf and the loose reading follows Levine, which is the honest
encoding of a split rather than a casting vote.

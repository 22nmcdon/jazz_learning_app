// Proves a built copy of the page actually boots.
//
// CI already proves the engine compiles and the app links. Nothing proved that
// the thing being deployed loads its engine, draws a chart and answers a click
// - and every way this page has broken so far broke exactly there, after a
// build that passed: a stylesheet that never arrived, a script that never ran.
// So this drives the real built page in a real browser and fails the deploy
// rather than the visitor.
//
//   node web/smoke-test.mjs <directory>
//
// The directory is served over HTTP rather than opened as a file, because that
// is how it is deployed: a service worker and Web MIDI both need an origin.

import { createServer } from "node:http";
import { readFile } from "node:fs/promises";
import { extname, join, normalize } from "node:path";
import { chromium, devices } from "playwright";

const root = process.argv[2];

if (!root) {
  console.error("usage: node web/smoke-test.mjs <directory>");
  process.exit(2);
}

const TYPES = {
  ".html": "text/html; charset=utf-8",
  ".js": "text/javascript; charset=utf-8",
  ".json": "application/json",
  ".wasm": "application/wasm",
  ".css": "text/css; charset=utf-8"
};

const server = createServer(async (request, response) => {
  const path = decodeURIComponent(new URL(request.url, "http://x").pathname);
  const file = join(root, normalize(path).replace(/^(\.\.[/\\])+/, ""));

  try {
    const body = await readFile(file.endsWith("/") ? join(file, "index.html") : file);
    response.writeHead(200, { "content-type": TYPES[extname(file)] ?? "application/octet-stream" });
    response.end(body);
  } catch {
    response.writeHead(404).end("not found");
  }
});

await new Promise((resolve) => server.listen(0, "127.0.0.1", resolve));

const origin = `http://127.0.0.1:${server.address().port}`;
const browser = await chromium.launch();
const page = await browser.newPage();

/*  Records every oscillator the page starts, so a check can say what was
    actually sounded rather than only what the page says it did. It runs before
    any of the page's own script, which is what lets the file under test stay
    the shipped one, unmodified. Wrapping `start` rather than `createOscillator`
    alone keeps the scheduled time, which is the half the comp cares about. */
await page.addInitScript(() => {
  window.__sounded = [];
  const Ctor = window.AudioContext || window.webkitAudioContext;
  const realCreate = Ctor.prototype.createOscillator;

  /*  The page's own clock, so a check can say what time it is in the same
      units a scheduled sound is booked in. Taken off the first node made
      rather than off a context this script created, which would be a
      different clock entirely. */
  window.__audioNow = () => null;

  /*  `describe` is called when the node is *started*, never when it is made.
      The page builds a node and then sets its type, its frequency and its rate,
      so reading those at creation reads the defaults - every oscillator a sine
      at 440, which loses the click and every pitch with it. */
  const remember = (node, describe) => {
    const realStart = node.start.bind(node);
    const realStop = node.stop.bind(node);
    const record = { when: null, stoppedAt: null };

    node.start = function (when) {
      Object.assign(record, describe());
      record.when = when === undefined ? this.context.currentTime : when;
      window.__audioNow = () => node.context.currentTime;
      window.__sounded.push(record);
      return realStart(when);
    };

    /*  And when it is told to stop, which is how a check can tell a sound that
        was cancelled before it ever spoke from one that played. Stopping a node
        before its start time is how Web Audio cancels a booked sound, so the
        two have to be compared rather than counted. */
    node.stop = function (when) {
      record.stoppedAt = when === undefined ? this.context.currentTime : when;
      return realStop(when);
    };

    return node;
  };

  Ctor.prototype.createOscillator = function () {
    const osc = realCreate.call(this);

    return remember(osc, () => ({ type: osc.type, hz: osc.frequency.value }));
  };

  /*  The recorded instruments come out of a buffer source rather than an
      oscillator, so a check that watched only oscillators would call a sampled
      bank silent. The rate is what pitched it, which is the half worth
      keeping. */
  const realBuffer = Ctor.prototype.createBufferSource;

  Ctor.prototype.createBufferSource = function () {
    const source = realBuffer.call(this);

    return remember(source, () => ({ type: "sample", rate: source.playbackRate.value }));
  };

  /*  When a comped chord is let go of. A style says how long its chords ring
      now, and the only place that becomes audible is the release scheduled on
      each voice - `setTargetAtTime` is used for nothing else on this page, so
      recording it records exactly that and nothing else. */
  window.__released = [];

  /*  Every gain the page ramps to. A velocity becomes a peak gain and nothing
      else, so this is where "how hard was that struck" is actually observable
      - the page's own numbers are inside a closure and the notes themselves
      say nothing about how hard they were played. */
  window.__gains = [];
  const realRamp = AudioParam.prototype.exponentialRampToValueAtTime;

  AudioParam.prototype.exponentialRampToValueAtTime = function (value, when) {
    window.__gains.push(Number(value.toFixed(5)));
    return realRamp.call(this, value, when);
  };

  const realTarget = AudioParam.prototype.setTargetAtTime;

  AudioParam.prototype.setTargetAtTime = function (value, when, constant) {
    window.__released.push(when);
    return realTarget.call(this, value, when, constant);
  };

  /*  A MIDI keyboard, so the chordal half of solo practice can be driven at
      all. Notes struck together are the whole of what tells the engine it is
      reading a chord rather than a line, and a pointer plays one key at a time
      by construction - so the on-screen keyboard cannot produce one however
      fast it is clicked. The page's own handler is what runs; this hands it
      the bytes a keyboard would, which keeps the file under test the shipped
      one, unmodified. */
  window.__midi = { send: null };

  navigator.requestMIDIAccess = () => {
    const input = { name: "Smoke test keyboard", onmidimessage: null };

    window.__midi.send = (bytes) => input.onmidimessage({ data: Uint8Array.from(bytes) });

    return Promise.resolve({ inputs: new Map([["in", input]]),
                             outputs: new Map(),
                             onstatechange: null });
  };
});

// Anything the page says went wrong is a failure here. A page that boots with
// a broken handler still looks fine in a screenshot, and this is the only
// place that difference gets caught.
//
// Only what came from this origin counts. The webfonts are allowed to be
// unreachable - the page is built to work without them, and a smoke test that
// goes red when a CDN is slow teaches everyone to ignore it. pdf.js used to be
// on that list and no longer is: it is served from here now, so a failure to
// load it is this page's fault and should be heard.
const complaints = [];
const ours = (url) => !url || url.startsWith(origin);

page.on("pageerror", (error) => complaints.push(`page error: ${error.message}`));
page.on("console", (message) => {
  if (message.type() === "error" && ours(message.location().url)) {
    complaints.push(`console: ${message.text()}`);
  }
});
page.on("requestfailed", (request) => {
  if (ours(request.url())) complaints.push(`failed: ${request.url()}`);
});

const checks = [];
const check = (what, ok) => {
  checks.push(`${ok ? "ok  " : "FAIL"} ${what}`);
  if (!ok) process.exitCode = 1;
};

// Chords evenly spaced across a line, which is what tells the reader where
// the bars are - `chartFromPlacedText` takes the median gap and treats a
// notably smaller one as two chords sharing a bar. Even spacing means one
// chord per bar, so eight of them are eight bars.
const chartPdf = () => {
  let stream = "";

  [{ y: 700, chords: ["Dm7", "G7", "Cmaj7", "Cmaj7"] },
   { y: 650, chords: ["Em7", "A7", "Dm7", "Dm7"] }].forEach((line) => {
    line.chords.forEach((chord, i) => {
      stream += `BT /F1 12 Tf ${72 + i * 128} ${line.y} Td (${chord}) Tj ET\n`;
    });
  });

  const objects = [
    "<</Type/Catalog/Pages 2 0 R>>",
    "<</Type/Pages/Kids[3 0 R]/Count 1>>",
    "<</Type/Page/Parent 2 0 R/MediaBox[0 0 612 792]"
      + "/Resources<</Font<</F1 5 0 R>>>>/Contents 4 0 R>>",
    `<</Length ${stream.length}>>\nstream\n${stream}endstream`,
    "<</Type/Font/Subtype/Type1/BaseFont/Helvetica>>"
  ];

  let pdf = "%PDF-1.4\n";
  const offsets = [];

  objects.forEach((body, i) => {
    offsets.push(pdf.length);
    pdf += `${i + 1} 0 obj\n${body}\nendobj\n`;
  });

  const startxref = pdf.length;

  pdf += `xref\n0 ${objects.length + 1}\n0000000000 65535 f \n`;
  offsets.forEach((at) => { pdf += `${String(at).padStart(10, "0")} 00000 n \n`; });
  pdf += `trailer\n<</Size ${objects.length + 1}/Root 1 0 R>>\n`
       + `startxref\n${startxref}\n%%EOF\n`;

  // latin1: every byte written above is one character, and the xref
  // offsets counted characters. Encoding as UTF-8 would move them.
  return Buffer.from(pdf, "latin1");
};

try {
  await page.goto(`${origin}/index.html`, { waitUntil: "load" });

  // The engine is the long pole: 400-odd KB of WebAssembly to arrive and
  // instantiate. Everything below is worthless until it says it is up.
  await page.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
  check("the engine starts", true);

  // A first visit is told how the thing works before anything else happens.
  await page.waitForSelector("#helpDialog[open]", { timeout: 10000 });
  check("a first visit gets the cheat sheet", true);
  await page.locator("#helpClose").click();

  const bars = page.locator("#systems .bar");
  check("the chart is drawn", (await bars.count()) === 12);
  check("the first bar is the chord it should be",
        (await bars.first().innerText()).replace(/\s/g, "") === "Dm7");

  // Bar two, not bar one: bar one is already selected when the page loads, so
  // a single click there would open it and the second click would land on the
  // dialog. Two clicks on a bar you are not on is the sequence a visitor makes
  // - once to go there, once to ask about it.
  const bar = bars.nth(1);
  await bar.click();
  await bar.click();

  await page.waitForSelector("#chordDialog[open]", { timeout: 10000 });
  check("clicking a bar twice opens it", true);

  // Chord practice is about what the bar should be, so the bar opens on its
  // substitutions - and not on scales, which belong to playing over it.
  check("substitutions are offered", (await page.locator("#subs details.family").count()) > 0);
  check("and scales are not, in chord practice", await page.locator("#panelScales").isHidden());

  /*  Picking a vocabulary actually narrows what is offered.

      The tags behind this filter went unreachable from every shell for a long
      time, and when they were finally counted two of the five had nothing
      behind them - so the thing worth asserting is not that a select exists,
      it is that choosing one changes the answer. A picker that filtered
      nothing would look identical to one that worked. */
  // `textContent`, not `innerText`: the families are `<details>` and only one is
  // open at a time, so `innerText` reports whichever disclosure happens to be
  // expanded rather than what the bar was offered.
  const namesOffered = async () => page.evaluate(() => document.querySelector("#subs").textContent);

  const everything = await namesOffered();

  await page.selectOption("#reharmStyle", "bebop");
  await page.waitForFunction(
    (was) => document.querySelector("#subs").textContent !== was, everything, { timeout: 15000 });

  const bebopOnly = await namesOffered();

  // A bebop move stays and a borrowed one goes. Asserting on the names rather
  // than only on a count, because a count that moved for some other reason
  // would pass a check that cannot say which moves survived.
  check(`choosing a vocabulary narrows what the bar is offered `
        + `(${everything.length} chars -> ${bebopOnly.length})`,
        bebopOnly.length < everything.length
          && bebopOnly.includes("Tritone substitution")
          && !bebopOnly.includes("Suspend the dominant"));

  await page.selectOption("#reharmStyle", "all");
  await page.waitForFunction(
    (was) => document.querySelector("#subs").textContent !== was, bebopOnly, { timeout: 15000 });

  check("and All puts them back", (await namesOffered()) === everything);

  await page.locator("#dialogClose").click();

  // The other half of the app: play something and be told about it.
  await page.locator("#showVoicing").click();
  await page.waitForFunction(
    () => document.querySelectorAll("#keyboard .key[aria-pressed=\"true\"]").length > 2, null, { timeout: 10000 });
  check("Show me one puts a voicing under the hands", true);

  /*  The voicing library, and the claim it lives or dies by: a shape saved on
      one chord comes back on another chord of the same kind, in another key.

      Done on its own page and its own context, because it writes to the store
      and the rest of the suite should not inherit somebody's saved shapes.
      Bar 1 of the shipped chart is Dm7 and bar 3 is Cmaj7, so a minor shape
      saved on the first has to be offered on a *minor* bar and not on the
      major one - which is the difference between saving against a quality and
      saving against a chord. */
  {
    const mine = await browser.newContext();
    const keeper = await mine.newPage();

    await keeper.goto(`${origin}/index.html`, { waitUntil: "load" });
    await keeper.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await keeper.locator("#helpDialog[open]").count()) await keeper.locator("#helpClose").click();

    // A rootless left hand over Dm7: F3 A3 C4 E4. Played on the keys rather
    // than poked into state, so what is saved is what a player would save.
    const heldNow = () => keeper.evaluate(() =>
      [...document.querySelectorAll("#keyboard .key[aria-pressed=\"true\"]")]
        .map((key) => Number(key.dataset.note)).sort((a, b) => a - b));

    // Clicked, the way the rest of the suite plays keys - in chord practice the
    // keys latch, so four clicks are one voicing held.
    for (const note of [53, 57, 60, 64]) {
      await keeper.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await keeper.waitForFunction(
      () => document.querySelectorAll("#keyboard .key[aria-pressed=\"true\"]").length === 4,
      null, { timeout: 10000 });

    const saved = await heldNow();

    await keeper.locator("#readingButton").click();
    await keeper.locator("#saveVoicing").click();
    await keeper.waitForFunction(
      () => document.querySelectorAll("#voicingList li").length > 0, null, { timeout: 10000 });

    check(`a voicing you played is saved (${saved.join(" ")})`,
          (await keeper.locator("#voicingList li").count()) === 1);

    // Bar 3 is Cmaj7 - a different quality - so the shape must not be offered.
    await keeper.locator("#readingButton").click();
    await keeper.locator("#systems .bar").nth(2).click();
    await keeper.locator("#readingButton").click();
    await keeper.waitForFunction(
      () => document.querySelector("#voicingLibraryNote").textContent.length > 0,
      null, { timeout: 10000 });

    const onMajor = await keeper.locator("#voicingList li").count();
    const majorNote = (await keeper.locator("#voicingLibraryNote").innerText()).trim();

    check(`and is not offered on a chord of another kind (${majorNote})`, onMajor === 0);

    /*  Now the half that matters. Bar 7 of the shipped chart is another minor
        chord in a different key, so the same shape has to come back there -
        transposed, and in the register it was saved in rather than wherever a
        default anchor would put it. */
    await keeper.locator("#readingButton").click();
    const minorBar = await keeper.evaluate(() => {
      const bars = [...document.querySelectorAll("#systems .bar[data-index]")];
      const index = bars.findIndex((bar, i) => i > 0 && /m7\b/.test(bar.textContent)
                                               && !/m7b5/.test(bar.textContent));
      return index;
    });

    if (minorBar > 0) {
      await keeper.locator("#systems .bar").nth(minorBar).click();
      await keeper.locator("#readingButton").click();
      await keeper.waitForFunction(
        () => document.querySelectorAll("#voicingList li").length > 0, null, { timeout: 10000 });

      const shown = (await keeper.locator("#voicingList li span").first().innerText()).trim();
      const chordThere = await keeper.evaluate((i) =>
        document.querySelectorAll("#systems .bar[data-index]")[i].textContent.replace(/\s/g, ""),
        minorBar);

      check(`a saved shape comes back on another minor chord (${chordThere}: ${shown})`,
            shown.length > 0 && shown !== "F3 A3 C4 E4");

      await keeper.locator("#readingButton").click();
      await keeper.locator("#showVoicing").click();
      await keeper.waitForFunction(
        () => document.querySelectorAll("#keyboard .key[aria-pressed=\"true\"]").length > 2,
        null, { timeout: 10000 });

      const played = await heldNow();

      // The intervals are the shape; the notes are the key. Yours comes first,
      // so this is the saved shape rather than one of the engine's.
      const gaps = (notes) => notes.slice(1).map((note, i) => note - notes[i]).join(",");

      check(`and Show me one plays it, in that key (${played.join(" ")})`,
            gaps(played) === gaps(saved) && played.join(" ") !== saved.join(" "));
    } else {
      check("a saved shape comes back on another minor chord (no second minor bar)", false);
    }

    await keeper.close();
    await mine.close();
  }

  const verdict = (await page.locator("#verdict").innerText()).trim();
  check(`the voicing is judged (${verdict || "nothing"})`, verdict.length > 0);

  // The page says where MIDI stands without being asked. Headless Chromium
  // does have Web MIDI, so the resting message is the supported one.
  const midiNote = (await page.locator("#midiStatus").innerText()).trim();
  check(`MIDI support is reported up front (${midiNote})`, midiNote.length > 0);

  // A link to this page can carry a tune. Take the one the export offers and
  // open it in a second page: what comes back has to be the same chart.
  await page.locator("#chartButton").click();
  await page.locator("#ioButton").click();
  await page.waitForSelector("#ioDialog[open]", { timeout: 10000 });

  const shared = await page.locator("#shareLink").inputValue();
  check("a shareable link is offered", shared.startsWith(origin) && shared.includes("?chart="));

  // Printing is the served page's, the same way sharing is - `window.print()`
  // opens nothing inside JUCE's webview. This is only the half a browser can
  // see: it catches the gate being written the wrong way round, which is the
  // way that hides the button from everybody.
  check("and so is printing", await page.locator("#printChart").isVisible());

  if (shared) {
    const second = await browser.newPage();
    await second.goto(shared, { waitUntil: "load" });
    await second.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });

    // The chart in the link arrives after the engine does, so wait for the
    // bars rather than reading them the instant the engine is up.
    await second.waitForFunction(
      () => document.querySelectorAll("#systems .bar").length === 12, null, { timeout: 15000 });

    const firstBar = (await second.locator("#systems .bar").first().innerText()).replace(/\s/g, "");
    check(`the link opens its chart (${firstBar})`, firstBar === "Dm7");
    await second.close();
  }

  // A tune's metre is the tune's. iReal Pro writes it into the link, the reader
  // has always pulled it out, and the head is where it now shows up - so a
  // waltz opened from a link is counted in three rather than in four.
  {
    // index.html rather than "/": this little server types a response by its
    // file extension, and a directory has none.
    const waltz = origin + "/index.html?chart="
      + encodeURIComponent("irealb://Blue%20Waltz=Someone==Medium%20Swing===="
                           + "*A{T34Dm7 |G7 |C^7 |C^7 }");
    const third = await browser.newPage();
    await third.goto(waltz, { waitUntil: "load" });
    await third.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    await third.waitForFunction(
      () => document.querySelectorAll("#systems .bar").length === 4, null, { timeout: 15000 });

    check(`an imported waltz arrives in three `
          + `(${await third.locator("#timeSig").inputValue()})`,
          (await third.locator("#timeSig").inputValue()) === "3/4");

    /*  And goes back out in three, which is the half that was missing. The
        writer always wrote whatever metre the chart had; what it was handed
        was a chart rebuilt from a progression text, which says what the chords
        are and nothing about how a bar is counted - so every waltz left in
        four. The metre is on the wire now, and this is the shell end of it. */
    // A page opened cold may have the cheat sheet in front of it, and a modal
    // dialog swallows every click behind it.
    if (await third.locator("#helpDialog[open]").count())
      await third.locator("#helpClose").click();

    await third.locator("#chartButton").click();
    await third.locator("#ioButton").click();
    await third.waitForSelector("#ioDialog[open]", { timeout: 10000 });
    await third.waitForFunction(
      () => document.querySelector("#irealLink").value.length > 0, null, { timeout: 15000 });

    const exported = await third.locator("#irealLink").inputValue();

    check(`and the waltz exports as one (${(exported.match(/\[T\d+/) || ["no metre"])[0]})`,
          exported.includes("[T34"));

    await third.close();
  }

  /*  A PDF is read by the page's own copy of pdf.js, and by nobody else's.

      This is a *transport* check, not a check of the chart reader: it proves
      the library loads from `assets/`, that the bytes reach
      `jazzChartFromPage`, and that a chart comes back. What the reader makes
      of real-world spacing is `ChartFormatsTests`' job, against real exports -
      `CLAUDE.md` is explicit that an invented fixture has never once caught an
      import bug, and this one is not pretending to.

      What it does catch is the thing that was actually wrong: pdf.js used to
      come from cdnjs on every visit, unhashed. So the route to cdnjs is cut
      before the import, and every request for the library is recorded and has
      to have come from this origin. If somebody puts the CDN back, this fails
      rather than quietly working. */
  {

    const fourth = await browser.newPage();
    const libraryFrom = [];

    fourth.on("request", (request) => {
      if (/pdf\.(min|worker\.min)\.js/.test(request.url())) libraryFrom.push(request.url());
    });

    // Nothing may reach for the CDN. If anything does, it fails here rather
    // than working in development and shipping a third party to everyone else.
    await fourth.route("https://cdnjs.cloudflare.com/**", (route) => route.abort());

    await fourth.goto(`${origin}/index.html`, { waitUntil: "load" });
    await fourth.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });

    if (await fourth.locator("#helpDialog[open]").count())
      await fourth.locator("#helpClose").click();

    // The library is not in the page's head any more, so nothing has asked for
    // it yet. That is the other half of this change and worth saying out loud.
    check("the PDF library is not fetched until a PDF is opened", libraryFrom.length === 0);

    await fourth.locator("#chartButton").click();
    await fourth.locator("#ioButton").click();
    await fourth.waitForSelector("#ioDialog[open]", { timeout: 10000 });

    await fourth.locator("#chartFile").setInputFiles(
      { name: "chart.pdf", mimeType: "application/pdf", buffer: chartPdf() });

    /*  Reading is a fetch, a parse and an engine call, and the library has to
        arrive first - so this is given longer than a click would be.

        Caught rather than thrown, so that a failure still reaches the two
        checks below. Left to throw, the negative control for this block - put
        the CDN back and watch it go red - reported a bare
        `waitForFunction: Timeout` and never said why, because the check that
        names the cause had not run yet. */
    let drew = true;

    try {
      await fourth.waitForFunction(
        () => document.querySelectorAll("#systems .bar").length === 8, null, { timeout: 30000 });
    } catch (never) {
      drew = false;
    }

    const opening = drew
      ? (await fourth.locator("#systems .bar").first().innerText()).replace(/\s/g, "")
      : (await fourth.locator("#importStatus").innerText()).trim() || "nothing was drawn";

    check(`a PDF is read into a chart (${drew ? opening + ", 8 bars" : opening})`,
          drew && opening === "Dm7");
    check(`and the library came from this origin `
          + `(${libraryFrom.length ? libraryFrom.map((url) => new URL(url).origin).join(", ")
                                   : "never asked for"})`,
          libraryFrom.length > 0 && libraryFrom.every((url) => url.startsWith(origin)));

    await fourth.close();
  }

  await page.locator("#ioClose").click();

  /*  Guide tones, marked on the keys.

      The 3rd and the 7th are what carry a progression and where they go is the
      one thing a chord chart cannot show, so the next chord's two are badged on
      the keys they are actually played on. What is worth asserting is not that
      a class appeared: it is that the marks are *voiced* - they follow the hand
      up the keyboard and follow the chart when the bar moves. A hint that named
      the right two notes in the wrong octave would be a hint a player has to
      work out, which is the work it exists to save.

      `Show me one` has already put a voicing under the hands, and bar two is
      the bar we are on - so the chord coming is bar three's Cmaj7. */
  const ledTo = () => page.evaluate(() =>
    [...document.querySelectorAll("#keyboard .key.leads")]
      .map((key) => `${key.dataset.note}:${key.dataset.lead}`).sort().join(" "));

  await page.locator("#guideButton").click();
  await page.waitForFunction(() => document.querySelectorAll("#keyboard .key.leads").length > 0,
                             null, { timeout: 10000 });

  const badged = await ledTo();

  check(`the next chord's guide tones are marked on the keys (${badged})`,
        badged.length > 0
        && (await page.locator("#guideButton").getAttribute("aria-pressed")) === "true"
        && await page.locator("#leadLegend").isVisible()
        && (await page.locator("#leadChord").innerText()).trim().length > 0);

  // The 3rd and the 7th of Cmaj7 and nothing else: E and B, whatever octave
  // this particular hand puts them in.
  const degrees = await page.evaluate(() =>
    [...document.querySelectorAll("#keyboard .key.leads")]
      .map((key) => Number(key.dataset.note) % 12).sort((a, b) => a - b));

  check(`and they are that chord's 3rd and 7th (${degrees.join(", ")})`,
        JSON.stringify(degrees) === JSON.stringify([4, 11]));

  /*  Nothing under the hands is not a chord to be wrong about - it is nothing
      to lead from, so there is nothing to mark. */
  await page.locator("#clearKeys").click();
  await page.waitForFunction(() => document.querySelectorAll("#keyboard .key.leads").length === 0,
                             null, { timeout: 10000 });
  check("nothing under the hands, nothing marked", true);

  /*  The half a chart cannot tell you. One note down, and both guide tones are
      voiced to it; the same note an octave up, and both move an octave with it.
      C4 puts Cmaj7's 3rd at E4 and its 7th at the B *below* - the nearer B -
      which is the answer a player's hand actually wants. */
  const keyAt = (note) => page.locator(`#keyboard .key[data-note="${note}"]`);

  await keyAt(60).click();
  await page.waitForFunction(() => document.querySelectorAll("#keyboard .key.leads").length === 2,
                             null, { timeout: 10000 });

  const fromC4 = await ledTo();

  await page.locator("#clearKeys").click();
  await keyAt(72).click();
  await page.waitForFunction(() => document.querySelectorAll("#keyboard .key.leads").length === 2,
                             null, { timeout: 10000 });

  const fromC5 = await ledTo();

  check(`the marks are voiced for the hand, not for a reference octave `
        + `(${fromC4} -> ${fromC5})`,
        fromC4 === "59:maj7 64:3" && fromC5 === "71:maj7 76:3");

  /*  And the bar moving under a hand that has not moved asks about a different
      chord. In time this is the downbeat arriving, which is the moment the
      whole thing is for: bar five is Cm7, so what is coming is bar six's F7 -
      its 3rd at A3 and its 7th at Eb5, from the same single C5. */
  await bars.nth(4).click();
  await page.waitForFunction(() => document.querySelectorAll("#keyboard .key.leads").length === 2
                                   && !document.querySelector('#keyboard .key[data-note="71"]')
                                        .classList.contains("leads"),
                             null, { timeout: 10000 });

  // A flat is a flat sign on the badge, as it is everywhere else on the page.
  check(`and follow the chart when the bar moves (${await ledTo()})`,
        (await ledTo()) === "69:3 75:\u266d7");

  await page.locator("#clearKeys").click();
  await page.locator("#guideButton").click();

  check("and come off the keys when it is switched off",
        (await page.locator("#keyboard .key.leads").count()) === 0
        && (await page.locator("#guideButton").getAttribute("aria-pressed")) === "false"
        && await page.locator("#leadLegend").isHidden());

  /*  Put the page back the way this section found it, because the next one
      reads both: bar *two* selected, so that its click on bar one moves rather
      than opens it, and a voicing under the hands for it to let go of. Scrolled
      back up by hand as well - clicking a bar in the second system scrolled the
      chart, and what comes next measures where things sit on screen. */
  await bars.nth(1).click();
  await page.locator("#showVoicing").click();
  await page.evaluate(() => window.scrollTo(0, 0));
  await page.waitForFunction(
    () => document.querySelectorAll("#keyboard .key[aria-pressed=\"true\"]").length > 2,
    null, { timeout: 10000 });


  // --- solo practice ------------------------------------------------------
  // The other half of the app: the same notes, read one at a time against the
  // bar they land in rather than together as a chord.
  const soloKey = (note) => page.locator(`#keyboard .key[data-note="${note}"]`);
  const readout = () => page.locator("#soloNote").innerText();

  // Show me one left a voicing under the hands a few checks ago and nothing has
  // let go of it, which is what makes the next check mean something.
  const stillHeld = await page.locator("#keyboard .key[aria-pressed='true']").count();

  const chordsPaper = await page.evaluate(() => getComputedStyle(document.body).backgroundColor);
  const chordsHelp = await page.locator("#helpButton").getAttribute("aria-label");

  /*  Where everything is before the switch, and how much room the chart has.

      This used to guard a pair of paragraphs: the masthead lede and the hint
      above the chart were each written twice, once per mode, and the two
      wordings were different lengths - so hiding one outright moved everything
      below it. Both are gone and so is the grid that held their space open, but
      the property they were protecting is the one that matters and is easier to
      state now: a change of mode must not move the chart or change how much of
      it you can see. */
  const layout = () => page.evaluate(() => {
    const top = (sel) => Math.round(document.querySelector(sel).getBoundingClientRect().top);
    return { toggle: top(".mode-switch"), sheet: top(".sheet"), systems: top("#systems"),
             chartHeight: Math.round(document.querySelector(".chart-zone").getBoundingClientRect().height) };
  });
  const chordsLayout = await layout();
  const chordsTitle = await page.title();

  await page.locator("#modeSolo").click();

  // Arriving at solo practice for the first time is a first visit of its own,
  // and what opens is the solo half of the sheet - the chord half explains a
  // page that is not on screen.
  await page.waitForSelector("#helpDialog[open]", { timeout: 10000 });
  /*  The sheet is sectioned now, and the per-mode split moved off the lists
      and onto the entries inside them - most of what it says means the same in
      both modes and is written once. So the question is asked of the section
      that is open: the solo wording is there, the chord wording is not. */
  check("the first visit to solo practice gets its own cheat sheet",
        (await page.locator("#helpPanelChart li[data-mode='solo']").first().isVisible())
        && (await page.locator("#helpPanelChart li[data-mode='chords']").first().isHidden())
        && (await page.locator("#helpDialog .bar-label[data-mode='solo']").isVisible()));
  check(`the ? says which mode it explains (${chordsHelp} / `
        + `${await page.locator("#helpButton").getAttribute("aria-label")})`,
        chordsHelp === "How chord practice works"
        && (await page.locator("#helpButton").getAttribute("aria-label")) === "How solo practice works");
  await page.locator("#helpClose").click();

  // The light changes with the mode. Read after the dialog is out of the way,
  // so the 280ms fade has long finished and this is the settled colour.
  check("the page changes colour with the mode",
        (await page.evaluate(() => getComputedStyle(document.body).backgroundColor)) !== chordsPaper);

  /*  The window names the mode. It used to say so on the page as well, in an
      `<h1>` that cost a line of the chart to do it - and the mode is already
      said by the switch that set it, by the colour of the whole page, and by
      what the dock is asking for. The window title is the one place that says
      it where the page cannot. */
  check(`the window names the mode (${chordsTitle} / ${await page.title()})`,
        chordsTitle === "Jazz Learning App: Chords"
        && (await page.title()) === "Jazz Learning App: Solo");

  const soloLayout = await layout();
  const place = ({ toggle, sheet, systems }) => JSON.stringify({ toggle, sheet, systems });

  check(`nothing moves when the mode changes (${place(soloLayout)})`,
        place(soloLayout) === place(chordsLayout));

  /*  The height is deliberately not part of that. The dock is mode-dependent by
      construction - chord practice's feedback panel and solo practice's are
      different things of different heights - and the chart takes whatever is
      left, so it is a little taller in solo. What would be wrong is the chart
      being squeezed to nothing by a dock that grew, which is what this watches:
      room for more than one line of music, in either mode. */
  check(`and the chart keeps its room either way `
        + `(${chordsLayout.chartHeight}px chords, ${soloLayout.chartHeight}px solo)`,
        chordsLayout.chartHeight > 200 && soloLayout.chartHeight > 200);

  // A voicing carried into solo practice is a chord nothing over here reads -
  // it just sits on the keyboard looking pressed.
  check(`switching modes lets go of the keys (${stillHeld} held before)`,
        stillHeld > 0 && (await page.locator("#keyboard .key[aria-pressed='true']").count()) === 0);

  // Start from bar one rather than wherever the last section left off. Clicking
  // a bar you are already on opens it, so which bar is selected decides whether
  // these clicks move or open - the test has to know, not hope.
  await page.locator("#systems .bar").first().click();
  await page.waitForFunction(
    () => document.querySelector("#soloBarTally, #soloNote") !== null, null, { timeout: 10000 });

  check("solo mode shows its own panel", await page.locator("#soloPanel").isVisible());
  check("and puts the chord feedback away", await page.locator("#feedback").isHidden());

  /*  Show me a line: the half solo practice never had.

      The button used to say "Which scale?" and hand back a set, while the same
      button in chord practice put a voicing under the hands. What is worth
      asserting is not that some text changed - it is that notes actually
      sound, that they are the line the engine wrote, and that pressing again
      gives a different one rather than the same line for ever. */
  const lineShown = async () => page.evaluate(() =>
    document.querySelector("#soloAgainst").textContent);

  // `textContent`, not `innerText`: the dock buttons are uppercased in CSS and
  // `innerText` reports what is rendered, so the assertion would be about the
  // stylesheet rather than about the label.
  const lineButton = (await page.locator("#showVoicing").textContent()).trim();

  check(`solo practice offers a line rather than a scale (${lineButton})`,
        lineButton === "Show me a line");

  await page.locator("#showVoicing").click();
  await page.waitForFunction(
    () => /^[A-G]/.test(document.querySelector("#soloAgainst").textContent), null, { timeout: 15000 });

  const firstLine = await lineShown();

  /*  Waited for, not sampled, because the keys **strobe**: `writeLine` sets
      `#soloAgainst` synchronously and then schedules one `setTimeout` per
      note, and `flashKey` holds each key for `beat * 460`ms - about 230 of
      the 250ms between eighths at 120bpm. So the keyboard is dark before the
      first note, dark for ~20ms between every pair after it, and dark again
      once the line ends, and reading the count once asked which of those the
      round trip happened to land in.

      Measured rather than assumed, after this failed in CI and passed here:
      the line itself is identical in both (`D5 E5 F5 G5 E5 C5 D5`), and the
      immediate count is 1 on three runs in a row locally against CI's 0. The
      line is deterministic and the sample is not, which leaves the sampling
      as the only thing that can differ.

      Waiting asserts what the check is named for - that the notes are sounded
      onto the keys at all - rather than that one was mid-flash at a moment
      nothing controls. A timeout reads back as none lit rather than throwing,
      so a real regression stays one FAIL and does not abort the run. */
  const lit = await page.waitForFunction(
    () => document.querySelectorAll("#keyboard .key.sounded").length,
    null, { timeout: 8000 }).then(found => found.jsonValue(), () => 0);

  check(`a line is written over the bar (${firstLine.split(".")[0]})`,
        firstLine.split(" ").length > 2);
  check(`and its notes are sounded onto the keys (${lit} lit)`, lit > 0);

  // Pressing again is another line. The seed moves, or the button is a
  // one-shot dressed up as something you can keep asking.
  await page.waitForTimeout(400);
  await page.locator("#showVoicing").click();
  await page.waitForFunction(
    (was) => document.querySelector("#soloAgainst").textContent !== was,
    firstLine, { timeout: 15000 });

  check("and pressing again writes a different one", (await lineShown()) !== firstLine);
  check("the voicing shape has no say over a single note",
        await page.locator("[data-mode='chords']").first().isHidden());

  /*  The line says what it drew on.

      Part of what it plays is quoted from a catalogue of documented devices
      rather than generated, and this app explains every substitution it offers
      rather than just making one - a line it could not explain would be the
      one thing here arriving from nowhere. Pressed a few times because which
      phrases quote is a weighted draw: over one bar of Dm7 some lines are
      written from atoms and credit nobody, which is correct. */
  let credited = "";

  for (let go = 0; go < 6 && !credited; go++) {
    await page.waitForTimeout(250);
    await page.locator("#showVoicing").click();
    await page.waitForTimeout(250);

    const said = await lineShown();

    if (said.includes("Quoting ")) credited = said;
  }

  check(`a line names what it quoted (${credited.split("Quoting ")[1] || "never quoted"})`,
        credited.includes("Quoting "));

  /*  And the negative control, which is the half that matters: a chart no lick
      can be played over still writes a line, and credits nobody. A page that
      always found something to credit would pass the check above while
      inventing provenance, which is the one thing a catalogue carrying
      attributions must never do.

      The chart used to be four chords of qualities the catalogue reached over
      nothing at all. It reaches all eight now, so this one fails on the
      boundary rule instead: both licks written over a sus and a minor-major
      want two bars of the chord, and each of these gets one. Same chart as the
      engine's own negative controls, deliberately - three checks agreeing about
      which chart quotes nothing is one fact, and three different charts would
      be three.

      On a page of its own, because the alternative is editing this one's chart
      and putting it back - and `#progression` holds what was last *typed*
      rather than what is on the stand, so "putting it back" quietly left the
      main page on a four-bar tune and a loop check three hundred lines later
      failed instead. A control that has to mutate shared state is a control
      that will break something else. */
  {
    const plain = await browser.newPage({ viewport: { width: 1280, height: 860 } });

    await plain.goto(`${origin}/index.html`, { waitUntil: "load" });
    await plain.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await plain.locator("#helpDialog[open]").count()) await plain.locator("#helpClose").click();

    await plain.locator("#modeSolo").click();
    if (await plain.locator("#helpDialog[open]").count()) await plain.locator("#helpClose").click();

    await plain.locator("#chartButton").click();
    await plain.locator("#editToggle").click();
    await plain.fill("#progression", "| Csus4 | CmMaj7 | Ebsus4 | AbmMaj7 |");
    await plain.dispatchEvent("#progression", "input");

    await plain.waitForFunction(
      () => /sus/.test((document.querySelector("#systems .chord") || {}).textContent || ""),
      null, { timeout: 10000 });

    let uncredited = true;
    let wrote = false;

    for (let go = 0; go < 4; go++) {
      await plain.waitForTimeout(250);
      await plain.locator("#showVoicing").click();
      await plain.waitForTimeout(400);

      const said = await plain.evaluate(() =>
        document.querySelector("#soloAgainst").textContent);

      if (/^[A-G]/.test(said)) wrote = true;
      if (said.includes("Quoting ")) uncredited = false;
    }

    check("and still writes a line where the catalogue has nothing", wrote);
    check("crediting nobody, rather than the nearest thing it had", uncredited);

    await plain.close();
  }

  /*  Playing from the computer keys.

      On a page of its own, for the reason the control above is: it turns a
      setting on, holds notes down and types into the chart editor, and a check
      three hundred lines later should not have to know that.

      What is worth checking here is not that a listener exists. It is the four
      things that would each be a silent bug: the map, the chord (the thing a
      mouse cannot do at all), the setting actually gating it, and the editor
      keeping its letters. */
  {
    const typed = await browser.newPage({ viewport: { width: 1280, height: 860 } });

    await typed.goto(`${origin}/index.html`, { waitUntil: "load" });
    await typed.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await typed.locator("#helpDialog[open]").count()) await typed.locator("#helpClose").click();

    const pressed = () => typed.evaluate(() =>
      Array.from(document.querySelectorAll('.key[aria-pressed="true"]'))
           .map((key) => Number(key.dataset.note)));

    /*  The negative control first, before anything is turned on: a letter on a
        page where the setting is off has to do nothing at all. Checked first
        because afterwards the page is in the other state for good. */
    await typed.keyboard.down("KeyZ");
    await typed.waitForTimeout(150);
    const beforeOn = await pressed();
    await typed.keyboard.up("KeyZ");

    check("a letter plays nothing until the setting is on", beforeOn.length === 0);

    await typed.locator("#menuButton").click();
    await typed.locator("#typeToPlay").check();
    await typed.locator("#menuButton").click();

    /*  Every key, against the notes they are supposed to be. A twenty-five
        entry map is exactly where a typo lives, and a typo there is a key that
        plays the wrong note - which no behavioural check would ever notice,
        because something did sound. */
    const CODES = ["KeyZ", "KeyS", "KeyX", "KeyD", "KeyC", "KeyV", "KeyG", "KeyB",
                   "KeyH", "KeyN", "KeyJ", "KeyM", "KeyQ", "Digit2", "KeyW", "Digit3",
                   "KeyE", "KeyR", "Digit5", "KeyT", "Digit6", "KeyY", "Digit7",
                   "KeyU", "KeyI"];

    const wrong = [];

    for (let i = 0; i < CODES.length; i++) {
      await typed.keyboard.down(CODES[i]);
      await typed.waitForTimeout(90);
      const held = await pressed();
      await typed.keyboard.up(CODES[i]);
      await typed.waitForTimeout(30);

      if (held.length !== 1 || held[0] !== 48 + i)
        wrong.push(`${CODES[i]} -> ${held.join("+") || "nothing"}, want ${48 + i}`);
    }

    check(`two rows of keys are two octaves, C3 to C5`
          + `${wrong.length ? " (" + wrong.slice(0, 3).join("; ") + ")" : ""}`,
          wrong.length === 0);

    /*  The chord, which is the whole reason this exists: a pointer plays one
        key at a time however fast it is clicked, so before this there was no
        way to strike a voicing as one gesture without hardware. Three keys
        down together have to read as one voicing rather than as three notes. */
    await typed.locator("#clearKeys").click();

    for (const code of ["KeyZ", "KeyC", "KeyB"]) await typed.keyboard.down(code);
    await typed.waitForTimeout(250);

    const chord = await pressed();
    const played = (await typed.locator("#played").innerText()).trim();

    for (const code of ["KeyZ", "KeyC", "KeyB"]) await typed.keyboard.up(code);

    check(`three keys at once are one voicing (${played || "nothing"})`,
          chord.length === 3 && chord[0] === 48 && chord[1] === 52 && chord[2] === 55
            && /C3/.test(played) && /E3/.test(played) && /G3/.test(played));

    /*  The dock follows, which is what `playingByKey()` is for: there is
        nothing left for Play chord to do once the keys are being played rather
        than clicked, and the pedal now has releases to hold back. */
    check("the dock knows the keys are being played rather than clicked",
          await typed.evaluate(() => document.querySelector("#playChord").hidden
                                  && !document.querySelector("#sustainPedal").hidden));

    /*  And the guard that would be a daily annoyance rather than an edge case:
        a chart is typed into a textarea, in letters that are also notes. Both
        halves are asserted - no note sounds, *and* the characters arrive -
        because a `preventDefault` in the wrong place would pass the first. */
    await typed.locator("#clearKeys").click();
    await typed.locator("#chartButton").click();
    await typed.locator("#editToggle").click();
    await typed.locator("#progression").focus();
    await typed.keyboard.type("zxcv");
    await typed.waitForTimeout(150);

    const editing = await typed.evaluate(() => ({
      held: document.querySelectorAll('.key[aria-pressed="true"]').length,
      typed: document.querySelector("#progression").value.indexOf("zxcv") !== -1
    }));

    check("typing a chart types rather than plays", editing.held === 0 && editing.typed);

    /*  And nothing was taken from the keys that already meant something. Space
        is the transport everywhere a musician meets one and is not in the map,
        but a map that grew a `Space` entry, or a `preventDefault` reaching
        wider than its guards, would both land here. */
    await typed.locator("#chartButton").click();
    await typed.locator("#modeSolo").click();
    if (await typed.locator("#helpDialog[open]").count()) await typed.locator("#helpClose").click();

    await typed.keyboard.press("Space");

    // Arming asks the engine for a take, so it lands a tick later.
    const armed = await typed.waitForFunction(
      () => document.querySelector("#armTake").getAttribute("aria-pressed") === "true",
      null, { timeout: 10000 }).then(() => true, () => false);

    await typed.keyboard.press("Space");

    check("Space still arms a take with the keys live", armed);

    await typed.close();
  }

  /*  In time, the line stops being a demo and joins the band.

      What is asserted is that pressing it starts the clock and says the line
      keeps coming round - the two things that make it something to play along
      with rather than to listen to once. The old behaviour scheduled from the
      button press and shared no origin with the click at all, which is why
      there was nothing to be late against. */
  await page.locator("#playLive").click();
  await page.locator("#showVoicing").click();

  await page.waitForFunction(
    () => document.querySelector("#armTake") !== null
       && document.querySelector("#systems .bar.rolling") !== null,
    null, { timeout: 15000 });

  const rollingWithoutATake =
    (await page.locator("#armTake").getAttribute("aria-pressed")) === "false"
    && (await page.locator("#systems .bar.rolling").count()) > 0;

  check("In time, a line rolls the band without arming a take",
        rollingWithoutATake);

  check("and it says it will come round again",
        (await lineShown()).includes("comes round"));

  // Stopping the clock stops the model with it - a plan left armed would
  // start playing again the next time anything rolled.
  await page.locator("#playStatic").click();
  await page.waitForFunction(
    () => document.querySelectorAll("#systems .bar.rolling").length === 0,
    null, { timeout: 10000 });

  check("and stopping the clock stops the line with it",
        (await page.locator("#systems .bar.rolling").count()) === 0);

  /*  Put the board back before the reading checks below.

      A roll moves the selected bar, and the model's notes flash keys the same
      way a played note does - so leaving either in flight means the next check
      reads a keyboard this one was still using. Back to bar one, and long
      enough for the last flash to expire. */
  await page.waitForTimeout(700);

  /*  Selected directly rather than through `goToBar`, which is declared further
      down this file and is a `const` - not hoisted, so it cannot be called from
      up here. Only clicked when the roll left the selection somewhere else,
      because clicking the bar that is already selected opens its dialog - and
      that dialog covers the keyboard every check below this one needs. */
  const selectedNow = await page.evaluate(() => {
    const bar = document.querySelector('#systems .bar[aria-pressed="true"]');
    return bar ? Number(bar.dataset.index) : -1;
  });

  if (selectedNow !== 0) {
    await page.evaluate(() => {
      const bar = document.querySelector('#systems .bar[data-index="0"]');
      if (bar) bar.click();
    });
  }

  // And whatever may have opened, shut - belt as well as braces, since the
  // whole point of this block is to hand the keyboard back uncovered.
  await page.evaluate(() => {
    const dialog = document.querySelector("#chordDialog");
    if (dialog && dialog.open) dialog.close();
  });

  /*  And the vocabulary these reading checks are written against, said out
      loud rather than inherited from whatever the default happens to be.

      It used to be inherited, and that broke here: the line style now carries
      the scale vocabulary, so the default went from "modes" to "bebop" - and
      **D Bebop Dorian contains F#**, which is the note the enclosure check
      below plays as a chromatic approach to G. Read against the bebop scale it
      is an ordinary scale tone and never gets promoted, so the check waits for
      a colour that is never coming. A test that depends on a vocabulary should
      name it.

      Opened and shut by hand because `openReading` is declared much further
      down this file and is a `const` - not hoisted. */
  await page.locator("#readingButton").click();
  await page.selectOption("#lineStyle", "modal");
  await page.locator("#readingButton").click();

  await page.waitForTimeout(200);

  // Bar one is Dm7: D is its root, and Db is in neither the chord nor D Dorian.
  await soloKey(62).click();
  await page.waitForFunction(
    () => document.querySelector("#soloNote").dataset.colour !== undefined, null, { timeout: 10000 });
  check(`a note is read back (${(await readout()).replace(/\s+/g, " ")})`,
        (await page.locator("#soloNote").getAttribute("data-colour")) === "chordTone");

  // A note outside the harmony is not called outside the moment it is played:
  // nothing knows that yet. It is open, and what the page can say is what would
  // close it.
  await soloKey(61).click();
  await page.waitForFunction(
    () => document.querySelector("#soloNote").dataset.colour === "unresolved",
    null, { timeout: 10000 });
  check(`a note outside the harmony is open rather than wrong `
        + `(${(await page.locator("#soloAgainst").innerText()).replace(/\s+/g, " ")})`,
        /lands on/.test(await page.locator("#soloAgainst").innerText()));

  // The chip is the part a player actually catches: it sits in one place, it
  // has no colour while the note is open, and the key stays lit under it.
  check(`the open note is on show, uncoloured, while it is open `
        + `(${await page.locator("#soloOpen").innerText()})`,
        (await page.locator("#soloOpen").isVisible())
        && (await page.locator("#soloOpen").getAttribute("data-colour")) === null
        && (await page.locator('#keyboard .key[data-note="61"].sounded').count()) === 1);

  // ...and once the line steps home from it, it is read again as an approach.
  // This is the one behaviour in solo mode that changes after the fact, so it
  // is the one worth driving end to end rather than trusting.
  await soloKey(62).click();
  await page.waitForFunction(
    () => document.querySelector("#soloOpen").dataset.colour === "approach",
    null, { timeout: 10000 });
  check(`an outside note that steps home is read again as an approach `
        + `(${await page.locator("#soloOpen").innerText()})`, true);

  // The other half, and the only place the app ever says a note did not work:
  // an open note the line never closed. The note straight after it lands
  // somewhere else, which is the earliest moment that is true - so it is the
  // moment it has to be said, not the one after.
  await soloKey(61).click();
  await soloKey(69).click();
  await page.waitForFunction(
    () => document.querySelector("#soloOpen").dataset.colour === "outside",
    null, { timeout: 10000 });
  check(`a note the line never closed is flagged by the very next note `
        + `(${await page.locator("#soloOpen").innerText()})`, true);

  // And the key it was played on lights in the verdict's colour, because the
  // note being answered is behind the one under the player's fingers.
  check("the key the open note was played on says how it ended",
        (await page.locator('#keyboard .key[data-note="61"]').getAttribute("data-colour")) === "outside");

  // An enclosure is an approach note everywhere a tier is counted, and its own
  // colour on the key and the chip, where one note's story is being told.
  for (const note of [63, 61, 62]) { await soloKey(note).click(); await page.waitForTimeout(120); }

  await page.waitForFunction(
    () => document.querySelector("#soloOpen").dataset.colour === "enclosure",
    null, { timeout: 10000 });
  check(`an enclosure is told apart from a plain approach `
        + `(${await page.locator("#soloOpen").innerText()})`,
        (await page.locator('#keyboard .key[data-note="63"]').getAttribute("data-colour")) === "enclosure"
        && (await page.locator('#keyboard .key[data-note="61"]').getAttribute("data-colour")) === "enclosure");

  /*  One note can close one open note and pass the window on another at the
      same moment: G is the chromatic approach the F# earned, and the Eb before
      it enclosed nothing. Both have to be let go of - handling only the first
      list that had anything in it left the other key lit and breathing for the
      rest of the take. */
  for (const note of [63, 66, 67]) { await soloKey(note).click(); await page.waitForTimeout(120); }

  await page.waitForFunction(
    () => document.querySelector('#keyboard .key[data-note="66"]').dataset.colour === "approach",
    null, { timeout: 10000 });
  check(`a note that closes one and strands another lets go of both `
        + `(${await page.locator("#soloOpen").innerText()})`,
        (await page.locator('#keyboard .key[data-note="63"]').getAttribute("data-colour")) === "outside"
        && (await page.locator('#keyboard .key.sounded[data-colour="unresolved"]').count()) === 0);

  /*  Chords in a line: a player comping behind themselves, or soloing in
      blocks. A G13, the same shape with two voices pushed down a semitone to
      make a G7alt, then a Cmaj7 - which is the most ordinary way there is of
      getting from the one to the other, and which read as a handful of notes
      that went nowhere until the page started saying which notes were struck
      together. The Ab steps into the G of the next voicing at the same moment
      the Eb steps into its D.

      Driven over MIDI because that is the only input that can strike two notes
      at once, and struck in one synchronous burst the way a keyboard sends
      them. */
  await page.locator("#menuButton").click();
  await page.locator("#connectMidi").click();
  await page.waitForFunction(
    () => document.querySelector("#midiStatus").classList.contains("good"),
    null, { timeout: 10000 });

  check(`a MIDI keyboard is seen (${(await page.locator("#midiStatus").innerText()).trim()})`, true);

  await page.locator("#menuButton").click();

  await page.evaluate(() => {
    const voicings = [[53, 57, 59, 64], [53, 56, 59, 63], [52, 55, 59, 62]];

    return voicings.reduce((wait, voicing) => wait.then(() => {
      voicing.forEach((note) => window.__midi.send([0x90, note, 80]));
      voicing.forEach((note) => window.__midi.send([0x80, note, 0]));

      return new Promise((done) => setTimeout(done, 200));
    }), Promise.resolve());
  });

  await page.waitForFunction(
    () => document.querySelector('#keyboard .key[data-note="56"]').dataset.colour === "approach",
    null, { timeout: 10000 });

  check(`a voicing moving chromatically into the next one resolves voice by voice `
        + `(${await page.locator("#soloOpen").innerText()})`,
        (await page.locator('#keyboard .key[data-note="63"]').getAttribute("data-colour")) === "approach");

  // And nothing was left lit asking a question that had been answered.
  check("neither voice was left hanging",
        (await page.locator('#keyboard .key[data-colour="outside"]').count()) === 0);

  /*  And read as a chord, which is the other half of what "struck together"
      buys. With four keys down the page stops reporting whichever of them
      arrived last - the line's note is the one on top, and underneath it is a
      chord with a name. The verdict is the engine's sentence, so this asserts
      that one arrived rather than checking its wording. */
  const chordLine = (await page.locator("#soloNote").innerText()).trim();
  const chordVerdict = (await page.locator("#soloAgainst").innerText()).trim();

  check(`a chord in the line is read as a chord (${chordLine})`,
        chordLine.includes("on top of 4 notes struck together"));
  check(`and it is named against the bar (${chordVerdict})`,
        /says|reads as|no one name/.test(chordVerdict));

  // The control, and the reason the shell has to be the one to say it: the
  // same pitches clicked one at a time are the line they actually are.
  for (const note of [53, 56, 59, 63]) { await soloKey(note).click(); await page.waitForTimeout(90); }
  for (const note of [52, 55, 59, 62]) { await soloKey(note).click(); await page.waitForTimeout(90); }

  await page.waitForFunction(
    () => document.querySelector('#keyboard .key[data-note="56"]').dataset.colour === "outside",
    null, { timeout: 10000 });

  check("the same notes played one at a time are read as the line they are", true);

  // The same control, for the chord reading: one note at a time is a line, and
  // a line has no chord in it to read.
  check("and a line is not read as a chord",
        ! (await page.locator("#soloNote").innerText()).includes("struck together"));

  // Nothing is counted until a take is armed.
  check("nothing is counted before arming", await page.locator("#soloTallies").isHidden());

  // The same bar, opened in solo mode, is about scales instead.
  const soloBar = bars.first();
  await soloBar.click();
  await page.waitForSelector("#chordDialog[open]", { timeout: 10000 });

  const scale = (await page.locator("#scaleName").innerText()).trim();
  check(`a scale is named in solo mode (${scale || "nothing"})`, scale.length > 0);
  check("the scale has its notes", (await page.locator("#scaleNotes li").count()) >= 5);
  check("and reharmonisation is not offered here",
        await page.locator("#panelReharm").isHidden());

  const alternatives = await page.locator("#scaleRows li").count();
  check(`alternative scales are offered (${alternatives})`, alternatives > 0);

  // Choosing one re-aims the bar rather than only redrawing the panel.
  if (alternatives > 1) {
    await page.locator("#scaleRows li button").nth(1).click();
    const chosen = (await page.locator("#scaleName").innerText()).trim();
    check(`choosing a scale takes (${chosen})`, chosen !== scale);

    await page.locator("#dialogClose").click();

    // The dock names what the engine is holding you to, the way chord practice
    // names the chord it expects - so it has to be the scale just chosen, not
    // the engine's own first answer.
    await page.waitForFunction(
      (want) => document.querySelector("#soloScale").textContent.trim() === want,
      chosen, { timeout: 10000 }).catch(() => {});
    check(`the dock names the scale being read against (${await page.locator("#soloScale").innerText()})`,
          (await page.locator("#soloScale").innerText()).trim() === chosen);

    // Reopening the bar must not quietly reset that choice: the engine would
    // still be reading against it while the panel highlighted another.
    await page.locator("#systems .bar").first().click();
    await page.waitForSelector("#chordDialog[open]", { timeout: 10000 });
    check("reopening the bar keeps the scale that was chosen",
          (await page.locator("#scaleName").innerText()).trim() === chosen
          && (await page.locator("#soloScale").innerText()).trim() === chosen);
  }

  await page.locator("#dialogClose").click();

  // The style picker narrows the vocabulary, and its list comes from the engine.
  // A `count()` reads a hidden element perfectly well, so this needs no panel.
  const styles = await page.locator("#lineStyle option").count();
  check(`the engine's line styles fill the menu (${styles})`, styles >= 4);

  /*  In time puts a clock behind the chart. Driven fast and looped over two
      bars, so the test watches a real roll rather than a stubbed one.

      Reached without opening anything: the switch, the tempo, the metre and
      the take button are on the transport strip. Every click on one of them
      below used to be a pair of menu clicks around it, and a pair with half of
      it missing leaves the menu hanging open over the page - which is why they
      came out together rather than one at a time. */
  await page.locator("#playLive").click();

  // The tempo and the metre are on the transport strip, not in a menu, so they
  // are readable and reachable while playing rather than behind a button.
  check("the tempo mark is on the transport strip",
        (await page.locator("#metreRow").isVisible())
        && (await page.locator(".transport #tempo").count()) === 1
        && (await page.locator(".transport #timeSig").count()) === 1);

  // What is left of the old Playing group is one popover off the strip: the
  // things a take is set up with rather than played with.
  await page.locator("#transportButton").click();
  check("choosing in time reveals what a clock needs",
        (await page.locator("#countInRow").isVisible())
        && (await page.locator("#loopRow").isVisible()));

  // A loop nobody has chosen is the whole tune, not bar one to bar one.
  check(`the loop starts as the whole chart `
        + `(${await page.locator("#loopFrom").inputValue()}-${await page.locator("#loopTo").inputValue()})`,
        (await page.locator("#loopFrom").inputValue()) === "0"
        && (await page.locator("#loopTo").inputValue()) === "11");
  await page.locator("#transportButton").click();

  // Count in first, which is the default: the dots count and the chart waits.
  // One button does both jobs now - starting a take is what sets it rolling.
  await page.locator("#armTake").click();
  await page.waitForFunction(
    () => document.querySelector("#beatRow").classList.contains("counting"),
    null, { timeout: 10000 });
  check("a count-in counts before the chart moves",
        (await page.locator("#systems .bar.rolling").count()) === 0);
  check("one button arms the take and starts the clock",
        (await page.locator("#armTake").getAttribute("aria-pressed")) === "true");
  await page.locator("#armTake").click();
  check("and stopping it stops both",
        (await page.locator("#armTake").getAttribute("aria-pressed")) === "false"
        && !(await page.locator("#beatRow").isVisible()));

  // The metre is the chart's, and the dots are the metre's.
  await page.selectOption("#timeSig", "3/4");
  check("the metre fills the beat row (3)",
        (await page.locator("#beatRow .beat").count()) === 3);
  await page.selectOption("#timeSig", "4/4");

  await page.locator("#transportButton").click();
  await page.uncheck("#countIn");

  /*  `{ index: n }`, never a bare string. These options carry value `0..11`
      and label `1..12`, and Playwright treats a bare string as matching
      either - so it takes the first option matching by value *or* label in
      document order, and "1" resolved to the option labelled 1, which is bar
      **one**. Measured, not reasoned about. This asked for a one-bar loop
      while the two checks below assumed two bars, and a one-bar loop is why
      the second of them could never have been anything but vacuous: a loop
      that never leaves bar one cannot be seen coming back to it. */
  await page.selectOption("#loopFrom", { index: 0 });   // bar 1
  await page.selectOption("#loopTo", { index: 1 });     // bar 2 - a two-bar loop
  await page.locator("#transportButton").click();

  await page.fill("#tempo", "300");
  await page.dispatchEvent("#tempo", "change");

  // A space typed into the tempo box is a character, not a command, so the
  // test leaves the field the way a player would before reaching for it.
  await page.locator("#tempo").press("Space");
  check("a space in the tempo box is not a transport key",
        (await page.locator("#armTake").getAttribute("aria-pressed")) === "false");

  // The space bar is the transport key everywhere else a musician meets one,
  // and it works from wherever the last click left the focus.
  await page.evaluate(() => document.activeElement.blur());
  await page.keyboard.press("Space");

  // Arming asks the engine for a take, so it lands a tick later even on the
  // web - the app awaits a bridge call for the same thing.
  await page.waitForFunction(
    () => document.querySelector("#armTake").getAttribute("aria-pressed") === "true",
    null, { timeout: 10000 });
  check("the space bar starts a take", true);

  /*  A bar at 300bpm is 800ms, so the chart has to have moved to bar two
      without anything being clicked.

      Bar two is addressed by document order - `querySelectorAll(...)[1]` -
      and not by `:nth-child`. A `.system`'s first child is its
      `.system-number`, so `.bar:nth-child(2)` is the *first* bar of a system
      rather than the second bar of the tune. This check used to wait for
      that, which is the bar the take starts on, so it passed at the downbeat
      without the clock having done anything. */
  await page.waitForFunction(
    () => document.querySelectorAll("#systems .bar")[1].classList.contains("rolling"),
    null, { timeout: 10000 });
  check("the clock moves the chart on its own", true);

  /*  ...and back round to bar one, because the loop is two bars long.

      This waits on the same expression the old version did, and the fix is
      not here - it is above. Exactly one bar carries the mark at a time
      (`markRollingBar` matches on `state.selected`), so "bar one is rolling"
      is a *transition* only if the wait begins once bar one has already let
      go of it. The check above is what guarantees that now; while it resolved
      at the downbeat, this one resolved at the downbeat too, against a bar
      that had never stopped rolling. One vacuous check was quietly making a
      second one vacuous. */
  await page.waitForFunction(
    () => document.querySelectorAll("#systems .bar")[0].classList.contains("rolling"),
    null, { timeout: 10000 });
  check("and loops the range it was given", true);

  await page.keyboard.press("Space");
  await page.waitForFunction(
    () => document.querySelector("#armTake").getAttribute("aria-pressed") === "false",
    null, { timeout: 10000 });
  check("and the space bar stops it again",
        (await page.locator("#systems .bar.rolling").count()) === 0);

  /*  Start slow and work up. What is worth asserting is not that a number in a
      box went up - it is that the clock followed it, and that it changed where
      a chorus begins rather than under a phrase. So this measures the beats:
      the gaps have to come in runs, one run per pass of the loop, each shorter
      than the last. */
  await page.locator("#transportButton").click();
  await page.check("#ramp");
  await page.fill("#rampBy", "20");
  await page.dispatchEvent("#rampBy", "change");
  await page.fill("#rampTo", "300");
  await page.dispatchEvent("#rampTo", "change");
  await page.selectOption("#loopTo", { index: 0 });   // one bar, so a chorus is four beats
  await page.locator("#transportButton").click();

  await page.fill("#tempo", "200");
  await page.dispatchEvent("#tempo", "change");
  await page.evaluate(() => document.activeElement.blur());

  // Inline rather than `forgetSounds`, which is declared below this point.
  await page.evaluate(() => { window.__sounded = []; });
  await page.keyboard.press("Space");
  await page.waitForTimeout(3000);
  await page.keyboard.press("Space");
  await page.waitForFunction(
    () => document.querySelector("#armTake").getAttribute("aria-pressed") === "false",
    null, { timeout: 10000 });

  const rampBeats = await page.evaluate(() =>
    window.__sounded.filter((s) => s.type === "square").map((s) => s.when).sort((a, b) => a - b));

  const rampGaps = rampBeats.slice(1).map((w, i) => w - rampBeats[i]);
  const rampTempi = [...new Set(rampGaps.map((g) => Math.round(60 / g)))];

  check(`the tempo ramp steps the clock, not just the box (${rampTempi.join(" -> ")})`,
        rampTempi.length > 1
        && rampTempi.every((t, i) => i === 0 || t > rampTempi[i - 1])
        && (await page.locator("#tempo").inputValue()) === String(rampTempi[rampTempi.length - 1]));

  // Each step lands on a chorus, never inside one: every run of equal gaps is
  // a whole number of bars long. A ramp that moved mid-phrase would pass the
  // check above and be the thing nobody could play against.
  const runs = rampGaps.reduce((out, gap) => {
    const last = out[out.length - 1];
    if (last && Math.abs(last.gap - gap) < 0.01) last.beats += 1;
    else out.push({ gap, beats: 1 });
    return out;
  }, []);

  check(`and steps on a chorus, not inside one (${runs.map((r) => r.beats).join("+")} beats)`,
        runs.slice(0, -1).every((run) => run.beats % 4 === 0));

  await page.locator("#transportButton").click();
  await page.uncheck("#ramp");
  // Index 0 is what the bare "1" here already resolved to - bar one, so this
  // is a one-bar loop and a chorus comes round every bar, which is what makes
  // the reharmonise-as-you-play exercise below observable in a short take.
  await page.selectOption("#loopTo", { index: 0 });
  await page.locator("#transportButton").click();
  await page.fill("#tempo", "300");
  await page.dispatchEvent("#tempo", "change");
  await page.evaluate(() => document.activeElement.blur());

  /*  The tune changing under you while you play it.

      A chart is a fixed thing to practise against and a real one is not - a
      band calls a substitution and everybody follows. One bar of the loop is
      reharmonised as each chorus comes round, and the point of the exercise is
      that you find out by reading the chart.

      Two halves, and the second matters as much as the first: it is an
      exercise, not an edit, so stopping the take has to put the tune back
      exactly as it was. */
  const chartNow = () => page.evaluate(() =>
    [...document.querySelectorAll("#systems .bar")]
      .map((bar) => (bar.dataset.label || "").replace(/^Bar \d+, /, "")).join(" | "));

  const before = await chartNow();

  await page.locator("#transportButton").click();
  await page.check("#reharmLive");
  await page.selectOption("#reharmReach", "advanced");
  await page.locator("#transportButton").click();
  await page.evaluate(() => document.activeElement.blur());

  await page.keyboard.press("Space");
  await page.waitForFunction(
    (was) => [...document.querySelectorAll("#systems .bar")]
               .map((bar) => (bar.dataset.label || "").replace(/^Bar \d+, /, "")).join(" | ") !== was,
    before, { timeout: 15000 });

  const during = await chartNow();

  check("the tune is reharmonised under you as a chorus comes round",
        during !== before);

  // And the bar it changed says so on the chart, the way one you chose by hand
  // does - a change you cannot see is one you cannot play.
  check("and the bar that moved is marked",
        (await page.locator("#systems .bar.reharmonised").count()) > 0);

  await page.keyboard.press("Space");
  await page.waitForFunction(
    () => document.querySelector("#armTake").getAttribute("aria-pressed") === "false",
    null, { timeout: 10000 });
  await page.waitForFunction(
    (was) => [...document.querySelectorAll("#systems .bar")]
               .map((bar) => (bar.dataset.label || "").replace(/^Bar \d+, /, "")).join(" | ") === was,
    before, { timeout: 10000 });

  check("and put back exactly as it was when the take stops", true);

  check("leaving no mark on the chart behind it",
        (await page.locator("#systems .bar.reharmonised").count()) === 0);

  /*  The same dialog, asked a different question.

      With a clock behind the chart and the exercise armed, the six plans stop
      being "rewrite the tune now" and become "which one should this take
      follow". Same list, same descriptions - listing them again in the menu
      would be a second copy of six write-ups to go stale - and the Static /
      In time split decides which question is being asked. */
  await page.locator("#chartButton").click();
  await page.locator("#planButton").click();   // which closes the panel behind it
  await page.waitForSelector("#planDialog[open]", { timeout: 10000 });

  const planTitle = (await page.locator("#planTitle").innerText()).trim();

  check(`the plan dialog asks about the take instead (${planTitle})`,
        planTitle === "Reharmonise as you play");

  // Picking one sets the take's plan rather than rewriting the chart, which is
  // the whole difference: nothing on screen may move yet.
  const beforePicking = await chartNow();

  await page.locator(".plan-name").first().click();
  await page.waitForFunction(() => !document.querySelector("#planDialog[open]"), null,
                             { timeout: 10000 });

  check("and choosing one arms the take rather than rewriting the chart",
        (await chartNow()) === beforePicking
        && (await page.locator("#reharmAmount").inputValue()) === "tune");

  /*  And the whole-tune mode really does move more than a bar. Escalating, so
      it is reharmonising what the last chorus left rather than the chart the
      take started from - which is what makes the tune go further out pass by
      pass instead of landing somewhere and staying. */
  await page.locator("#transportButton").click();
  await page.selectOption("#reharmAmount", "tune");
  await page.locator("#transportButton").click();
  await page.evaluate(() => document.activeElement.blur());

  const barsOf = (chart) => chart.split(" | ");
  const wholeBefore = await chartNow();

  await page.keyboard.press("Space");
  await page.waitForFunction(
    (was) => [...document.querySelectorAll("#systems .bar")]
               .map((bar) => (bar.dataset.label || "").replace(/^Bar \d+, /, "")).join(" | ") !== was,
    wholeBefore, { timeout: 20000 });

  const wholeDuring = await chartNow();
  const moved = barsOf(wholeBefore).filter((bar, i) => bar !== barsOf(wholeDuring)[i]).length;

  check(`the whole tune moves, not one bar of it (${moved} bars)`, moved > 1);

  await page.keyboard.press("Space");
  await page.waitForFunction(
    () => document.querySelector("#armTake").getAttribute("aria-pressed") === "false",
    null, { timeout: 10000 });
  await page.waitForFunction(
    (was) => [...document.querySelectorAll("#systems .bar")]
               .map((bar) => (bar.dataset.label || "").replace(/^Bar \d+, /, "")).join(" | ") === was,
    wholeBefore, { timeout: 10000 });

  check("and a whole-tune take puts every bar of it back", true);

  await page.locator("#transportButton").click();
  // Back to a bar before switching off: the amount goes away with the
  // exercise, and a hidden select is one nothing can choose from.
  await page.selectOption("#reharmAmount", "bar");
  await page.uncheck("#reharmLive");
  await page.locator("#transportButton").click();
  await page.evaluate(() => document.activeElement.blur());

  // Off the clock the dialog goes back to meaning what it always meant.
  await page.locator("#playStatic").click();
  await page.locator("#chartButton").click();
  await page.locator("#planButton").click();
  await page.waitForSelector("#planDialog[open]", { timeout: 10000 });

  check("and means rewrite-it-now again once the clock is off",
        (await page.locator("#planTitle").innerText()).trim() === "Reharmonise");

  await page.locator("#planClose").click();
  await page.locator("#playLive").click();
  await page.evaluate(() => document.activeElement.blur());


  // --- comping ------------------------------------------------------------
  // The band behind the soloist. The engine says which notes; everything the
  // page does is when - so these checks read the notes that actually sounded.
  //
  // The piano's voices are sines; the metronome's click is a square wave, and
  // sorting by that is what keeps the click out of these numbers. Every note
  // builds two oscillators - a carrier, which is the pitch, and the tine
  // ringing it, which is not a note - so only every other one counts.
  const compedVoicing = async () => {
    const sounded = await page.evaluate(() => window.__sounded);

    return sounded.filter((s) => s.type === "sine")
                  .map((s) => Math.round(69 + 12 * Math.log2(s.hz / 440)))
                  .filter((note, i) => i % 2 === 0)
                  .slice(0, 4);
  };

  const forgetSounds = () => page.evaluate(() => {
    window.__sounded = [];
    window.__released = [];
    window.__gains = [];
  });

  /*  Whether the band is on offer at all. It is a section of the settings
      panel now rather than a button beside the chart, so `isVisible` would be
      answering "is the panel open" - read the section's own `hidden` instead,
      which is the thing `applyMode` sets and is true of it whether or not
      anyone has opened anything. */
  // The band group became a panel of its own, so what says there is a band
  // to hear is whether its button is there at all.
  const bandOffered = () => page.evaluate(() => !document.querySelector("#bandWrap").hidden);

  /*  Two things sit between this and a bar: the settings panel, which at a
      phone width is drawn over most of the page, and the bar's own dialog,
      which a second click on the bar already selected opens. Close both, or
      everything after this is clicking on something else. */
  const goToBar = async (n) => {
    if (!(await page.locator("#menuPanel").isHidden()))
      await page.locator("#menuButton").click();

    // The band's panel hangs over the chart, so it has to be out of the way
    // before a bar can be clicked. The page closes it on any outside click,
    // which is the same thing a person experiences - but Playwright refuses to
    // click through a covering element, so the test does it in the open.
    if (!(await page.locator("#bandPanel").isHidden()))
      await page.locator("#bandButton").click();

    await bars.nth(n).click();

    if (await page.locator("#chordDialog[open]").count())
      await page.locator("#dialogClose").click();
  };

  await page.locator("#menuButton").click();
  /*  The band moved out of the settings panel and into one of its own, hung
      from the right of the chart's row - so reaching a band control means
      opening that panel rather than Practice.

      Idempotent on purpose. The checks below toggle panels freely and clicking
      a bar closes whichever is open, so asking for the band panel before every
      band control is more robust than pairing each open with its close. */
  /*  Voicings and Scales left the settings panel too, into one panel of their
      own beside the band's - one button between them, since the two questions
      are never both on offer. */
  const openReading = async (target = page) => {
    if (!(await target.locator("#menuPanel").isHidden())) {
      if (await target.locator("#menuClose").isVisible())
        await target.locator("#menuClose").click();
      else
        await target.locator("#menuButton").click();
    }

    if (await target.locator("#readingPanel[hidden]").count())
      await target.locator("#readingButton").click();
  };

  const openBand = async (target = page) => {
    /*  Practice hangs down over the chart's row and covers this button, so it
        gets out of the way first - which is what a person does too.

        Below 760px that panel is a bottom sheet sitting over its own button,
        which is why it has a close row at all, so the way out depends on the
        width. Clicking the button there waits forever on a sheet that is
        covering it. */
    if (!(await target.locator("#menuPanel").isHidden())) {
      if (await target.locator("#menuClose").isVisible())
        await target.locator("#menuClose").click();
      else
        await target.locator("#menuButton").click();
    }

    if (await target.locator("#bandPanel[hidden]").count())
      await target.locator("#bandButton").click();
  };

  // Three instruments, all three of them playable. This asserted that one was
  // disabled for as long as the drummer was named and not built; the kit is
  // the thing that changed, not the test's opinion of it.
  check("comping offers a band of three, all of them playable",
        (await page.locator("#bandButton").isVisible())
        && (await page.locator("#bandPanel input[type=checkbox]").count()) === 3
        && (await page.locator("#bandPanel input:disabled").count()) === 0);

  // Two recorded basses, and neither is on the player's own sound menu: nobody
  // practises voicings on a double bass.
  await openBand();
  const bassSounds = await page.locator("#bassSound option").allInnerTexts();

  check(`the bass has its own recorded instruments (${bassSounds.join(", ")})`,
        bassSounds.some((name) => /upright/i.test(name))
        && bassSounds.some((name) => /electric/i.test(name))
        && !(await page.locator("#soundBank option[value=upright]").count()));

  // One registry of sounds, not a second copy of the list.
  await openBand();
  const compSounds = await page.locator("#compSound option").allInnerTexts();
  const menuSounds = await page.locator("#soundBank option").allInnerTexts();

  check(`the band is offered the same sounds as the player (${compSounds.join(", ")})`,
        compSounds.length === menuSounds.length
        && compSounds.every((name, i) => name === menuSounds[i]));

  // On bar one first: clicking a bar closes whichever panel is open, so the
  // toggle has to be the last thing touched before the sound is read.
  await page.locator("#menuButton").click();
  await goToBar(0);
  await page.locator("#menuButton").click();
  await forgetSounds();
  await openBand();
  await page.locator("#compPiano").check();
  await page.waitForFunction(() => window.__sounded.length >= 8, null, { timeout: 10000 });

  const overDm7 = await compedVoicing();
  check(`the band comps the bar it is switched on over (${overDm7.join(" ")})`,
        overDm7.length === 4);

  // Rootless: a two-handed voicing of Dm7 has no D in it, and it sits under
  // where a soloist plays rather than on top of them.
  check("what it plays is a rootless voicing, below the line",
        overDm7.every((note) => note % 12 !== 2)
        && overDm7[0] >= 45 && overDm7[3] <= 84);

  await forgetSounds();
  await goToBar(1);
  await page.waitForFunction(() => window.__sounded.length >= 8, null, { timeout: 10000 });

  const overG7 = await compedVoicing();

  // The whole point of asking the engine for the *next* voicing rather than a
  // fresh one: Dm7 to G7 shares two notes, and a comp that re-spelled every
  // chord would move every finger.
  const held = overG7.filter((note) => overDm7.indexOf(note) !== -1).length;
  check(`moving on leads the voicing from the last one (${overG7.join(" ")}, ${held} held)`,
        held >= 2);

  await page.locator("#menuButton").click();
  await openBand();
  await page.selectOption("#compSound", "silent");
  await forgetSounds();
  await goToBar(2);
  await page.waitForTimeout(600);
  check("a band set to silent is silent", (await compedVoicing()).length === 0);

  // --- comping styles, and the rhythm they actually play ------------------
  // The generator's output only means something if it reaches the speakers, so
  // these read the times the page scheduled rather than the plan it was given.

  await page.locator("#menuButton").click();

  // The check above left the band silent, and a silent band schedules nothing
  // for these to read.
  await openBand();
  await page.selectOption("#compSound", { value: "ep" });

  await openBand();
  const compStyleNames = await page.locator("#compStyle option").allInnerTexts();

  await openBand();
  check(`the comping styles come from the engine (${compStyleNames.length})`,
        compStyleNames.length >= 2
        && (await page.locator("#compStyleNote").innerText()).trim().length > 0);

  // Loop one bar, fast, no count-in, so a few bars go by quickly. The options
  // are selected by value: their labels are bar numbers, and "1" as a label is
  // bar index 0, which is a one-bar loop when you wanted two.
  await page.locator("#menuButton").click();
  await page.locator("#transportButton").click();
  await page.uncheck("#countIn");
  await page.selectOption("#loopFrom", { value: "0" });
  await page.selectOption("#loopTo", { value: "3" });
  await page.locator("#transportButton").click();
  await page.fill("#tempo", "240");
  await page.dispatchEvent("#tempo", "change");
  await page.evaluate(() => document.activeElement.blur());

  /** Rolls a take in one comping style and returns when each chord was struck,
      in beats from the first click. */
  const compRhythmOf = async (style, bpm) => {
    await page.locator("#menuButton").click();
    await openBand();
    await page.selectOption("#compStyle", style);
    await openBand();
    await page.locator("#compPiano").check();
    await page.locator("#menuButton").click();

    /*  Only when a caller asks for one. Setting the tempo re-anchors the
        clock, and two rolls meant to be compared note for note have to start
        from the same anchor - leaving this unconditional made the copied-style
        check fail on float noise while printing two identical-looking rows. */
    if (bpm !== undefined) {
      await page.fill("#tempo", String(bpm));
      await page.dispatchEvent("#tempo", "change");
      await page.evaluate(() => document.activeElement.blur());
    }

    await forgetSounds();
    await page.keyboard.press("Space");
    await page.waitForTimeout(2600);
    await page.keyboard.press("Space");
    await page.waitForFunction(
      () => document.querySelector("#armTake").getAttribute("aria-pressed") === "false",
      null, { timeout: 10000 });

    const sounded = await page.evaluate(() => window.__sounded);
    // The click is a square wave and marks the beats; the piano is sines.
    const beats = sounded.filter((s) => s.type === "square").map((s) => s.when).sort((a, b) => a - b);
    const struck = [...new Set(sounded.filter((s) => s.type === "sine").map((s) => s.when))];

    // Read rather than assumed, so this says nothing about what the tempo is.
    const bpmNow = await page.evaluate(() =>
      Number(document.querySelector("#tempo").value));

    return struck.map((w) => (w - beats[0]) / (60 / bpmNow)).sort((a, b) => a - b);
  };

  /** How long each chord of the roll just taken rang for, in beats.

      Each start paired with the next release, which is what a release is: one
      instrument plays these in order, and the engine trims a hit so it never
      rings past the one after it. */
  const holdsOfLastRoll = async () => {
    const holds = await page.evaluate(() => {
      const starts = [...new Set(window.__sounded.filter((s) => s.type === "sine")
                                                 .map((s) => s.when))].sort((a, b) => a - b);
      const ends = [...new Set(window.__released)].sort((a, b) => a - b);

      return starts.map((start) => ends.find((end) => end > start + 1e-6))
                   .filter((end) => end !== undefined)
                   .map((end, i) => end - starts[i]);
    });

    return holds.map((h) => h / 0.25).sort((a, b) => a - b);   // 240bpm
  };

  const fourToTheBar = await compRhythmOf("four");
  const fourHolds = await holdsOfLastRoll();
  const sparse = await compRhythmOf("basie");

  check(`a style says how much the band plays (four: ${fourToTheBar.length}, `
        + `basie: ${sparse.length})`,
        fourToTheBar.length >= sparse.length * 2 && sparse.length > 0);

  // Four to the bar is on the beat, every beat: nothing between them.
  const offTheBeat = (times) =>
    times.filter((t) => Math.abs(t - Math.round(t)) > 0.1).length;

  check("four to the bar plays on the beat and nowhere else",
        offTheBeat(fourToTheBar) === 0);

  /*  Basie's is the pushed one, and a push in a swung bar falls where the
      *groove* says, not half way - which is what swing means and what the
      engine deliberately does not know about.

      Asked of the page rather than written down here. This used to assert two
      thirds, which was true of a fixed 2:1 and is true of no groove at every
      tempo: the swing groove eases towards even as the tempo climbs, and this
      take runs at 240. A hard-coded fraction here would be a second copy of
      the curve, going stale the first time a groove is retuned by ear. */
  const intoTheBeat = (times) =>
    times.map((t) => t - Math.floor(t)).filter((o) => o > 0.05 && o < 0.95);

  const pushAt = (times) => {
    const off = intoTheBeat(times);
    return off.length === 0 ? null : off.reduce((a, b) => a + b, 0) / off.length;
  };

  const pushFast = pushAt(sparse);

  check(`a swung push falls late in the beat rather than halfway `
        + `(${sparse.map((t) => t.toFixed(2)).join(" ")})`,
        pushFast !== null && pushFast > 0.53 && pushFast < 0.95);

  /*  ...and the same style, same figure, played slower pushes *later*.

      This is the check that the groove is doing anything at all. The fraction
      itself is deliberately not written down here - it is the engine's, a
      groove can be retuned by ear, and a number copied into this file would go
      stale the first time one is. What cannot go stale is the shape: the swing
      groove runs from the triplet at a ballad tempo to nearly even at speed,
      so halving the tempo has to move the push later. A page that had gone
      back to a fixed ratio passes every other check on this page and fails
      this one. */
  const sparseSlow = await compRhythmOf("basie", 120);
  const pushSlow = pushAt(sparseSlow);

  check(`and the same push at half the tempo falls later still `
        + `(${pushFast === null ? "-" : pushFast.toFixed(3)} at 240, `
        + `${pushSlow === null ? "-" : pushSlow.toFixed(3)} at 120)`,
        pushSlow !== null && pushFast !== null && pushSlow > pushFast + 0.02);

  // Put the tempo back where the rest of this section expects it.
  await page.fill("#tempo", "240");
  await page.dispatchEvent("#tempo", "change");
  await page.evaluate(() => document.activeElement.blur());

  /*  A style says how long its chords ring, not only where they fall - the
      difference between a Basie punch and a ballad's sustain, which used to be
      no difference at all because a voicing rang until the next one stopped it
      whatever the style was. Checked as the two ends of the range: the ballad
      has to hold longer than four-to-the-bar's damped chunk, and four to the
      bar has to let go well inside its own beat.
  */
  await compRhythmOf("ballad");
  const balladHolds = await holdsOfLastRoll();

  const middle = (holds) => holds[Math.floor(holds.length / 2)];

  check(`a style says how long its chords ring `
        + `(four ${middle(fourHolds)?.toFixed(2)} beats, ballad ${middle(balladHolds)?.toFixed(2)})`,
        fourHolds.length > 0 && balladHolds.length > 0
        && middle(balladHolds) > middle(fourHolds));

  check(`and four to the bar lets go inside its own beat (${middle(fourHolds)?.toFixed(2)})`,
        middle(fourHolds) < 0.95);

  /*  A style you can look at, and copy without changing it.

      The check that matters before any editing exists, because it proves the
      two halves of the grammar agree through the real path: the engine writes
      a style out as flat text, the page draws it, the page writes it back, and
      the engine reads it. Copy the Charleston, change nothing, play it - and
      the band has to play the Charleston, hit for hit.

      Anything lost in that round trip shows up here as a different figure. A
      test that only asserted the dialog opens would pass with the writer
      dropping every slot on the floor.
  */
  const charleston = await compRhythmOf("charleston");

  await openBand();
  check("the engine offers the style editor", await page.locator("#styleEdit").isVisible());

  await page.locator("#styleEdit").click();
  await page.waitForSelector("#styleDialog[open]", { timeout: 10000 });

  // Opened from the settings panel, which at a phone width would cover it.
  check("writing your own opens from The band, and closes the panel",
        await page.locator("#menuPanel").isHidden());

  const litCells = await page.locator('#styleGrid .style-cell[aria-pressed="true"]').count();
  const rows = await page.locator("#styleGrid .style-row").count();

  check(`the style is drawn as its figure (${litCells} chords over ${rows} rows)`,
        litCells === 3 && rows === 2);

  await page.locator("#styleApply").click();
  await page.waitForFunction(() => !document.querySelector("#styleDialog").open,
                             null, { timeout: 10000 });

  check("and applying it puts it in the menu",
        (await page.locator('#compStyle option[value="yours"]').count()) === 1);

  const copied = await compRhythmOf("yours");

  /*  Within a tick, rather than to the last bit of a double.

      This compared `join(",")` on two arrays of floats, and failed about half
      the time while printing two identical-looking rows - which is the second
      time that exact symptom has been chased here, and the note on
      `compRhythmOf` records the first. Re-anchoring the clock was only half
      of it: the two rolls are measured from their own first click, and the
      subtraction alone is enough to leave the two rows differing somewhere
      past the fifteenth decimal place.

      A tenth of a tick is far tighter than any rhythm this can tell apart -
      the nearest thing a style could put beside a beat is half a beat away,
      which is 120 times this - so nothing the check exists to catch survives
      the tolerance. */
  const sameRhythm = (a, b) =>
    a.length === b.length && a.every((at, i) => Math.abs(at - b[i]) < 0.005);

  check(`a copy of a style plays what the style plays `
        + `(${charleston.map((t) => t.toFixed(2)).join(" ")} vs `
        + `${copied.map((t) => t.toFixed(2)).join(" ")})`,
        copied.length > 0 && sameRhythm(copied, charleston));

  // And the page put the whole style on the wire, not a key the engine would
  // have quietly failed to find and fallen back to four-to-the-bar for.
  await openBand();
  const reference = await page.evaluate(() => document.querySelector("#compStyle").value);
  check(`the copy is its own style, not the name of one (${reference})`, reference === "yours");

  /*  A grid you can click.

      The positive half: put a chord where the style had none and the band
      plays it. Bar 2's downbeat is empty in the Charleston - it starts on one
      and pushes the and of two - so lighting it is a figure the style did not
      have, and the comp has to gain a hit.
  */
  await page.locator("#menuButton").click();
  await openBand();
  await page.locator("#styleEdit").click();
  await page.waitForSelector("#styleDialog[open]", { timeout: 10000 });

  const emptyCell = page.locator('#styleGrid .style-cell[aria-pressed="false"]').first();
  await emptyCell.click();

  check("clicking an empty cell puts a chord there",
        (await page.locator('#styleGrid .style-cell[aria-pressed="true"]').count()) === 4);

  // Its numbers are the ones under the grid, not in the cell - so the grid
  // stays one row per position at a phone width.
  check("and the chord in hand has its own numbers",
        await page.locator("#styleSlot").isVisible()
        && (await page.locator("#styleWeight").inputValue()) === "60");

  await page.locator("#styleApply").click();
  await page.waitForFunction(() => !document.querySelector("#styleDialog").open,
                             null, { timeout: 10000 });

  const widened = await compRhythmOf("yours");

  check(`a chord added to the figure is a chord the band plays `
        + `(${charleston.length} -> ${widened.length})`,
        widened.length > charleston.length);

  /*  And the feel survives the copy - which needs the *right* feel to test.

      A first version of this check copied the ballad and asserted its chords
      landed on thirds. It passed with the bug deliberately put back, because
      swing bends exactly one position - the straight eighth at tick 12 - and a
      triplet bar has no tick 12 in it at all. The check could not fail.

      The feel that can is **sixteenths**, which shares tick 12 with the eighth
      and is the one no style in the catalogue uses. So: take the Charleston,
      count it in sixteenths, and its chords on the and of two and the and of
      four stop being swung eighths and become straight sixteenths - half way
      through the beat rather than wherever this tune's groove would have put
      them. Read as eighths they would be bent out to the groove's fraction,
      which is what the page did for any style it could not find before
      `currentCompStyle()` existed.
  */
  await page.locator("#menuButton").click();
  await openBand();
  await page.selectOption("#compStyle", "charleston");
  await openBand();
  await page.locator("#styleEdit").click();
  await page.waitForSelector("#styleDialog[open]", { timeout: 10000 });

  await page.selectOption("#styleFeel", "sixteenths");

  check("counting a style in sixteenths redraws it in four rows",
        (await page.locator("#styleGrid .style-row").count()) === 4);

  // The Charleston's chords are on ticks 0 and 12, both of which a sixteenth
  // bar has - so changing the feel keeps the figure rather than dropping it.
  check("and its figure survives, because those positions exist in both",
        (await page.locator('#styleGrid .style-cell[aria-pressed="true"]').count()) === 3);

  await page.locator("#styleApply").click();
  await page.waitForFunction(() => !document.querySelector("#styleDialog").open,
                             null, { timeout: 10000 });

  const sixteenths = await compRhythmOf("yours");
  const intoBeat = sixteenths.map((t) => t - Math.floor(t));

  /*  The negative half no longer names two thirds. It used to, because the
      swung eighth was always at tick 16; now where it falls is the groove's
      and the tempo's, and a number copied here would go stale the first time a
      groove is retuned.

      What it asserts instead is the thing "not swung" actually means for this
      style: every chord sits on the sixteenth grid - 0, a quarter, a half,
      three quarters of a beat - rather than having been bent off it. Note that
      0.75 is a *sixteenth* here and not a hard swing, which is why the obvious
      rewrite ("nothing late in the beat") is wrong and failed. */
  const offTheSixteenth = intoBeat.filter((o) =>
    Math.abs(o * 4 - Math.round(o * 4)) > 0.06);

  check(`a style counted in sixteenths is not swung `
        + `(${sixteenths.map((t) => t.toFixed(2)).join(" ")})`,
        intoBeat.some((o) => Math.abs(o - 0.5) < 0.06) && offTheSixteenth.length === 0);

  /*  The band does not play the same two chords all night.

      There used to be exactly one voicing per chord, for ever - the search took
      the strict minimum and the minimum never moved, so a two-bar loop was the
      same two voicings however long you played over it. This rolls several
      choruses of that loop and counts what was actually struck: more shapes
      than there are chords means the band is choosing rather than repeating.
  */
  await page.locator("#menuButton").click();
  await openBand();
  await page.selectOption("#compStyle", "charleston");
  await openBand();
  await page.locator("#compPiano").check();
  await page.locator("#menuButton").click();

  await forgetSounds();
  await page.keyboard.press("Space");
  await page.waitForTimeout(5000);
  await page.keyboard.press("Space");
  await page.waitForFunction(
    () => document.querySelector("#armTake").getAttribute("aria-pressed") === "false",
    null, { timeout: 10000 });

  const voicings = await page.evaluate(() => {
    // Notes struck at the same instant are one chord. The electric piano builds
    // two oscillators per note, which changes none of that.
    const struck = new Map();

    for (const sound of window.__sounded) {
      if (sound.type !== "sine" || sound.when === null) continue;

      const at = sound.when.toFixed(3);

      if (!struck.has(at)) struck.set(at, []);
      struck.get(at).push(Math.round(sound.hz));
    }

    return [...struck.values()].map((hz) => hz.sort((a, b) => a - b).join("-"));
  });

  const distinct = new Set(voicings).size;

  check(`the band voices a chord more than one way (${distinct} shapes over `
        + `${voicings.length} chords of a two-chord loop)`,
        voicings.length > 4 && distinct > 2);

  /*  Stopping a take stops the band, now rather than at the end of the bar.

      On the web a bar of accompaniment is handed to Web Audio all at once, a
      bar ahead, which is what makes it sample-accurate - and it means that by
      the time a take is stopped the rest of the bar already exists as booked
      nodes. Silencing the chord and the bass note that happen to be sounding
      does not touch those, so the band used to play on for the remainder of
      the bar: a couple of seconds of a tune nobody was playing any more.

      Measured as every node's own end against the moment of the stop, because
      what is booked is not what is heard - a node stopped before its start
      time never sounds at all, which is exactly how the rest of the bar is
      taken back. */
  await page.locator("#menuButton").click();
  await openBand();
  await page.locator("#compBass").check();
  await openBand();
  await page.locator("#compDrums").check();
  await page.locator("#menuButton").click();

  await forgetSounds();
  await page.keyboard.press("Space");
  await page.waitForTimeout(1800);
  await page.keyboard.press("Space");

  const tail = await page.evaluate(() => {
    const stoppedAt = window.__audioNow();

    const past = window.__sounded
      .filter((s) => s.when !== null)
      // Still to be heard: it has not been stopped, or it stops after this
      // moment having actually started before then.
      .filter((s) => s.stoppedAt === null || (s.stoppedAt > stoppedAt && s.stoppedAt > s.when))
      .map((s) => (s.stoppedAt === null ? Infinity : s.stoppedAt) - stoppedAt);

    return past.length ? Math.max(...past) : 0;
  });

  check(`stopping a take stops the band with it (${tail.toFixed(2)}s of tail)`,
        isFinite(tail) && tail < 0.4);

  /*  And it played that bar like people rather than like a file.

      Every note of the band used to come out at one of a handful of fixed
      levels - every comped note at exactly the same gain, every bass note at
      another, each drum at a third - which is the single thing that gives a
      backing track away. Velocity now moves stroke to stroke, voice to voice
      inside a chord, and between a hit on the beat and one off it.

      Counted rather than eyeballed, over a stretch where the piano, the bass
      and the kit were all playing and the player was silent: a handful of
      distinct gains means the fixed levels are back. */
  const gains = await page.evaluate(() => [...new Set(window.__gains)].length);

  check(`and plays it unevenly, the way people do (${gains} distinct velocities)`,
        gains > 40);

  await page.waitForFunction(
    () => document.querySelector("#armTake").getAttribute("aria-pressed") === "false",
    null, { timeout: 10000 });

  await page.locator("#menuButton").click();
  await openBand();
  await page.locator("#compBass").uncheck();
  await openBand();
  await page.locator("#compDrums").uncheck();
  await page.locator("#menuButton").click();

  /*  The grand piano is a recording where the electric piano is synthesised, so
      the same comp on the same bar comes out of a different kind of node. That
      is the check: not that it made a sound, but that it made it the new way. */
  await page.locator("#menuButton").click();
  await openBand();
  await page.selectOption("#compSound", { value: "grand" });
  await page.locator("#menuButton").click();
  await goToBar(1);
  await forgetSounds();
  await goToBar(0);
  await page.waitForFunction(() => window.__sounded.some((s) => s.type === "sample"),
                             null, { timeout: 15000 });

  check("a recorded piano is played as a recording, not as the synth",
        (await page.evaluate(() =>
          window.__sounded.filter((s) => s.type === "sample").length)) >= 4);

  await page.locator("#menuButton").click();
  await openBand();
  await page.selectOption("#compSound", { value: "ep" });
  await page.locator("#menuButton").click();

  /*  The bass. A recording rather than a synth, so these read buffer sources -
      and a walking line is one note to the beat, which is what separates it
      from the piano's comping at a glance. */
  await page.locator("#menuButton").click();
  await openBand();
  await page.locator("#compPiano").uncheck();
  await openBand();
  await page.locator("#compBass").check();
  await page.locator("#menuButton").click();

  await forgetSounds();
  await page.keyboard.press("Space");
  await page.waitForTimeout(2600);
  await page.keyboard.press("Space");
  await page.waitForFunction(
    () => document.querySelector("#armTake").getAttribute("aria-pressed") === "false",
    null, { timeout: 10000 });

  const walked = await page.evaluate(() =>
    window.__sounded.filter((s) => s.type === "sample").map((s) => s.when));
  const clicked = await page.evaluate(() =>
    window.__sounded.filter((s) => s.type === "square").map((s) => s.when).sort((a, b) => a - b));

  check(`the bass is a recording, and it walks (${walked.length} notes, ${clicked.length} beats)`,
        walked.length > 0 && Math.abs(walked.length - clicked.length) <= 2);

  // One to the beat means on the beat: nothing between them.
  const bassOffBeats = walked
    .map((w) => (w - clicked[0]) / 0.25)
    .filter((b) => Math.abs(b - Math.round(b)) > 0.1);

  check(`the walking line lands on beats (${bassOffBeats.length} off)`, bassOffBeats.length === 0);

  await page.locator("#menuButton").click();
  await openBand();
  await page.locator("#compBass").uncheck();
  await page.locator("#menuButton").click();

  /*  The drummer. The one member of the band that asks the engine nothing, so
      what is worth checking is not that a call came back but that the kit
      actually keeps time - and keeps it the way a ride pattern does rather
      than the way a metronome does.

      Two signatures, and they are distinct by construction: the cymbals and
      the snare are noise read out of a buffer, so they arrive as samples, and
      the kick is a falling sine, which nothing else on this page is. */
  await page.locator("#menuButton").click();
  await openBand();
  await page.locator("#compDrums").check();
  await page.locator("#menuButton").click();

  await forgetSounds();
  await page.keyboard.press("Space");
  await page.waitForTimeout(2600);
  await page.keyboard.press("Space");
  await page.waitForFunction(
    () => document.querySelector("#armTake").getAttribute("aria-pressed") === "false",
    null, { timeout: 10000 });

  const kit = await page.evaluate(() => ({
    cymbals: window.__sounded.filter((s) => s.type === "sample").map((s) => s.when),
    kicks: window.__sounded.filter((s) => s.type === "sine" && s.hz > 80 && s.hz < 110).length,
    beats: window.__sounded.filter((s) => s.type === "square").map((s) => s.when).sort((a, b) => a - b)
  }));

  check(`the kit plays (${kit.cymbals.length} cymbals, ${kit.kicks} kicks)`,
        kit.cymbals.length > 0 && kit.kicks > 0);

  /*  A ride pattern is not a metronome: it strikes on every beat *and* skips
      off the backbeats, so it has to be denser than the click it plays over.
      A kit that only ever landed on the beat would pass every check above this
      one and still be a metronome with a cymbal on it. */
  const skips = kit.cymbals
    .map((w) => (w - kit.beats[0]) / 0.25)
    .filter((b) => Math.abs(b - Math.round(b)) > 0.1);

  check(`the ride skips off the beat rather than marking it (${skips.length} off)`,
        skips.length > 0);

  await page.locator("#menuButton").click();
  await openBand();
  await page.locator("#compDrums").uncheck();
  await page.locator("#menuButton").click();

  /*  The grid's other consumer, over the same clock. A note played while the
      transport rolls carries where in the bar it fell; the engine reads it and
      the page must not break sending it. Static, there is no position to send
      and the same note reads exactly as it always did - which is the half of
      this that had to stay true. */
  await page.keyboard.press("Space");
  await page.waitForFunction(
    () => document.querySelector("#armTake").getAttribute("aria-pressed") === "true",
    null, { timeout: 10000 });
  await page.waitForTimeout(300);

  await soloKey(62).click();
  await page.waitForTimeout(250);
  const whileRolling = await readout();

  await page.keyboard.press("Space");
  await page.waitForFunction(
    () => document.querySelector("#armTake").getAttribute("aria-pressed") === "false",
    null, { timeout: 10000 });

  check(`a note played on the clock is still read back (${whileRolling})`,
        whileRolling.length > 0 && /D/.test(whileRolling));

  // Put it back the way the rest of the checks expect to find it.
  await page.locator("#menuButton").click();
  await openBand();
  await page.selectOption("#compSound", "ep");
  await openBand();
  await page.locator("#compPiano").uncheck();
  await goToBar(0);

  // Back to static for the checks that follow, which click bars themselves.
  await page.locator("#playStatic").click();
  await openReading();
  /*  One picker, two effects. Choosing a *line* style also chooses the scale
      vocabulary the bar dialog reads against, because a line style carries the
      scale style it draws on - which is the whole reason there is one picker
      here and not two. "blues" draws on the pentatonics. */
  await page.selectOption("#lineStyle", "blues");
  await page.locator("#readingButton").click();
  await bars.first().click();
  await page.waitForSelector("#chordDialog[open]", { timeout: 10000 });

  const narrowed = await page.locator("#scaleRows li").allInnerTexts();
  check(`a line style narrows the scales offered too (${narrowed.length})`,
        narrowed.length > 0 && narrowed.every((row) => /Pentatonic|Blues/.test(row)));

  await page.locator("#dialogClose").click();
  await openReading();
  await page.selectOption("#lineStyle", "modal");
  await page.locator("#readingButton").click();

  await page.locator("#armTake").click();
  await page.waitForSelector("#armTake[aria-pressed='true']", { timeout: 10000 });
  check("arming is visible on the dock itself",
        await page.locator(".dock.armed").count() === 1);

  await soloKey(62).click();
  await soloKey(65).click();
  await page.waitForFunction(
    () => document.querySelector("#soloTakeTally").innerText.includes("%"), null, { timeout: 10000 });
  check(`the take counts as it goes (${await page.locator("#soloTakeTally").innerText()})`, true);

  // The chart carries what the take made of each bar, which is the thing a
  // summary in the dock cannot do: say it where the player is looking.
  await page.waitForFunction(
    () => document.querySelectorAll("#systems .bar .bar-take:not([hidden])").length === 1,
    null, { timeout: 10000 });
  check("the bar being played over is marked on the chart", true);

  const marked = await page.locator("#systems .bar").first().getAttribute("data-take");
  check(`and the mark carries its numbers (${marked})`, /notes:.*chord.*scale.*outside/.test(marked));

  // The score is the strip's one-number summary, and it comes from the engine
  // rather than from arithmetic in the page.
  // The take so far is two chord tones; play a chromatic approach into a third
  // and the bar should count it as landing rather than as outside.
  await soloKey(64).click();
  await soloKey(63).click();
  await soloKey(62).click();
  await page.waitForFunction(
    () => /approach/.test(document.querySelector("#systems .bar").dataset.take || ""),
    null, { timeout: 10000 });
  check(`the chart counts an approach note as its own tier `
        + `(${await page.locator("#systems .bar").first().getAttribute("data-take")})`,
        (await page.locator("#systems .bar .bar-take .ap").count()) === 1);

  const scored = (await page.locator("#systems .bar .bar-score").first().innerText()).trim();
  check(`the bar carries a score (${scored})`, /^\d{1,3}%$/.test(scored));
  check("and a screen reader is told it too",
        (await page.locator("#systems .bar").first().getAttribute("aria-label")).includes(scored));

  /*  And the bar has more to say when you stop to ask it. The strip says how
      the bar went at a glance; clicking the bar you are already on opens the
      same reading with its working out - which tier every note landed in, and
      in chord practice every chord struck there and how it read.

      The tab strip has been hidden since each mode had one panel; a bar the
      take covered gives it something to switch between, which is exactly when
      it comes back. */
  await page.locator("#systems .bar").first().click();
  await page.waitForSelector("#chordDialog[open]", { timeout: 10000 });

  check("a bar the take covered offers what it made of it",
        (await page.locator("#chordTabs").isVisible())
        && !(await page.locator("#tabTake").isHidden()));

  await page.locator("#tabTake").click();

  const takeHead = (await page.locator("#takeHead").innerText()).trim();
  const takeTiers = await page.evaluate(() =>
    [...document.querySelectorAll("#takeRows li")].map((row) => row.innerText.replace(/\s+/g, " ")));

  check(`and reads the bar out tier by tier (${takeHead}: ${takeTiers.length} tiers)`,
        /^\d{1,3}%\s+-\s+\d+ notes?$/.test(takeHead)
        && takeTiers.length > 0
        // Every row is a tier with a count and a share of the bar.
        && takeTiers.every((row) => /\d+\s+-\s+\d+%$/.test(row)));

  // The other mode's panel is not offered here. Reharmonising is not something
  // solo practice prevents, it is a question this mode is not about.
  check("without offering the other mode's question",
        await page.locator("#tabReharm").isHidden());

  await page.locator("#dialogClose").click();

  // A bar nothing was played over has nothing extra to say, so the strip stays
  // away rather than offering an empty panel.
  await page.locator("#systems .bar").nth(7).click();
  await page.locator("#systems .bar").nth(7).click();
  await page.waitForSelector("#chordDialog[open]", { timeout: 10000 });

  check("a bar the take never reached says nothing extra",
        !(await page.locator("#chordTabs").isVisible()));

  await page.locator("#dialogClose").click();
  await page.locator("#systems .bar").first().click();

  // Walking to another bar during a take must not end it. Bar two is not the
  // bar we are on, so this moves rather than opening it.
  await page.locator("#systems .bar").nth(1).click();
  await soloKey(67).click();
  await page.waitForFunction(
    () => document.querySelector("#soloBarTally").innerText.includes("G7"), null, { timeout: 10000 });
  check("moving bar re-targets without ending the take",
        await page.locator("#armTake").getAttribute("aria-pressed") === "true");

  await page.locator("#armTake").click();
  await page.waitForSelector("#soloSummary:not([hidden])", { timeout: 10000 });

  // Two bars played over, two bars marked - and the marks outlive the take,
  // because that is when they are worth reading.
  check("every bar played over keeps its mark",
        (await page.locator("#systems .bar .bar-take:not([hidden])").count()) === 2);

  const takeSummary = (await page.locator("#soloSummaryHead").innerText()).trim();
  check(`the take is summarised (${takeSummary})`, takeSummary.includes("over 2 bars"));

  /*  The second number, and the three silences around it.

      Static there was no clock, so nothing knows where a note fell and the
      placement says so rather than drawing a nought - which is the whole of
      what `fit` being null rather than zero is for. This is also the negative
      control on the check below: an assertion that a number appears is
      satisfied by a page that always draws one. */
  const placedStatic = (await page.locator("#soloPlacementHead").innerText()).trim();

  check(`a take with no clock behind it places nothing, and says why `
        + `(${placedStatic.split(".")[0]})`,
        placedStatic.includes("Nothing was counting") && !/\d+%/.test(placedStatic));

  /** Opens a bar's dialog, whichever bar the page was on.

      Clicking a bar you are not on *moves* you to it and clicking the one you
      are on opens it, so neither one click nor two is right on its own: two
      clicks on an already-selected bar aim the second at the open dialog,
      which intercepts it and hangs. So: click, and click again only if
      nothing opened.
  */
  const openBar = async (nth) => {
    const bar = page.locator("#systems .bar").nth(nth);

    await bar.click();

    if (!(await page.locator("#chordDialog[open]").count()))
      await bar.click();

    await page.waitForSelector("#chordDialog[open]", { timeout: 10000 });
    await page.locator("#tabTake").click();
  };

  // And the bar dialog says nothing about accented beats either, for the same
  // reason: nothing landed on one that anything could see.
  await openBar(0);

  check("nor does the bar it was played over",
        !(await page.locator("#takeRows").innerText()).includes("accented"));

  await page.locator("#dialogClose").click();

  /*  In time the same take gets read a second way. It is read against the
      line style off the picker - a standard the player chose, which is the
      one thing `docs/SOLO_PRACTICE.md` said would reopen this - and it sits
      beside the tiers rather than being folded into them. */
  const tempoWas = await page.inputValue("#tempo");

  /*  Slow, and each note struck the instant a bar turns over.

      Not decoration: this is the only way the check below has anything to
      look at. A note wants to land on an accented beat for the bar to have
      something to say about where the line sat, and clicking keys freehand
      lands them wherever the clock happened to be - which is a fine thing to
      read a placement out of and a useless thing to assert about. At 60 the
      beat is a second wide, so a click chasing the downbeat is comfortably
      inside the tick that reads as one.

      Set after the clock is on rather than before: most of the transport strip
      is what a player reaches for *while* playing, so it is not on show until
      there is something to play to. The row it sits in is reserved either way,
      which is the thing that must not move. */
  await page.locator("#playLive").click();

  await page.fill("#tempo", "60");
  await page.dispatchEvent("#tempo", "change");
  await page.evaluate(() => document.activeElement.blur());

  await page.locator("#armTake").click();
  await page.waitForSelector("#armTake[aria-pressed='true']", { timeout: 10000 });

  const barRollingNow = () => page.evaluate(() =>
    (document.querySelector("#systems .bar.rolling") || {}).dataset?.index ?? null);

  for (const note of [62, 65, 69, 67])
  {
    const was = await barRollingNow();

    await page.waitForFunction((before) => {
      const bar = document.querySelector("#systems .bar.rolling");
      return bar !== null && bar.dataset.index !== before;
    }, was, { timeout: 20000 });

    await soloKey(note).click();
  }

  await page.locator("#armTake").click();
  await page.waitForSelector("#soloSummary:not([hidden])", { timeout: 10000 });

  const placed = (await page.locator("#soloPlacementHead").innerText()).trim();

  check(`in time, the take is placed against the style you chose (${placed})`,
        /^\d{1,3}%\s+Modal/.test(placed)
        && placed.includes("grid") && placed.includes("phrasing")
        && placed.includes("register"));

  // Two numbers, two questions, and neither is the other. The tiers are read
  // against the chord the chart wrote; this is read against the line style.
  const tierHead = (await page.locator("#soloSummaryHead").innerText()).trim();

  check("and the tiers are still read against the chart, not against the style",
        /% chord tones/.test(tierHead) && !/grid/.test(tierHead));

  /*  The clock goes off before the bar is opened, and that is not tidiness:
      the rolling bar brings itself into view every bar, so a click aimed at
      one is aimed at something that keeps moving. The marks outlive the take,
      which is when they are worth reading anyway. */
  await page.locator("#playStatic").click();
  await page.waitForFunction(
    () => document.querySelectorAll("#systems .bar.rolling").length === 0,
    null, { timeout: 10000 });

  /*  The bar now has something to say about where the line sat in it. Words -
      this moves no number on that panel.

      Which bar that is depends on where the clock had got to, so it is the
      first one carrying a take mark rather than a bar named in advance. */
  const placedBar = await page.evaluate(() =>
    [...document.querySelectorAll("#systems .bar")]
      .findIndex((bar) => bar.querySelector(".bar-take:not([hidden])") !== null));

  check("a bar was played over in time", placedBar >= 0);

  await openBar(placedBar);

  const beatRow = (await page.locator("#takeRows").innerText());

  check("and a bar says what the line put where it leans",
        /accented beats/.test(beatRow) && /\d+ of \d+/.test(beatRow));

  // Said, never scored: the bar's own number is the tiers', and nothing about
  // where the notes fell is allowed to have moved it.
  check("without that moving the bar's own number",
        /^\d{1,3}%\s+-\s+\d+ notes?$/.test((await page.locator("#takeHead").innerText()).trim()));

  await page.locator("#dialogClose").click();

  /*  Put back, and put back in time, because that is the only place the
      control is on show. The tempo is one of the settings the page
      remembers, so leaving it at 60 would leak out of this block and into
      every check after it. */
  await page.locator("#playLive").click();
  await page.fill("#tempo", tempoWas);
  await page.dispatchEvent("#tempo", "change");
  await page.evaluate(() => document.activeElement.blur());
  await page.locator("#playStatic").click();

  await page.locator("#modeChords").click();
  check("switching back restores chord practice", await page.locator("#feedback").isVisible());
  check("and chord practice has no band to comp for it", await bandOffered() === false);
  check("and the chart stops carrying the take's marks",
        (await page.locator("#systems .bar .bar-take:not([hidden])").count()) === 0);

  //  --- comping practice: chord practice with a clock -----------------------
  //
  //  Not a third mode. The question is chord practice's own - does this voicing
  //  say what the bar says - and the clock adds the half that needs one: did it
  //  land where the style puts it.

  /*  The pedal is shown where there is something for it to hold: a MIDI
      keyboard's key releases, which is the whole reason it exists, and the
      auto-release in solo practice and comping. A keyboard is connected by
      now, so static chord practice is exactly where it earns its place. */
  check("the sustain pedal is there for a connected keyboard",
        await page.locator("#sustainPedal").isVisible());

  await page.locator("#playLive").click();

  check("and stays in time, where notes are let go of for you",
        await page.locator("#sustainPedal").isVisible());

  check("in time, chord practice gets a clock and a take",
        (await page.locator("#armTake").isVisible()) && (await page.locator("#metreRow").isVisible()));
  check("and a band to comp against", await bandOffered() === true);
  check("and the same button asks the question this setting is about",
        (await page.locator("#showVoicing").innerText()).trim().toLowerCase() === "show me a comp");

  // Held notes are static's idea. In time "Play chord" and "Name it" have
  // nothing to work on, because a comp is struck rather than held.
  check("the controls that need held notes stand down",
        !(await page.locator("#playChord").isVisible())
          && !(await page.locator("#nameChord").isVisible()));

  const compKey = (note) => page.locator(`#keyboard .key[data-note="${note}"]`);
  const strike = async (notes) => {
    for (const note of notes) await compKey(note).click();
    await page.waitForTimeout(150);
  };

  await strike([53, 57, 60, 65]);

  check("the keys stop latching - a comp is struck, not held",
        (await page.locator('#keyboard .key[aria-pressed="true"]').count()) === 0);

  // Nothing is counting yet, and the page says exactly that rather than
  // inventing a downbeat - the same honesty a solo take played statically has.
  check("with no clock running a comp is read for its notes and not its placing",
        await page.locator("#compPlace").getAttribute("data-placement") === "unplaced");

  await page.locator("#armTake").click();

  check("arming starts the clock as well, in one gesture",
        await page.locator("#armTake").getAttribute("aria-pressed") === "true");

  /*  A chord struck during the count-in is honestly unplaced - the count-in is
      not bar one, and `positionNow` says so rather than inventing a downbeat.
      So this keeps comping until one lands on the chart, rather than striking
      once and hoping the count-in is over: the retry is the check, not a
      workaround for one. */
  let placement = "unplaced";

  for (let attempt = 0; attempt < 12 && placement === "unplaced"; ++attempt) {
    await strike([53, 57, 60, 65]);
    await page.waitForTimeout(250);
    placement = await page.locator("#compPlace").getAttribute("data-placement");
  }

  check(`a comped chord is placed against the style (${placement})`,
        ["figure", "idiomatic", "offStyle"].includes(placement));
  check("and said in a line that names where it fell",
        (await page.locator("#verdict").innerText()).trim().length > 0);

  /*  A take is read back over the bars it played *through*, so this has to let
      one finish. That is not the test being careful, it is the rule: a bar
      stopped in the middle was not played to the end, and counting it would
      mark every four-to-the-bar take sparse in its last bar. */
  const rollingBar = await page.evaluate(() => {
    const bar = document.querySelector("#systems .bar.rolling");
    return bar ? bar.dataset.index : null;
  });

  await page.waitForFunction(
    (was) => {
      const bar = document.querySelector("#systems .bar.rolling");
      return bar !== null && bar.dataset.index !== was;
    },
    rollingBar, { timeout: 15000 });

  await strike([53, 57, 60, 65]);

  await page.locator("#armTake").click();
  await page.waitForSelector("#compSummary:not([hidden])", { timeout: 10000 });

  const compHead = (await page.locator("#compSummaryHead").innerText()).trim();
  check(`the take is read back as placement, register and density (${compHead})`,
        /Placement \d+%, register \d+%, density \d+%/.test(compHead));

  /*  ...and onto the bars it was played over, the way a solo take's numbers
      are. The dock says which bar got away; the chart says it where a player's
      eyes already are. A count rather than a percentage, because the engine
      scores a take's placement and not a bar's - see `compBarMark`. */
  const compMarks = await page.evaluate(() =>
    [...document.querySelectorAll("#systems .bar")]
      .filter((bar) => !bar.querySelector(".bar-take").hidden)
      .map((bar) => ({
        tiers: [...bar.querySelectorAll(".bar-take i")].map((tier) => tier.className),
        number: bar.querySelector(".bar-score").textContent,
        words: bar.dataset.take || ""
      })));

  check(`a comping take marks the bars it covered (${compMarks.length} bars)`,
        compMarks.length > 0
        && compMarks.every((m) => m.tiers.length > 0
                                  && /^\d+$/.test(m.number)
                                  && /chords?: .* the figure/.test(m.words)));

  // Only comping's own tiers, never the solo strip's. The two modes share one
  // drawing path, and the way that goes wrong is one mode's colours meaning
  // the other mode's thing.
  check("and in comping's own tiers, not a solo strip's",
        compMarks.every((m) => m.tiers.every((t) => ["is", "un", "out"].includes(t))));

  await page.locator("#playStatic").click();

  await strike([53, 57, 60, 65]);
  check("and static chord practice is exactly as it was",
        (await page.locator('#keyboard .key[aria-pressed="true"]').count()) === 4
          && !(await page.locator("#compPlace").isVisible())
          && await bandOffered() === false);

  // The colophon names the build, which is how anyone looking at the site can
  // tell whether it is serving what was pushed. "development" is the right
  // answer for a copy that was not deployed, so this only asks that it says
  // something - the workflow itself checks the stamp was replaced.
  // In the panel's About section now, so the panel has to be opened to read
  // it: `innerText` of something `display: none` is the empty string, which
  // would have passed a check for "it says something" by saying nothing.
  await page.locator("#menuButton").click();
  const build = (await page.locator("#colophonBuild").innerText()).trim();
  await page.locator("#menuButton").click();
  check(`the page names its build (${build})`, build.startsWith("Build:"));

  // The page checks at boot that the engine beside it exports every call it
  // makes, and says so loudly when it does not. What is worth asserting here
  // is the quiet half: this pair was built together, so the banner must stay
  // down and the chip must read ready. A false positive on a good engine
  // would be worse than the silence the banner was written to replace, and
  // it is exactly what a wrong guess about how Emscripten exposes its
  // exports would look like.
  check("a page and engine built together say nothing about each other",
        !(await page.locator("#staleEngine").isVisible())
          && (await page.locator("#engineStatus").getAttribute("data-state")) === "ready");

  // Offline: the worker has to be registered and awake, or the page is no
  // more use on a train than it was before.
  const worker = await page.evaluate(async () => {
    const registration = await navigator.serviceWorker.getRegistration();
    return registration ? String(registration.active && registration.active.state) : "none";
  });
  check(`the offline worker is running (${worker})`, worker === "activated");

  // And it has to actually serve the page with the network gone. A worker that
  // registers but caches nothing is the failure this catches - and it is a real
  // one: a worker only starts intercepting after the page has loaded, so unless
  // it goes and fetches the essentials itself on install, a first visit leaves
  // the cache empty and offline only appears to work because the browser's own
  // HTTP cache answers the reload.
  const offline = await browser.newContext();
  const revisit = await offline.newPage();
  await revisit.goto(`${origin}/index.html`, { waitUntil: "load" });
  await revisit.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });

  // Polled from here rather than with waitForFunction: that takes the predicate's
  // return value as-is, and an async predicate returns a promise, which is an
  // object, which is truthy - so it would pass on the first tick every time.
  const cached = async () => revisit.evaluate(async () => {
    const names = await caches.keys();

    if (names.length === 0) return [];

    const cache = await caches.open(names[0]);
    return (await cache.keys()).map((request) => new URL(request.url).pathname);
  });

  let inCache = [];

  for (let tick = 0; tick < 80 && inCache.length < 3; tick++) {
    inCache = await cached();
    if (inCache.length < 3) await revisit.waitForTimeout(250);
  }

  check(`the worker stocks its cache on the first visit (${inCache.length} files)`,
        inCache.length >= 3);

  /*  pdf.js is not among them, and that is the decision rather than an
      oversight. It is 1.4MB for a feature most visits never touch, so it is
      deliberately left out of the worker's `ESSENTIALS` and picked up by the
      fetch handler the first time somebody actually opens a PDF - which is the
      visit that proves they want it. Both halves are asserted here, because
      only the second one makes the first one safe: leaving it out would be a
      bug rather than a decision if it never got cached at all. */
  const holdsLibrary = (files) => files.some((path) => path.endsWith("/pdf.min.js"));

  check("and leaves the PDF library out of them", !holdsLibrary(inCache));

  // A fresh context is a first visit, so the cheat sheet is in front of the
  // page and a modal dialog swallows every click behind it.
  if (await revisit.locator("#helpDialog[open]").count())
    await revisit.locator("#helpClose").click();

  await revisit.locator("#chartButton").click();
  await revisit.locator("#ioButton").click();
  await revisit.waitForSelector("#ioDialog[open]", { timeout: 10000 });
  await revisit.locator("#chartFile").setInputFiles(
    { name: "chart.pdf", mimeType: "application/pdf", buffer: chartPdf() });
  await revisit.waitForFunction(
    () => document.querySelectorAll("#systems .bar").length === 8, null, { timeout: 30000 });

  for (let tick = 0; tick < 80 && !holdsLibrary(inCache); tick++) {
    inCache = await cached();
    if (!holdsLibrary(inCache)) await revisit.waitForTimeout(250);
  }

  check(`until a PDF is opened, and then keeps it (${inCache.length} files)`,
        holdsLibrary(inCache));

  await revisit.locator("#ioClose").click();

  await offline.setOffline(true);
  await revisit.reload({ waitUntil: "load" });
  await revisit.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
  check("the page still starts with the network gone", true);
  await offline.close();

  /*  The frame. The page is three zones - head, chart, dock - and only the
      middle one scrolls. Read on its own page so the careful ordering of the
      sections above is left alone.

      What this is really protecting is the thing the layout was changed for:
      the dock used to be `position: sticky`, so it *overlaid* the chart rather
      than sitting under it, and a bar scrolled beneath it was drawn and
      unreadable. A chart with all twelve bars "on screen" showed four. */
  {
    const framed = await browser.newPage({ viewport: { width: 1100, height: 700 } });
    await framed.goto(`${origin}/index.html`, { waitUntil: "load" });
    await framed.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await framed.locator("#helpDialog[open]").count()) await framed.locator("#helpClose").click();

    const zone = await framed.evaluate(() => {
      const z = document.querySelector(".chart-zone");
      return { pageScrolls: document.documentElement.scrollHeight > window.innerHeight + 0.5,
               chartScrolls: z.scrollHeight > z.clientHeight };
    });

    check(`the page does not scroll, the chart does `
          + `(page ${zone.pageScrolls}, chart ${zone.chartScrolls})`,
          zone.pageScrolls === false && zone.chartScrolls === true);

    // Scrolled to the very end, the last bar is still above the dock rather
    // than behind it.
    const clear = await framed.evaluate(() => {
      const z = document.querySelector(".chart-zone");
      z.scrollTop = z.scrollHeight;
      const floor = document.querySelector(".dock").getBoundingClientRect().top;
      const bars = [...document.querySelectorAll("#systems .bar[data-index]")];
      const last = bars[bars.length - 1].getBoundingClientRect();
      return { covered: last.bottom > floor + 0.5, bars: bars.length };
    });

    check(`and the dock never covers a bar (${clear.bars} bars)`, clear.covered === false);

    /*  And the rolling bar brings itself into view. Nothing on this page
        scrolled anything at all before the frame, so on a tune longer than the
        chart zone the mark simply rolled off the bottom and stayed there - at
        the one moment a player cannot reach for the scrollbar. */
    await framed.evaluate(() => document.querySelector(".chart-zone").scrollTop = 0);
    await framed.locator("#playLive").click();
    await framed.locator("#transportButton").click();
    await framed.selectOption("#loopFrom", { index: 0 });
    await framed.selectOption("#loopTo", { index: 11 });   // the whole twelve bars
    await framed.locator("#transportButton").click();
    await framed.fill("#tempo", "300");
    await framed.dispatchEvent("#tempo", "change");
    await framed.locator("#armTake").click();

    // Watched all the way to the last system rather than sampled once: a mark
    // that is in view at the top of the form and gone by the end of it is
    // exactly the failure this replaces.
    let strayed = null;
    let reached = 0;

    for (let tick = 0; tick < 80 && reached < 8; tick += 1) {
      const at = await framed.evaluate(() => {
        const rolling = document.querySelector("#systems .bar.rolling");
        if (!rolling) return null;
        const zone = document.querySelector(".chart-zone").getBoundingClientRect();
        const line = rolling.closest(".system").getBoundingClientRect();
        return { index: Number(rolling.dataset.index),
                 inView: line.top >= zone.top - 1 && line.bottom <= zone.bottom + 1 };
      });

      if (at !== null) {
        reached = Math.max(reached, at.index);
        if (!at.inView && strayed === null) strayed = at.index;
      }

      await framed.waitForTimeout(200);
    }

    check(`the rolling bar keeps itself in view (reached bar ${reached + 1}`
          + `${strayed === null ? "" : `, lost it at bar ${strayed + 1}`})`,
          reached >= 8 && strayed === null);

    await framed.locator("#armTake").click();
    await framed.close();
  }

  /*  The chart fills the zone it is given.

      A twelve-bar tune is shorter than the zone on any roomy window, and the
      difference used to bank at the bottom as dead cream - 156px of it at
      1440x900, which reads as the page having run out rather than as the page
      being laid out. It is given away in two goes: the gaps between systems
      grow first, up to a cap, and what is left over becomes symmetric padding.

      Both sizes, because the interesting half is the one where nothing should
      happen. A chart taller than its zone has nothing to give away, and if the
      spacing moved there it would be stretching a chart that is already being
      scrolled. */
  for (const [width, height, room] of [[1440, 900, "room to spare"],
                                       [1100, 700, "more chart than room"]]) {
    const filled = await browser.newPage({ viewport: { width, height } });

    await filled.goto(`${origin}/index.html`, { waitUntil: "load" });
    await filled.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    await filled.evaluate(() => document.fonts.ready.then(() => true));
    if (await filled.locator("#helpDialog[open]").count()) await filled.locator("#helpClose").click();

    const laid = await filled.evaluate(() => {
      const zone = document.querySelector(".chart-zone");
      const edge = zone.getBoundingClientRect();
      const sheet = document.querySelector(".sheet").getBoundingClientRect();
      const systems = [...document.querySelectorAll(".system")];

      return {
        gap: systems.length > 1
               ? Math.round(systems[1].getBoundingClientRect().top
                            - systems[0].getBoundingClientRect().bottom)
               : null,
        // The section keeps a little air under the sheet by design. Anything
        // beyond that is the void this exists to close.
        under: Math.round(edge.bottom - sheet.bottom),
        air: Math.round(parseFloat(getComputedStyle(
               document.querySelector(".sheet-section")).paddingBottom)),
        scrolls: zone.scrollHeight > zone.clientHeight + 0.5
      };
    });

    if (room === "room to spare")
      check(`the chart fills the zone when there is ${room} `
            + `(gaps ${laid.gap}px, ${laid.under}px under the sheet)`,
            laid.gap > 4 && laid.under <= laid.air + 1 && laid.scrolls === false);
    else
      check(`and is spaced exactly as it was when there is ${room} (gaps ${laid.gap}px)`,
            laid.gap === 4 && laid.scrolls === true);

    /*  And a tune of one system, which is the case the gaps cannot help with:
        there are none. All of the slack has to go into the margins or it is
        not centred at all. Typed rather than reloaded, because editing the
        chart re-lays it out and that is the path worth exercising. */
    if (room === "room to spare") {
      await filled.locator("#chartButton").click();
      await filled.locator("#editToggle").click();
      await filled.fill("#progression", "| C7 | F7 |");
      await filled.dispatchEvent("#progression", "input");
      await filled.waitForFunction(
        () => document.querySelectorAll(".system").length === 1, null, { timeout: 10000 });

      await filled.locator("#chartButton").click();
      await filled.locator("#editToggle").click();

      const alone = await filled.evaluate(() => {
        const edge = document.querySelector(".chart-zone").getBoundingClientRect();
        const sheet = document.querySelector(".sheet").getBoundingClientRect();
        const only = document.querySelector(".system").getBoundingClientRect();

        return { above: Math.round(only.top - sheet.top),
                 below: Math.round(sheet.bottom - only.bottom),
                 under: Math.round(edge.bottom - sheet.bottom),
                 air: Math.round(parseFloat(getComputedStyle(
                        document.querySelector(".sheet-section")).paddingBottom)) };
      });

      /*  Even margins are not enough on their own to say this worked - the
          sheet's own padding is symmetric to begin with, so a chart that had
          been left alone entirely would also sit evenly inside a short page
          with the void underneath it. What says it worked is the page reaching
          the bottom of the zone *and* the music sitting in the middle of it. */
      check(`a chart of one system is centred instead `
            + `(${alone.above}px over, ${alone.below}px under, ${alone.under}px to the dock)`,
            alone.under <= alone.air + 1 && Math.abs(alone.above - alone.below) <= 2);
    }

    await filled.close();
  }

  /*  What survives a reload, and what must not.

      A settings layer is the one kind of feature that cannot be checked by
      looking at the page once: every assertion here is about the *second*
      visit. Its own context, because that is what owns the store - the rest of
      the suite would otherwise be practising against whatever this left
      behind.

      The negative half matters as much as the positive. Reloading is meant to
      find the stand where you left it, not to resume a session, so the chart
      and the take have to come back as they came the first time. A settings
      layer that quietly restored a reharmonised chart would look like this one
      working. */
  {
    const kept = await browser.newContext();
    const before = await kept.newPage();

    await before.goto(`${origin}/index.html`, { waitUntil: "load" });
    await before.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await before.locator("#helpDialog[open]").count()) await before.locator("#helpClose").click();

    await before.locator("#playLive").click();
    await before.fill("#tempo", "184");
    await before.dispatchEvent("#tempo", "change");
    await before.selectOption("#timeSig", "3/4");

    await before.locator("#transportButton").click();
    await before.selectOption("#loopFrom", { index: 2 });
    await before.selectOption("#loopTo", { index: 5 });
    await before.locator("#transportButton").click();

    await before.locator("#menuButton").click();
    await before.selectOption("#soundBank", "grand");
    await before.locator("#typeToPlay").check();
    await openBand(before);
    await before.locator("#compBass").check();
    await openBand(before);
    await before.locator("#compDrums").check();
    await openBand(before);
    await before.selectOption("#bassSound", { index: 1 });
    await openBand(before);
    const styleWanted = await before.locator("#compStyle option").nth(1).getAttribute("value");
    await openBand(before);
    await before.selectOption("#compStyle", styleWanted);
    await before.locator("#menuButton").click();

    await before.locator("#guideButton").click();

    // The reharmonisation vocabulary lives in the bar dialog, so it is set the
    // way a player sets it: open a bar and choose.
    await before.locator("#systems .bar").nth(1).click();
    await before.locator("#systems .bar").nth(1).click();
    await before.waitForSelector("#chordDialog[open]", { timeout: 10000 });
    await before.selectOption("#reharmStyle", "bebop");
    await before.locator("#dialogClose").click();

    // Something to prove is *not* remembered: a chart that is not the one the
    // page ships with.
    await before.locator("#chartButton").click();
    await before.locator("#editToggle").click();
    await before.fill("#progression", "| Eb7 | Ab7 |");
    await before.dispatchEvent("#progression", "input");
    await before.waitForFunction(
      () => document.querySelectorAll("#systems .chord").length === 2, null, { timeout: 10000 });

    await before.reload({ waitUntil: "load" });
    await before.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await before.locator("#helpDialog[open]").count()) await before.locator("#helpClose").click();

    const back = await before.evaluate(() => ({
      tempo: document.querySelector("#tempo").value,
      metre: document.querySelector("#timeSig").value,
      inTime: document.querySelector("#playLive").getAttribute("aria-checked"),
      bank: document.querySelector("#soundBank").value,
      bass: document.querySelector("#compBass").checked,
      drums: document.querySelector("#compDrums").checked,
      piano: document.querySelector("#compPiano").checked,
      bassSound: document.querySelector("#bassSound").value,
      style: document.querySelector("#compStyle").value,
      guide: document.querySelector("#guideButton").getAttribute("aria-pressed"),
      from: document.querySelector("#loopFrom").value,
      to: document.querySelector("#loopTo").value,
      bars: document.querySelectorAll("#systems .bar[data-index]").length,
      armed: document.querySelector("#armTake").getAttribute("aria-pressed"),
      reharmStyle: document.querySelector("#reharmStyle").value,
      typeToPlay: document.querySelector("#typeToPlay").checked
    }));

    check(`the practice settings come back (${back.tempo}bpm, ${back.metre}, `
          + `${back.bank}, bars ${Number(back.from) + 1}-${Number(back.to) + 1})`,
          back.tempo === "184" && back.metre === "3/4" && back.inTime === "true"
          && back.bank === "grand" && back.from === "2" && back.to === "5");

    check(`and so does the band (${back.style}, bass ${back.bassSound})`,
          back.bass === true && back.drums === true && back.style === styleWanted
          && back.bassSound !== "upright" && back.guide === "true");

    /*  Which keyboard you are playing on is as much how the room is set up as
        which sound is in it - and it is read back here rather than in its own
        block because "what survives a reload" is one list, not one per
        setting. */
    check("and which keyboard you are playing on", back.typeToPlay === true);

    /*  Which vocabulary you are reharmonising in is a practice setting, the
        same way the scale style is - practising bebop over a tune and
        practising the modes over it are two different exercises. */
    check(`and the reharmonisation vocabulary (${back.reharmStyle})`,
          back.reharmStyle === "bebop");

    /*  A key the engine no longer offers falls back to the catalogue's first
        row, which is All. The safe direction for a filter is showing too much:
        falling back to nothing would look exactly like a bar with no ideas,
        and the player would have no way to tell which had happened. */
    await before.evaluate(() => window.localStorage.setItem("jazzReharmStyle", "brazilian"));
    await before.reload({ waitUntil: "load" });
    await before.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await before.locator("#helpDialog[open]").count()) await before.locator("#helpClose").click();

    const fellBack = await before.evaluate(() => document.querySelector("#reharmStyle").value);

    check(`a vocabulary the engine dropped falls back to all of them (${fellBack})`,
          fellBack === "all");

    // Two things it must not bring back. The chart is the tune on the stand,
    // not a setting; a take is work, and a page that opened mid-take would be
    // counting someone in who had not asked to play.
    check(`but not the chart you were editing (${back.bars} bars)`, back.bars === 12);
    check("and not a take", back.armed === "false");

    /*  A loop is bar numbers, so a range recalled onto a shorter chart is two
        numbers rather than a loop. `fillLoopRange()` is what already knows
        that, which is why the recall goes back through it rather than writing
        the pickers directly.

        Arrived at through a link, because that is the only way a *different*
        chart is on screen at the moment the settings are read: the chart is
        deliberately not remembered, so reloading always brings the twelve bars
        back and bars 3-6 would still fit. A four-bar tune in the address is
        the real case, and the one that would otherwise go unnoticed. */
    await before.locator("#chartButton").click();
    await before.locator("#editToggle").click();
    await before.fill("#progression", "| C7 | F7 |");
    await before.dispatchEvent("#progression", "input");
    await before.waitForFunction(
      () => document.querySelectorAll("#systems .chord").length === 2, null, { timeout: 10000 });

    await before.locator("#chartButton").click();
    await before.locator("#ioButton").click();
    await before.waitForSelector("#ioDialog[open]", { timeout: 10000 });
    await before.waitForFunction(
      () => document.querySelector("#shareLink").value.length > 0, null, { timeout: 15000 });

    const twoBars = await before.locator("#shareLink").inputValue();

    await before.goto(twoBars, { waitUntil: "load" });
    await before.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await before.locator("#helpDialog[open]").count()) await before.locator("#helpClose").click();

    await before.locator("#transportButton").click();

    const narrowed = await before.evaluate(() => ({
      from: document.querySelector("#loopFrom").value,
      to: document.querySelector("#loopTo").value,
      options: document.querySelectorAll("#loopTo option").length
    }));

    check(`a loop that no longer fits widens to the whole tune `
          + `(bars ${Number(narrowed.from) + 1}-${Number(narrowed.to) + 1} of ${narrowed.options})`,
          narrowed.options < 12 && narrowed.from === "0"
          && narrowed.to === String(narrowed.options - 1));

    await before.locator("#transportButton").click();
    await kept.close();

    /*  And a browser that refuses the store at all. Some private windows throw
        on every access rather than handing back an empty one, so every read
        and write is wrapped - and since they all now go through one pair of
        accessors, a missing `try` would be silent everywhere at once rather
        than in the one place it was forgotten. Remembering is the feature that
        is allowed to fail here; booting is not. */
    const shy = await browser.newContext();
    const denied = await shy.newPage();
    const thrown = [];

    denied.on("pageerror", (error) => thrown.push(String(error).split("\n")[0]));

    await denied.addInitScript(() => {
      const refuse = () => { throw new DOMException("denied", "SecurityError"); };
      Object.defineProperty(window, "localStorage", { configurable: true, get: refuse });
    });

    await denied.goto(`${origin}/index.html`, { waitUntil: "load" });
    await denied.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await denied.locator("#helpDialog[open]").count()) await denied.locator("#helpClose").click();

    await denied.locator("#playLive").click();
    await denied.fill("#tempo", "150");
    await denied.dispatchEvent("#tempo", "change");

    check(`a browser that refuses to remember still works (${thrown[0] || "no errors"})`,
          thrown.length === 0
          && (await denied.locator("#systems .bar[data-index]").count()) === 12
          && (await denied.locator("#tempo").inputValue()) === "150");

    await shy.close();

    /*  The style the player wrote, across a reload - and thrown away rather
        than guessed at when it no longer means what it said.

        Its own context again, because the store is what owns this. Written
        through the page rather than by reaching into `localStorage`, so what
        is asserted is the thing the editor actually saves.
    */
    const styleStore = await browser.newContext();
    const wrote = await styleStore.newPage();

    await wrote.goto(`${origin}/index.html`, { waitUntil: "load" });
    await wrote.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await wrote.locator("#helpDialog[open]").count()) await wrote.locator("#helpClose").click();

    await wrote.locator("#modeSolo").click();
    if (await wrote.locator("#helpDialog[open]").count()) await wrote.locator("#helpClose").click();

    await wrote.locator("#menuButton").click();
    await openBand(wrote);
    await wrote.selectOption("#compStyle", "ballad");
    await openBand(wrote);
    await wrote.locator("#styleEdit").click();
    await wrote.waitForSelector("#styleDialog[open]", { timeout: 10000 });
    await wrote.locator("#styleApply").click();

    const written = await wrote.evaluate(() => window.localStorage.getItem("jazzCompCustom"));

    await wrote.reload({ waitUntil: "load" });
    await wrote.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await wrote.locator("#helpDialog[open]").count()) await wrote.locator("#helpClose").click();

    check("a style you wrote is still there after a reload",
          (await wrote.locator('#compStyle option[value="yours"]').count()) === 1
          && (await wrote.evaluate(() => document.querySelector("#compStyle").value)) === "yours");

    // And it is the same style, not an empty one wearing the name. The ballad
    // is counted in triplets, so its grid comes back three rows deep.
    //
    // Back to solo first: which mode you were in is deliberately not
    // remembered, and The band is only shown where there is a band to hear.
    await wrote.locator("#modeSolo").click();
    if (await wrote.locator("#helpDialog[open]").count()) await wrote.locator("#helpClose").click();

    await wrote.locator("#menuButton").click();
    await openBand(wrote);
    await wrote.locator("#styleEdit").click();
    await wrote.waitForSelector("#styleDialog[open]", { timeout: 10000 });

    check(`and it is the style it was, figure and feel `
          + `(${await wrote.locator('#styleGrid .style-cell[aria-pressed="true"]').count()} chords, `
          + `${await wrote.locator("#styleGrid .style-row").count()} rows)`,
          (await wrote.locator('#styleGrid .style-cell[aria-pressed="true"]').count()) === 4
          && (await wrote.locator("#styleGrid .style-row").count()) === 3);

    await wrote.locator("#styleClose").click();

    /*  Now poison it. A store the page does not own can hold anything,
        including the last version of this page's idea of what a style is -
        and the answer to that is to drop it, not to guess. What must not
        happen is a half-applied style: the shipped catalogue has to be exactly
        what it was, with no "Yours" in the menu at all.
    */
    const damaged = (change) => {
      const it = JSON.parse(written);
      change(it);
      return JSON.stringify(it);
    };

    for (const [what, poison] of [
           ["a tick off the grid", damaged((o) => { o.slots[0].tick = 999; })],
           ["a feel nobody writes", damaged((o) => { o.feel = "quavers"; })],
           ["a field this page has never sent", damaged((o) => { delete o.variation; })],
           ["a grid of a different size", damaged((o) => { o.ticksPerBeat = 48; })],
           ["no chords at all", damaged((o) => { o.slots = []; })],
           ["nothing that parses", "{not json at all"]]) {
      await wrote.evaluate((text) => window.localStorage.setItem("jazzCompCustom", text), poison);

      await wrote.reload({ waitUntil: "load" });
      await wrote.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
      if (await wrote.locator("#helpDialog[open]").count()) await wrote.locator("#helpClose").click();

      const offered = await wrote.locator('#compStyle option[value="yours"]').count();
      const shipped = await wrote.locator("#compStyle option").count();

      check(`a stored style with ${what} is dropped, and the catalogue is untouched`,
            offered === 0 && shipped === 4);
    }

    await styleStore.close();
  }

  /*  The tune library.

      Its own context, because what is being proved is what the *store* holds
      across a reload, and written through the page rather than by reaching
      into `localStorage` - so what is asserted is the thing the menu actually
      saves.

      The check that matters most is the one that looks like nothing: a reload
      on its own must put no tune on the stand. That is the half of "work is
      not remembered" this feature keeps, and the only way to see it is to save
      a tune, reload, and find the default chart still there.
  */
  {
    const tunes = await browser.newContext();
    const stand = await tunes.newPage();

    await stand.goto(`${origin}/index.html`, { waitUntil: "load" });
    await stand.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await stand.locator("#helpDialog[open]").count()) await stand.locator("#helpClose").click();

    const chordsOn = async () =>
      (await stand.locator("#systems .chord").allInnerTexts()).join(" ");

    const shipped = await chordsOn();

    // Nothing saved yet, so the picker is not there to be seen.
    await stand.locator("#chartButton").click();
    check("with nothing saved, the picker is not shown at all",
          await stand.locator("#openTuneField").isHidden());

    // Save the chart as it ships, then rewrite it into something else.
    await stand.fill("#tuneName", "The one it ships with");
    await stand.locator("#saveTune").click();

    check("saving fills the picker and names the tune",
          (await stand.locator("#openTuneField").isVisible())
          && (await stand.locator("#openTune option").count()) === 2
          && (await stand.locator("#openTune option").nth(1).innerText()) === "The one it ships with");

    await stand.locator("#editToggle").click();
    await stand.fill("#progression", "| Fm7 | Bb7 | Ebmaj7 | Ebmaj7 |");
    await stand.waitForFunction(
      () => document.querySelectorAll("#systems .chord").length === 4, null, { timeout: 15000 });

    const rewritten = await chordsOn();

    check(`rewriting the chart by hand replaces it (${rewritten})`,
          rewritten !== shipped && rewritten.indexOf("Fm7") === 0);

    // And it is no longer the saved tune, so a take here is not counted
    // against it - the practice record still gets the take, with no tune.
    // Asserted through the note the menu actually shows, because the page has
    // no test hooks and should not grow one: which tune you are on is a thing a
    // player needs told before they press Start a take.
    await stand.locator("#chartButton").click();

    check("and the chart on the stand is no longer that saved tune",
          (await stand.locator("#tuneNote").innerText()).indexOf("not saved") >= 0);

    // The whole point: it comes back, by name.
    await stand.selectOption("#openTune", { label: "The one it ships with" });
    await stand.waitForFunction(
      (want) => Array.from(document.querySelectorAll("#systems .chord"))
                     .map((c) => c.textContent).join(" ") === want,
      shipped, { timeout: 15000 });

    check("a saved tune goes back on the stand, chords and all", (await chordsOn()) === shipped);

    await stand.locator("#chartButton").click();

    check("and the menu names the tune it is on",
          (await stand.locator("#tuneNote").innerText())
            .indexOf("The one it ships with is on the stand") === 0);

    /*  The one that has to fail loudly if this feature ever overreaches.

        A reload restores no tune. The library survives, the stand does not -
        which is the amended rule in one assertion: nothing comes back unless
        you asked for it by name.
    */
    await stand.evaluate(() => {
      document.querySelector("#progression").value = "| Cm7 | F7 |";
      document.querySelector("#progression").dispatchEvent(new Event("input"));
    });
    await stand.waitForFunction(
      () => document.querySelectorAll("#systems .chord").length === 2, null, { timeout: 15000 });

    await stand.reload({ waitUntil: "load" });
    await stand.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await stand.locator("#helpDialog[open]").count()) await stand.locator("#helpClose").click();

    await stand.locator("#chartButton").click();

    check("a reload puts no tune on the stand, saved or otherwise",
          (await chordsOn()) === shipped
          && (await stand.locator("#tuneNote").innerText()).indexOf("not saved") >= 0);

    check("but the library is still there, by name",
          (await stand.locator("#openTune option").count()) === 2);

    // Saving under a name already used replaces that tune and keeps its id,
    // which is what keeps practice already logged against it attached.
    const wasId = await stand.evaluate(() =>
      JSON.parse(window.localStorage.getItem("jazzTunes")).tunes[0].id);

    await stand.fill("#tuneName", "the one it ships WITH");
    await stand.locator("#saveTune").click();

    const library = await stand.evaluate(() =>
      JSON.parse(window.localStorage.getItem("jazzTunes")));

    check("saving over a name replaces that tune and keeps its id",
          library.tunes.length === 1 && library.tunes[0].id === wasId);

    /*  Poison the store, the way the comping style's checks do. A tune that
        cannot be read back is dropped rather than repaired, and what must not
        happen is a half-read tune reaching the stand. */
    const good = JSON.stringify(library);
    const damagedTune = (change) => {
      const it = JSON.parse(good);
      change(it);
      return JSON.stringify(it);
    };

    for (const [what, poison] of [
           ["no name", damagedTune((o) => { delete o.tunes[0].name; })],
           ["no progression", damagedTune((o) => { o.tunes[0].progression = ""; })],
           ["a metre that is not a number", damagedTune((o) => { o.tunes[0].beats = "four"; })],
           ["a field this page has never sent", damagedTune((o) => { delete o.tunes[0].composer; })],
           ["an id that is not one", damagedTune((o) => { o.tunes[0].id = "first"; })],
           ["nothing that parses", "{not json at all"]]) {
      await stand.evaluate((text) => window.localStorage.setItem("jazzTunes", text), poison);

      await stand.reload({ waitUntil: "load" });
      await stand.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
      if (await stand.locator("#helpDialog[open]").count()) await stand.locator("#helpClose").click();

      await stand.locator("#chartButton").click();

      check(`a saved tune with ${what} is dropped, and the stand is untouched`,
            (await stand.locator("#openTuneField").isHidden())
            && (await chordsOn()) === shipped);
    }

    await tunes.close();
  }

  /*  The practice record.

      Its own context, and the check that matters is the round trip: a row this
      page writes has to be a row the engine's grammar reads. Those are two
      pieces of code in two languages agreeing about eighteen fields in an
      order, and the way that breaks is silently - the page thinks it is
      keeping a history and every reading of it comes back an error.

      So this plays a real take, stops it, and hands what the store holds
      straight to the engine.
  */
  {
    const record = await browser.newContext();
    const logging = await record.newPage();

    await logging.goto(`${origin}/index.html`, { waitUntil: "load" });
    await logging.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await logging.locator("#helpDialog[open]").count()) await logging.locator("#helpClose").click();

    await logging.locator("#modeSolo").click();
    if (await logging.locator("#helpDialog[open]").count()) await logging.locator("#helpClose").click();

    check("nothing is recorded before anything is played",
          (await logging.evaluate(() => window.localStorage.getItem("jazzPractice"))) === null);

    // An armed take nobody played over writes nothing: a row of zeros would
    // tell the record somebody sat down and did nothing, which is a claim
    // rather than an absence.
    await logging.locator("#armTake").click();
    await logging.locator("#armTake").click();

    check("an armed take nobody played over is not a row",
          (await logging.evaluate(() => window.localStorage.getItem("jazzPractice"))) === null);

    // Now play one. Bar 1 is Dm7, so D and F are chord tones and C# is not.
    await logging.locator("#armTake").click();

    for (const note of [62, 65, 61, 69]) {
      await logging.locator(`#keyboard .key[data-note="${note}"]`).click();
      await logging.waitForTimeout(40);
    }

    await logging.locator("#armTake").click();
    await logging.waitForFunction(
      () => window.localStorage.getItem("jazzPractice") !== null, null, { timeout: 10000 });

    const rows = await logging.evaluate(() =>
      JSON.parse(window.localStorage.getItem("jazzPractice")).takes);

    check(`a played take writes one row (${rows.length})`, rows.length === 1);

    check("and the row carries counts, a day and the harmony it was over",
          rows[0].chordTones + rows[0].scaleTones + rows[0].approachTones
            + rows[0].unresolved + rows[0].outside === 4
          && rows[0].day > 19000
          && rows[0].qualities > 0
          && rows[0].mode === 0
          && rows[0].tune === 0);

    // The thing this feature exists not to keep. Not in the row, under any
    // spelling, because the engine's practice wire never sends one.
    check("and no score of any kind is written down",
          Object.keys(rows[0]).every((key) => key.toLowerCase().indexOf("score") < 0)
          && Object.keys(rows[0]).every((key) => key.toLowerCase().indexOf("fit") < 0));

    /*  A comping take writes a row too, with no line in it.

        Both halves of the app are practice. A record that counted only the
        soloing would tell somebody they had not practised on the days they
        spent comping, which is the one thing it must not get wrong.
    */
    await logging.locator("#modeChords").click();
    if (await logging.locator("#helpDialog[open]").count()) await logging.locator("#helpClose").click();

    await logging.locator("#playLive").click();
    await logging.locator("#armTake").click();
    await logging.waitForFunction(
      () => document.querySelector("#armTake").getAttribute("aria-pressed") === "true",
      null, { timeout: 10000 });

    // A comping take needs a *finished* bar - a bar stopped part-way through
    // was not played to the end, and counting it marks every four-to-the-bar
    // take sparse in its last bar. So this waits for the chart to roll and for
    // two bar lines to go by, rather than for a number of milliseconds.
    const rollingBar = () => logging.evaluate(() => {
      const at = document.querySelector("#systems .bar.rolling");
      return at ? Number(at.dataset.index) : -1;
    });

    await logging.waitForFunction(
      () => document.querySelector("#systems .bar.rolling") !== null, null, { timeout: 20000 });

    const startedOn = await rollingBar();

    for (const note of [62, 65, 69]) await logging.locator(`#keyboard .key[data-note="${note}"]`).click();

    await logging.waitForFunction(
      (was) => {
        const at = document.querySelector("#systems .bar.rolling");
        return at !== null && Number(at.dataset.index) >= was + 2;
      }, startedOn, { timeout: 30000 });

    await logging.locator("#armTake").click();
    await logging.waitForTimeout(600);

    const both = await logging.evaluate(() =>
      JSON.parse(window.localStorage.getItem("jazzPractice")).takes);

    check(`comping is practice too, and its row has no line in it (${both.length} rows)`,
          both.length === 2
          && both[1].mode === 1
          && both[1].chordTones + both[1].scaleTones + both[1].outside === 0);

    /*  The round trip, through the real control.

        This is the check the whole feature rests on: eighteen fields in an
        order, written by the page and read by the engine, in two languages.
        It breaks silently - a page that thinks it is keeping a history while
        every reading of it comes back an error - so it is asserted through
        the button a player actually presses rather than through a hook.
    */
    await logging.locator("#recordButton").click();
    await logging.waitForSelector("#progressDialog[open]", { timeout: 10000 });

    const said = await logging.locator("#recordSummary").innerText();

    check(`the engine reads the page's own record back (${said.slice(0, 26)}...)`,
          said.indexOf("2 takes") === 0);

    check("and the panel draws the engine's words rather than its own",
          (await logging.locator("#recordSaid li").count()) > 0);

    // The coverage half: what has been played over, and what has not. The
    // outlined chips are the half a player cannot see for themselves.
    check(`both halves of the coverage are drawn `
          + `(${await logging.locator('#recordQualities .record-chip[data-met="yes"]').count()} met, `
          + `${await logging.locator('#recordQualities .record-chip[data-met="no"]').count()} not)`,
          (await logging.locator('#recordQualities .record-chip[data-met="yes"]').count()) > 0
          && (await logging.locator('#recordQualities .record-chip[data-met="no"]').count()) > 0
          && (await logging.locator("#recordRoots .record-chip").count()) === 12);

    // Nothing in this panel is a mark. Not in the figures, not in the words.
    const panelText = await logging.locator("#progressPanelRecord").innerText();

    check("and nothing in the panel is a score",
          panelText.toLowerCase().indexOf("score") < 0
          && panelText.indexOf("/100") < 0
          && panelText.indexOf("out of 100") < 0);

    /*  Your tunes, and one tune's memory.

        The finding this half exists for is coverage *within* a tune, so the
        check plays a saved tune's front half only, twice, and asks whether the
        panel can tell. That is the shape almost everybody's practice has and
        the thing no single take can see.
    */
    await logging.locator("#progressClose").click();

    // Save the chart, then play two takes over its first bar only.
    await logging.locator("#chartButton").click();
    await logging.fill("#tuneName", "Front half only");
    await logging.locator("#saveTune").click();
    await logging.locator("#chartButton").click();

    await logging.locator("#modeSolo").click();
    if (await logging.locator("#helpDialog[open]").count()) await logging.locator("#helpClose").click();

    // Three, because the engine deliberately says nothing across takes until
    // there are three of them - with fewer, every bar reached was reached in
    // "every take", which is true and worth nothing.
    for (let round = 0; round < 3; round += 1) {
      await logging.locator("#armTake").click();
      for (const note of [62, 65, 69]) {
        await logging.locator(`#keyboard .key[data-note="${note}"]`).click();
        await logging.waitForTimeout(40);
      }
      await logging.locator("#armTake").click();
      await logging.waitForTimeout(250);
    }

    await logging.locator("#recordButton").click();
    await logging.waitForSelector("#progressDialog[open]", { timeout: 10000 });
    await logging.locator("#progressTabTunes").click();

    check(`the tunes tab lists what is saved `
          + `(${await logging.locator("#tuneList .tune-row").count()})`,
          (await logging.locator("#tuneList .tune-row").count()) === 1
          && (await logging.locator(".tune-row-name").innerText()) === "Front half only"
          && (await logging.locator(".tune-row-said").innerText()).indexOf("3 takes") === 0);

    await logging.locator(".tune-row").click();
    await logging.waitForSelector("#tuneMemoryView:not([hidden])", { timeout: 10000 });

    // Every bar of the chart is drawn, reached or not: the unreached ones are
    // the whole point, so they cannot be left out of the strip.
    const bars = await logging.evaluate(() =>
      Array.from(document.querySelectorAll("#tuneBars .tune-bar"))
           .map((cell) => cell.dataset.reached));

    check(`one tune's memory draws every bar, reached or not `
          + `(${bars.length} bars, ${bars.filter((b) => b === "none").length} never reached)`,
          bars.length === 12 && bars[0] === "all" && bars.filter((b) => b === "none").length === 11);

    check("and says in words which bars never come up",
          (await logging.locator("#tuneSaid").innerText()).indexOf("never been reached") > 0);

    check("with no score anywhere in it",
          (await logging.locator("#tuneMemoryView").innerText()).toLowerCase().indexOf("score") < 0);

    /*  Forgetting takes two presses, because this page uses no `confirm()`
        anywhere and a webview is the wrong place to start. */
    await logging.locator("#tuneForget").click();

    // `.link-btn` uppercases its label, and `innerText` returns what is
    // rendered rather than what was written - so this matches either.
    check("forgetting a tune asks first, and has not forgotten it yet",
          (await logging.locator("#tuneForget").innerText()).toLowerCase().indexOf("really") === 0
          && (await logging.evaluate(() =>
               JSON.parse(window.localStorage.getItem("jazzTunes")).tunes.length)) === 1);

    await logging.locator("#tuneForget").click();
    await logging.waitForSelector("#tuneListView:not([hidden])", { timeout: 10000 });

    const after = await logging.evaluate(() => ({
      tunes: JSON.parse(window.localStorage.getItem("jazzTunes")).tunes.length,
      takes: JSON.parse(window.localStorage.getItem("jazzPractice")).takes.length
    }));

    // The takes stay. They happened, and the record is about the player rather
    // than about the tune - they simply stop belonging to anything.
    check(`the second press forgets the tune and keeps the practice `
          + `(${after.tunes} tunes, ${after.takes} takes)`,
          after.tunes === 0 && after.takes === 5);

    /*  Forgetting the record, and only the record.

        Two presses again, and the tunes stay: those are different things to
        want, and a control that silently did both would be the kind of
        surprise a delete must never be. There are no tunes left at this point,
        so this saves one and checks it survives.
    */
    // The dialog is modal, so everything behind it is unreachable until it
    // is shut - which is what a 30s click timeout looks like from outside.
    await logging.locator("#progressClose").click();

    await logging.locator("#chartButton").click();
    await logging.fill("#tuneName", "Still here afterwards");
    await logging.locator("#saveTune").click();
    await logging.locator("#chartButton").click();

    await logging.locator("#recordButton").click();
    await logging.waitForSelector("#progressDialog[open]", { timeout: 10000 });
    await logging.locator("#recordForget").click();

    check("forgetting the record asks first, and has not forgotten it yet",
          (await logging.locator("#recordForget").innerText()).toLowerCase().indexOf("really") === 0
          && (await logging.evaluate(() =>
               JSON.parse(window.localStorage.getItem("jazzPractice")).takes.length)) > 0);

    await logging.locator("#recordForget").click();
    await logging.waitForFunction(
      () => JSON.parse(window.localStorage.getItem("jazzPractice")).takes.length === 0,
      null, { timeout: 10000 });

    check("the second press drops the practice and keeps the tunes",
          (await logging.evaluate(() =>
            JSON.parse(window.localStorage.getItem("jazzTunes")).tunes.length)) === 1
          && (await logging.locator("#recordSaid").innerText()).indexOf("Nothing practised yet") === 0);

    /*  Poison the store.

        A row written by a newer page, or by nothing at all, must be *dropped*
        rather than repaired - and dropped row by row, because one bad row is
        not a reason to forget a year. What must never happen is a row reaching
        the engine that its grammar refuses: that reads back as an error over
        the whole history rather than as one lost take.
    */
    const goodRow = {
      day: 20000, mode: 0, tune: 0, seconds: 60, qualities: 7, roots: 1157,
      chordTones: 8, scaleTones: 4, approachTones: 0, unresolved: 0, outside: 2,
      leaps: 1, leapsResolved: 1, chordsPlayed: 0,
      onFigure: 0, idiomatic: 0, pushed: 0, offStyle: 0,
      bars: [{ index: 0, chordTones: 8, scaleTones: 4, approachTones: 0, unresolved: 0, outside: 2 }]
    };

    const withRows = (change) => {
      const rows = [JSON.parse(JSON.stringify(goodRow)), JSON.parse(JSON.stringify(goodRow))];
      change(rows);
      return JSON.stringify({ takes: rows });
    };

    for (const [what, poison, left] of [
           ["a field this page has never sent", withRows((r) => { delete r[1].qualities; }), 1],
           ["a mode nobody writes", withRows((r) => { r[1].mode = 4; }), 1],
           ["a count that is not a number", withRows((r) => { r[1].outside = "lots"; }), 1],
           ["a bar missing half its tiers", withRows((r) => { delete r[1].bars[0].outside; }), 1],
           ["a negative count", withRows((r) => { r[1].leaps = -3; }), 1],
           ["no rows at all", JSON.stringify({ takes: [] }), 0],
           ["nothing that parses", "{not json at all", 0]]) {
      await logging.evaluate((text) => window.localStorage.setItem("jazzPractice", text), poison);

      await logging.locator("#progressClose").click();
      await logging.locator("#recordButton").click();
      await logging.waitForSelector("#progressDialog[open]", { timeout: 10000 });

      const drawn = await logging.locator("#progressPanelRecord").innerText();
      const wanted = left === 1 ? "1 take over 1 day" : "Nothing practised yet";

      // Not just "no crash": the *good* row still has to be read. A reader
      // that dropped the lot on one bad row would pass a check that only
      // looked for an absence of errors.
      check(`a practice row with ${what} is dropped, and the rest is still read`,
            drawn.indexOf(wanted) >= 0 && drawn.toLowerCase().indexOf("could not") < 0);
    }

    await logging.evaluate(() => window.localStorage.removeItem("jazzPractice"));
    await logging.locator("#progressClose").click();

    await record.close();
  }

  /*  The chart's own tools, which moved off a toolbar above the music and into
      the settings panel's Chart section. Three of the four had no check at all
      - only Import / export and Reharmonise the tune did - and the failure
      they now share is new: a button inside a panel that is shut is a button
      nothing can press, and each of them shows you something down in the chart
      that the panel is in front of.

      On a page of its own, because it rewrites the chart and the ordering of
      the sequence above is deliberate. */
  {
    const edited = await browser.newPage({ viewport: { width: 1100, height: 800 } });
    await edited.goto(`${origin}/index.html`, { waitUntil: "load" });
    await edited.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await edited.locator("#helpDialog[open]").count()) await edited.locator("#helpClose").click();

    const chordsNow = async () =>
      (await edited.locator("#systems .chord").allInnerTexts()).join(" ");

    const opening = await chordsNow();

    await edited.locator("#chartButton").click();
    await edited.locator("#editToggle").click();

    check("the editor opens from the chart menu, and closes it on the way",
          (await edited.locator("#editor").isVisible())
          && (await edited.locator("#chartPanel").isHidden()));

    await edited.fill("#progression", "| Fmaj7 | Bb7 |");
    await edited.dispatchEvent("#progression", "input");
    await edited.waitForFunction(
      () => document.querySelectorAll("#systems .chord").length === 2, null, { timeout: 10000 });

    check(`and typing into it rewrites the chart (${await chordsNow()})`,
          (await chordsNow()) === "Fmaj7 B\u266d7");

    await edited.locator("#chartButton").click();
    await edited.locator("#restoreChart").click();
    await edited.waitForFunction(
      (was) => [...document.querySelectorAll("#systems .chord")]
                 .map((c) => c.textContent).join(" ") === was,
      opening, { timeout: 10000 });

    check("and Restore original gives back the tune it opened with",
          (await edited.locator("#chartPanel").isHidden()));

    await edited.close();
  }

  /*  And the strip above the chart holds still. Most of what is on it needs a
      clock - the metre, the tempo, the dots - and the take button needs a mode
      that can grade one, so a strip left to wrap freely is one, two or three
      rows deep depending on which corner of mode x In time you are standing
      in. Every one of those moves the top of the chart, which means turning
      the clock on shoves the music down under the eye that is reading it.

      Measured at the chart's top edge rather than on the strip, because that
      is the thing a player would see move - and it catches a row appearing
      anywhere above the chart rather than only in the strip. At both sizes,
      because the strip is one row on a laptop and two on a phone and it fails
      differently at each: on a laptop a group grows, on a phone the two groups
      fold onto one line and back.

      And in two typefaces, which is the run that matters most and the one this
      check did not have when it first shipped green. The page renders in Jost
      over the web and in the fallback stack in the app and offline
      (`docs/BRANDING.md`), and the strip's reservation is a pixel count - so
      it holds or fails to hold *per face*. It was sized against the fallback
      on a machine that could not reach Google Fonts, and every control on the
      strip is a button or a form control taking its height from `line-height:
      normal`, which is the font's own metrics. In Jost they came out 37 to 39
      against 29 reserved, the reservation stopped binding, and the deployed
      site moved the chart when the clock came on while every local run said it
      did not.

      A webfont cannot be the thing under test here - it needs the network, and
      a check that quietly passes when a CDN is unreachable is the check that
      let this through. So the second pass overrides the *metrics* instead:
      `ascent-override` and `descent-override` on a face built from whatever
      sans is installed is exactly what `normal` is computed from, so it
      reproduces a taller face with nothing fetched. Without the strip's
      explicit line-heights this pass reports three different chart tops at
      390px. */
  const TALL_METRICS = `
    @font-face {
      font-family: "MetricsProbe";
      src: local("DejaVu Sans"), local("Liberation Sans"), local("Arial");
      ascent-override: 150%; descent-override: 45%; line-gap-override: 0%;
    }
    :root { --sans: "MetricsProbe", sans-serif !important; }`;

  for (const [width, height, face] of [[1100, 700, "as served"], [390, 780, "as served"],
                                       [1100, 700, "a taller face"], [390, 780, "a taller face"]]) {
    const held = await browser.newPage({ viewport: { width, height } });

    if (face !== "as served")
      await held.addInitScript((css) => {
        addEventListener("DOMContentLoaded", () => {
          const style = document.createElement("style");
          style.textContent = css;
          document.head.appendChild(style);
        });
      }, TALL_METRICS);

    await held.goto(`${origin}/index.html`, { waitUntil: "load" });
    await held.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });

    /*  The webfont is `display: swap`, so it lands whenever it lands. Measured
        on both sides of that, a perfectly reserved strip still reports two
        numbers - the whole top bar resizes as the face changes. */
    await held.evaluate(() => document.fonts.ready.then(() => true));

    if (await held.locator("#helpDialog[open]").count()) await held.locator("#helpClose").click();

    const measure = () => held.evaluate(() => {
      const box = (selector) => {
        const found = document.querySelector(selector);
        return found ? Math.round(found.getBoundingClientRect().height) : null;
      };

      return { top: Math.round(document.querySelector(".chart-zone").getBoundingClientRect().top),
               clock: box(".transport-clock"),
               take: box(".transport-take") };
    });

    const seen = [];

    for (const mode of ["modeChords", "modeSolo"]) {
      await held.locator(`#${mode}`).click();
      if (await held.locator("#helpDialog[open]").count()) await held.locator("#helpClose").click();

      const said = mode.replace("mode", "").toLowerCase();

      seen.push([`${said} static`, await measure()]);
      await held.locator("#playLive").click();
      seen.push([`${said} in time`, await measure()]);

      await held.locator("#armTake").click();
      await held.waitForFunction(
        () => !document.querySelector("#beatRow").hidden, null, { timeout: 10000 });
      seen.push([`${said} rolling`, await measure()]);

      await held.locator("#armTake").click();
      await held.locator("#playStatic").click();
    }

    /*  Named per state rather than deduplicated to a set of numbers. The first
        time this failed it said `(93, 94)` and nothing else, which left the
        one thing worth knowing - which of the six moved - to be worked out
        from the CSS. */
    const tops = [...new Set(seen.map(([, m]) => m.top))];

    check(`the transport strip keeps the chart still at ${width}px, ${face}`
          + ` (${tops.length === 1 ? tops[0] : seen.map(([at, m]) => `${at} ${m.top}`).join(", ")})`,
          tops.length === 1);

    /*  And the reason it holds, asserted directly: a group taller than its own
        reservation is the failure, and this is the line that names which one.
        The chart-top check above sees the consequence; this sees the cause. */
    const grown = seen.filter(([, m]) => m.clock !== 29 || m.take !== 29)
                      .map(([at, m]) => `${at} clock ${m.clock} take ${m.take}`);

    check(`and both its rows are the 29px they reserve at ${width}px, ${face}`
          + `${grown.length ? " (" + grown.join(", ") + ")" : ""}`,
          grown.length === 0);

    await held.close();
  }

  /*  The cheat sheet fits, section by section, on a desktop window and a phone
      one. It is sectioned precisely because it stopped fitting: solo practice's
      sheet was 2,650px of content in 590px of dialog at a phone width, four and
      a half screens of scrolling, and a sheet you scroll is one people stop
      reading at the fold.

      Measured rather than eyeballed, and measured on every section in both
      modes, because the sections are different lengths and the mode decides
      which entries inside them are showing. The body keeps `overflow-y: auto`
      as a safety valve for a browser with larger text - what this asserts is
      that it never has to use it. */
  for (const [label, viewport] of [["a desktop window", { width: 1280, height: 860 }],
                                   ["a phone", { width: 390, height: 780 }]]) {
    const sheet = await browser.newPage({ viewport });
    await sheet.goto(`${origin}/index.html`, { waitUntil: "load" });
    await sheet.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });

    const over = [];

    for (const mode of ["chords", "solo"]) {
      if (await sheet.locator("#helpDialog[open]").count()) await sheet.locator("#helpClose").click();
      await sheet.locator(`#mode${mode === "solo" ? "Solo" : "Chords"}`).click();
      if (!(await sheet.locator("#helpDialog[open]").count())) await sheet.locator("#helpButton").click();
      await sheet.waitForSelector("#helpDialog[open]", { timeout: 10000 });

      for (const tab of ["helpTabChart", "helpTabPlaying", "helpTabReading",
                         "helpTabTime", "helpTabBand"]) {
        await sheet.locator("#" + tab).click();
        await sheet.waitForTimeout(80);

        const spill = await sheet.evaluate(() => {
          const body = document.querySelector("#helpDialog .tab-body");
          return Math.round(body.scrollHeight - body.clientHeight);
        });

        if (spill > 0) over.push(`${mode}/${tab.replace("helpTab", "")} by ${spill}px`);
      }
    }

    check(`the cheat sheet never has to be scrolled on ${label}`
          + `${over.length ? " (" + over.join(", ") + ")" : ""}`,
          over.length === 0);

    await sheet.close();
  }

  /*  And every section says something. A tab that opens on nothing is worse
      than no tab, and the per-mode entries make that a real risk: a section
      whose entries were all written for the other mode would be an empty
      panel with a name on it. */
  {
    const filled = await page.evaluate(() => {
      const panels = ["helpPanelChart", "helpPanelPlaying", "helpPanelReading",
                      "helpPanelTime", "helpPanelBand"];
      return panels.map((id) => {
        const li = [...document.querySelectorAll(`#${id} > li`)];
        const chords = li.filter((e) => e.dataset.mode !== "solo").length;
        const solo = li.filter((e) => e.dataset.mode !== "chords").length;
        return { id, chords, solo };
      });
    });

    const thin = filled.filter((p) => p.chords < 3 || p.solo < 3);

    check(`every section of the cheat sheet is worth opening in both modes `
          + `(${filled.map((p) => p.id.replace("helpPanel", "") + " " + p.chords + "/" + p.solo).join(", ")})`,
          thin.length === 0);
  }

  // A phone-sized window, in both modes. Everything that has ever overlapped
  // here looked perfect on a desktop one, and the masthead ran off the right
  // edge the moment a fourth control was added to it.
  const narrow = await browser.newPage({ viewport: { width: 390, height: 780 } });
  await narrow.goto(`${origin}/index.html`, { waitUntil: "load" });
  await narrow.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000, state: "attached" });
  await narrow.locator("#helpClose").click();

  for (const mode of ["modeChords", "modeSolo"]) {
    await narrow.locator(`#${mode}`).click();

    // A first arrival opens the sheet, which would otherwise be measured
    // instead of the masthead underneath it.
    if (await narrow.locator("#helpDialog[open]").count()) await narrow.locator("#helpClose").click();

    const spill = await narrow.evaluate(() => {
      const offscreen = [];

      for (const element of document.querySelectorAll(
             ".top-bar > *, .top-bar-right > *, .transport-clock > *, .transport-take > *,"
             + " .chart-bar > *, .dock-actions > *, .dock-status > *")) {
        const box = element.getBoundingClientRect();

        if (box.width > 0 && (box.right > window.innerWidth + 0.5 || box.left < -0.5))
          offscreen.push(element.id || element.className);
      }

      return { page: document.documentElement.scrollWidth - window.innerWidth, offscreen };
    });

    check(`nothing runs off the side at 390px (${mode.replace("mode", "")})`,
          spill.page <= 0 && spill.offscreen.length === 0);
  }

  /*  A real phone, which every other width check here is not.

      Playwright's `viewport` sets the window in **CSS pixels**, so a 390px
      context is a desktop browser told to be 390 CSS pixels wide - and that is
      exactly the case a missing `<meta name="viewport">` does not break. The
      page shipped without one: on a 393px phone the layout engine assumed
      980px, scaled the result down, and `max-width: 760px` - this page's only
      breakpoint - never fired. Every "fits at 390px" measurement in this file
      was correct about a page nobody was looking at.

      `isMobile` is what makes Chromium read the meta tag, so this is the one
      check here that can tell the two apart. Measured when it was added:
      without the tag `innerWidth` was 980 on a 393px screen with the narrow
      layout off; with it, 393 and on. */
  {
    const phone = await browser.newContext({ ...devices["Pixel 5"] });
    const onAPhone = await phone.newPage();

    await onAPhone.goto(`${origin}/index.html`, { waitUntil: "load" });
    await onAPhone.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await onAPhone.locator("#helpDialog[open]").count())
      await onAPhone.locator("#helpClose").click();

    const real = await onAPhone.evaluate(() => ({
      compatMode: document.compatMode,
      innerWidth: window.innerWidth,
      screenWidth: window.screen.width,
      narrow: window.matchMedia("(max-width: 760px)").matches,
      spill: document.documentElement.scrollWidth - window.innerWidth
    }));

    check(`a phone lays the page out at its own width (${real.innerWidth} on a `
          + `${real.screenWidth}px screen)`,
          real.innerWidth <= real.screenWidth + 1);

    check("and the narrow layout is the one it gets", real.narrow === true);

    //  Standards mode, which the doctype buys. Quirks mode changes the box
    //  model under every pixel measured in this file.
    check(`the page is in standards mode (${real.compatMode})`,
          real.compatMode === "CSS1Compat");

    /*  This last one passes either way - a page laid out at an assumed 980px
        and scaled down does not overflow, it is just unreadable - so it is
        here as a guard against a future control that is too wide, not as
        evidence about the meta tag. The three above are the discriminating
        ones: without the tag they read 980, false, and BackCompat. */
    check(`nothing runs off the side of a real phone (${real.spill}px)`, real.spill <= 0);

    await phone.close();
  }

  /*  The practice button's real cost.

      `.top-bar-right` wraps, and every pixel of top-bar height comes out of
      the chart - which is the rule this page's whole frame is built on. A
      button that pushes that row into two has taken a line of music away from
      somebody on a phone, and it does that silently.

      So this measures the row rather than trusting it: every child of
      `.top-bar-right` has to sit on the same line. The words go below the
      page's one breakpoint and the button becomes the same circle the help
      button is, which is what buys the room.
  */
  const topRow = await narrow.evaluate(() => {
    const tops = Array.from(document.querySelectorAll(".top-bar-right > *"))
                      .filter((el) => el.getBoundingClientRect().width > 0)
                      .map((el) => Math.round(el.getBoundingClientRect().top));

    const bar = document.querySelector(".top-bar").getBoundingClientRect().height;
    const button = document.querySelector("#recordButton");

    button.style.display = "none";
    const without = document.querySelector(".top-bar").getBoundingClientRect().height;
    button.style.display = "";

    return { rows: new Set(tops).size, count: tops.length,
             cost: Math.round(bar - without) };
  });

  /*  The height itself, not the row count - which is what this check first
      asked and got wrong. `.top-bar-right` already sits on four lines at 390px,
      so "is it one row" was never the question. What matters is whether the
      button takes any of the chart, and the only way to know is to measure the
      bar with it and without it.
  */
  check(`the practice button takes no height from the chart at 390px `
        + `(${topRow.cost}px, ${topRow.count} controls)`,
        topRow.cost === 0 && topRow.count >= 4);

  /*  And the panel behind it fits.

      Measured against a child with `min-width`, never `width`: a flex row
      shrinks the latter back and the scan passes while the thing it was
      watching for happens anyway. That is how this check went vacuous once
      before, on the style editor.
  */
  await narrow.locator("#recordButton").click();
  await narrow.waitForSelector("#progressDialog[open]", { timeout: 10000 });

  const recordSpill = await narrow.evaluate(() => {
    const spilling = [];

    for (const element of document.querySelectorAll(
           "#progressDialog .tab, #progressDialog .dialog-head > *,"
           + " .record-figure, .record-chip, .record-said li")) {
      const at = element.getBoundingClientRect();

      if (at.width > 0 && (at.right > window.innerWidth + 0.5 || at.left < -0.5))
        spilling.push(element.className || element.id);
    }

    return spilling;
  });

  check(`the practice record fits a 390px screen${recordSpill.length ? " (" + recordSpill.join(", ") + ")" : ""}`,
        recordSpill.length === 0);

  /*  And the tunes half, which has a bar strip in it - the one thing in this
      dialog whose width grows with the music rather than with the window. A
      thirty-two-bar tune is thirty-two cells, and they have to wrap rather
      than run off the side. */
  await narrow.locator("#progressTabTunes").click();

  const tunesSpill = await narrow.evaluate(() => {
    const spilling = [];

    for (const element of document.querySelectorAll(
           "#progressPanelTunes .tune-row, #progressPanelTunes .tune-bar,"
           + " #progressPanelTunes .link-btn, #progressPanelTunes .record-empty")) {
      const at = element.getBoundingClientRect();

      if (at.width > 0 && (at.right > window.innerWidth + 0.5 || at.left < -0.5))
        spilling.push(element.className);
    }

    return spilling;
  });

  check(`your tunes fits a 390px screen${tunesSpill.length ? " (" + tunesSpill.join(", ") + ")" : ""}`,
        tunesSpill.length === 0);

  check("and its own body scrolls rather than the page behind it",
        await narrow.evaluate(() => {
          const body = document.querySelector("#progressPanelRecord");
          return getComputedStyle(body).overflowY === "auto";
        }));

  await narrow.locator("#progressClose").click();

  /*  The two panels hung from the chart's row, and what they cost.

      They are here rather than in the top bar because that row already exists
      and is the same height whatever is in it - so these cost the chart
      nothing, at any width, which is what the top bar could not manage for even
      one of them. This measures it rather than trusting it.

      And one button carries both: Voicings is chord practice's question, Scales
      is solo practice's, and they are never both on offer - so the label
      follows the mode rather than the button changing what it opens.
  */
  for (const width of [390, 900, 1024, 1440]) {
    await narrow.setViewportSize({ width, height: 800 });

    const cost = await narrow.evaluate(() => {
      /*  The *row's* height, not the zone's. The zone is the flex child that
          takes whatever is left of the window and never changes size - so
          measuring it says nothing at all, which a negative control caught:
          forcing these two onto a row of their own passed that version of this
          check. What grows is the bar they sit in, and what it takes is the
          music underneath. */
      const row = () => Math.round(document.querySelector(".chart-bar").getBoundingClientRect().height);
      const reading = document.querySelector("#readingWrap");
      const band = document.querySelector("#bandWrap");
      const withThem = row();

      reading.style.display = "none";
      band.style.display = "none";
      const without = row();

      reading.style.display = "";
      band.style.display = "";
      return withThem - without;
    });

    check(`the band and the reading panel cost the chart nothing at ${width}px (${cost}px)`,
          cost === 0);
  }

  await narrow.setViewportSize({ width: 390, height: 780 });

  const labels = await narrow.evaluate(async () => {
    const seen = {};

    document.querySelector("#modeChords").click();
    seen.chords = document.querySelector("#readingButton").textContent.trim();
    document.querySelector("#modeSolo").click();
    seen.solo = document.querySelector("#readingButton").textContent.trim();
    return seen;
  });

  check(`one button names what the mode is asking (${labels.chords} / ${labels.solo})`,
        labels.chords === "Voicings" && labels.solo === "Scales");

  /*  The engine's dot must not move the chart when the engine arrives.

      It used to be a 133px chip reading "engine ready", and the first attempt
      at freeing that width simply hid it once ready. Measuring caught what that
      does: `.top-bar-right` wraps differently without it, so the chart jumped
      38px at 900 and 40px at 430 at the moment the page finished loading - a
      chart moving under somebody, which is what this page's frame exists to
      prevent.

      A dot the same size in every state cannot do that, and this is what says
      so. The widths are the ones where the wrap actually changed.
  */
  {
    const states = await browser.newPage({ viewport: { width: 900, height: 800 } });
    await states.goto(`${origin}/index.html`, { waitUntil: "load" });
    await states.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000, state: "attached" });
    if (await states.locator("#helpDialog[open]").count()) await states.locator("#helpClose").click();

    for (const width of [430, 900, 1024]) {
      await states.setViewportSize({ width, height: 800 });

      const heights = await states.evaluate(() => {
        const bar = () => Math.round(document.querySelector(".top-bar").getBoundingClientRect().height);
        const chip = document.querySelector("#engineStatus");
        const was = chip.dataset.state;
        const seen = {};

        for (const state of ["loading", "ready", "failed", "stale"]) {
          chip.dataset.state = state;
          seen[state] = bar();
        }

        chip.dataset.state = was;
        return seen;
      });

      const all = Object.values(heights);

      check(`the engine's state never moves the chart at ${width}px `
            + `(${all.join("/")})`,
            all.every((h) => h === all[0]));
    }

    await states.close();
  }

  /*  And again at a laptop width, which is where a labelled button cost 38px.
      390 was never the size that caught this: the bar is already four lines
      deep there and one more control changed nothing. */
  {
    const wide = await browser.newPage({ viewport: { width: 1024, height: 800 } });
    await wide.goto(`${origin}/index.html`, { waitUntil: "load" });
    await wide.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000, state: "attached" });
    if (await wide.locator("#helpDialog[open]").count()) await wide.locator("#helpClose").click();

    const cost = await wide.evaluate(() => {
      const barH = () => document.querySelector(".top-bar").getBoundingClientRect().height;
      const button = document.querySelector("#recordButton");
      const withIt = barH();

      button.style.display = "none";
      const without = barH();
      button.style.display = "";

      return Math.round(withIt - without);
    });

    check(`the practice button takes no height from the chart at 1024px (${cost}px)`, cost === 0);
    await wide.close();
  }

  /*  And in time, where the dock foot carries the take button and the beat dots
      at the same time as everything else. That is the widest the foot ever
      gets, so it is the one worth measuring. */
  await narrow.locator("#modeChords").click();
  if (await narrow.locator("#helpDialog[open]").count()) await narrow.locator("#helpClose").click();

  await narrow.locator("#playLive").click();
  await narrow.locator("#armTake").click();
  await narrow.waitForFunction(() => !document.querySelector("#beatRow").hidden, null, { timeout: 10000 });

  const compSpill = await narrow.evaluate(() => {
    const offscreen = [];

    for (const element of document.querySelectorAll(
           ".top-bar > *, .top-bar-right > *, .transport-clock > *, .transport-take > *,"
           + " .chart-bar > *, .dock-actions > *, .dock-status > *, .feedback > *")) {
      const box = element.getBoundingClientRect();

      if (box.width > 0 && (box.right > window.innerWidth + 0.5 || box.left < -0.5))
        offscreen.push(element.id || element.className);
    }

    return { page: document.documentElement.scrollWidth - window.innerWidth, offscreen };
  });

  check("nothing runs off the side at 390px (Chords, in time)",
        compSpill.page <= 0 && compSpill.offscreen.length === 0);

  /*  And nothing runs off the side of a *control*, which the scan above cannot
      see: a box that is too narrow for what is in it is exactly the right
      width as far as its own rectangle is concerned. The tempo box is the one
      that matters, because it is the only field here showing a value rather
      than a label - and it is the one the strip's tightening reached for
      first, at which point 120 read as `12` with the last digit simply gone.
      A number input keeps room for its own spinner, so the answer is not the
      three digits' worth it looks like it needs. Read at both ends of the
      range the box accepts. */
  const clipped = [];

  for (const bpm of ["120", "300"]) {
    await narrow.fill("#tempo", bpm);
    await narrow.dispatchEvent("#tempo", "change");
    await narrow.evaluate(() => document.activeElement.blur());

    if (await narrow.evaluate(() => {
      const box = document.querySelector("#tempo");
      return box.scrollWidth > box.clientWidth + 0.5;
    })) clipped.push(bpm);
  }

  check(`the tempo box shows the whole tempo at 390px (${clipped.length ? clipped.join(", ") : "120, 300"})`,
        clipped.length === 0);

  /*  And every panel opens onto the screen. The scan above cannot see this
      either: a panel is absolutely positioned and shut while it runs, so its
      button being in bounds says nothing about where the panel lands. Which is
      how the transport's own popover first opened half off a 430px screen -
      `.menu-wrap` anchors a panel to its button, and this button is in the
      middle of a row rather than at the end of one. */
  const panels = [];

  for (const [button, panel] of [["#menuButton", "#menuPanel"],
                                 ["#transportButton", "#transportPanel"],
                                 ["#chartButton", "#chartPanel"]]) {
    if (!(await narrow.locator(button).isVisible())) continue;

    await narrow.locator(button).click();

    const box = await narrow.locator(panel).boundingBox();
    if (box && (box.x < -0.5 || box.x + box.width > 390 + 0.5)) panels.push(panel);

    /*  And nothing inside it is wider than it is. The box check above says the
        panel landed on the screen; it says nothing about the four chart tools
        or a select with a long option sitting outside its edge, which is where
        the settings panel's new sections could go wrong. */
    if (await narrow.evaluate((id) => {
      const it = document.querySelector(id);
      return it.scrollWidth > it.clientWidth + 0.5;
    }, panel)) panels.push(`${panel} contents`);

    /*  Closed by its own way out rather than by the button again. At this
        width the settings panel is a bottom sheet drawn over the top bar, so
        the button that opened it is underneath it - which is what the sheet's
        close row is for, and why it only exists here. */
    if (panel === "#menuPanel") await narrow.locator("#menuClose").click();
    else await narrow.locator(button).click();
  }

  check(`every panel opens onto the screen at 390px${panels.length ? " (" + panels.join(", ") + ")" : ""}`,
        panels.length === 0);

  /*  And the style editor, which is the one thing here whose width is decided
      by the music rather than by the page: a column per beat, so a chart in
      seven is a wider grid than a chart in four. A dialog rather than a panel,
      so the scan above cannot reach it and neither can the narrow scan - both
      run with everything shut.

      Measured on the grid's own scroll width rather than the dialog's, because
      a grid that overflows is exactly the right width as far as the dialog is
      concerned - the same blind spot the tempo box has.
  */
  await narrow.locator("#modeSolo").click();
  if (await narrow.locator("#helpDialog[open]").count()) await narrow.locator("#helpClose").click();

  await narrow.locator("#menuButton").click();
  await openBand(narrow);
  await narrow.locator("#styleEdit").click();
  await narrow.waitForSelector("#styleDialog[open]", { timeout: 10000 });

  const editorSpill = await narrow.evaluate(() => {
    const spilling = [];

    const dialog = document.querySelector("#styleDialog");
    const box = dialog.getBoundingClientRect();

    if (box.left < -0.5 || box.right > window.innerWidth + 0.5) spilling.push("the dialog");

    for (const id of ["#styleGrid", "#styleSlot", ".style-controls", ".style-actions"]) {
      const it = document.querySelector(id);
      if (it && it.scrollWidth > it.clientWidth + 0.5) spilling.push(id);
    }

    // Every control in it, the way the narrow scan reads the top bar's rows.
    for (const element of document.querySelectorAll(
           "#styleGrid .style-cell, #styleGrid .style-row-head,"
           + " .style-slot > *, .style-controls > *, .style-actions > *")) {
      const at = element.getBoundingClientRect();

      if (at.width > 0 && (at.right > window.innerWidth + 0.5 || at.left < -0.5))
        spilling.push(element.id || element.className);
    }

    return spilling;
  });

  check(`the style editor fits a 390px screen${editorSpill.length ? " (" + editorSpill.join(", ") + ")" : ""}`,
        editorSpill.length === 0);

  await narrow.locator("#styleClose").click();

  await narrow.locator("#armTake").click();
  await narrow.close();

  /*  Space must not reach through a dialog, on a page of its own and last,
      because by now the shared one has a clock, a take and a line behind it -
      and this check is about a guard, not about what that page is doing.

      `typingInto` keeps a space a space inside the boxes in a dialog, and that
      was the whole guard - so Space landing on the dialog's own surface, or on
      a button in it, still armed a take behind the thing the player was
      reading. In solo practice and in time the handler does not look at the
      target at all before toggling. */
  {
    const reading = await browser.newPage({ viewport: { width: 1280, height: 860 } });

    await reading.goto(`${origin}/index.html`, { waitUntil: "load" });
    await reading.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await reading.locator("#helpDialog[open]").count()) await reading.locator("#helpClose").click();

    await reading.locator("#modeSolo").click();
    if (await reading.locator("#helpDialog[open]").count()) await reading.locator("#helpClose").click();

    /*  One click opens it when that bar is already the selected one, which
        bar 0 is on a fresh page - a second would land on the modal and wait
        thirty seconds for a surface that is not clickable. */
    await reading.locator("#systems .bar").nth(0).click();
    await reading.waitForTimeout(200);

    if (! (await reading.locator("#chordDialog[open]").count()))
      await reading.locator("#systems .bar").nth(0).click();

    await reading.waitForSelector("#chordDialog[open]", { timeout: 10000 });

    await reading.keyboard.press("Space");
    await reading.waitForTimeout(400);

    /*  What is asserted is only that no take was armed. Whether the dialog is
        still open afterwards is not this check's business and was the wrong
        thing to pin: `showModal` focuses a control, and Space on a focused
        button activates it, so the close button taking the keypress is the
        browser behaving. Before the guard, `preventDefault` swallowed that and
        armed a take instead - so the take is the thing that tells the two
        apart. */
    const behindIt = await reading.evaluate(() =>
      document.querySelector("#armTake").getAttribute("aria-pressed"));

    check(`Space through an open dialog arms nothing (${behindIt})`, behindIt === "false");

    await reading.close();
  }

  /*  Chord practice read strictly, which is the setting a chart cannot supply.

      A chart's C7 very often means a C13, and reading it that way used to be
      the only reading there was - so somebody practising the chord in front of
      them was never told when they had played a different one. Both readings
      are on offer now and the strict one is the default, so this drives both
      and checks they differ in the one place that matters: the verdict.

      Dm7 with the 9th on top - D3 F3 C4 E4 - is the standard rootless voicing
      and a different chord from the symbol. On a page of its own, because it
      leaves a setting changed. */
  {
    const reading = await browser.newPage({ viewport: { width: 1100, height: 800 } });
    await reading.goto(`${origin}/index.html`, { waitUntil: "load" });
    await reading.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await reading.locator("#helpDialog[open]").count()) await reading.locator("#helpClose").click();

    for (const note of [50, 53, 60, 64]) {
      await reading.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await reading.waitForFunction(
      () => document.querySelectorAll('#keyboard .key[aria-pressed="true"]').length === 4,
      null, { timeout: 10000 });

    const strict = (await reading.locator("#verdict").textContent()).trim();

    check(`the symbol is read as written by default (${strict})`,
          /not Dm7 as written/.test(strict));

    await reading.locator("#readingButton").click();
    await reading.locator("#allowExtensions").check();
    await reading.waitForFunction(
      () => /reads as Dm7/.test(document.querySelector("#verdict").textContent),
      null, { timeout: 10000 });

    check(`and as a chart means it when that is asked for (${
            (await reading.locator("#verdict").textContent()).trim()})`,
          /reads as Dm7/.test(await reading.locator("#verdict").textContent()));

    await reading.close();
  }

  /*  The drill frame: the app's other question, and the one with no chart in
      it. On a page of its own because it leaves the chart frame.

      What is checked here is the whole gesture rather than the markup: enter
      the frame, be asked for a named chord in a named shape, ask for a hint,
      and have the hint read back as met. That last step is the invariant the
      engine's own tests make - every example a reading offers passes the task
      it was offered for - driven end to end through the page and the real
      wasm engine, which is the one place the two could disagree. */
  {
    const drills = await browser.newPage({ viewport: { width: 1100, height: 800 } });
    await drills.goto(`${origin}/index.html`, { waitUntil: "load" });
    await drills.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await drills.locator("#helpDialog[open]").count()) await drills.locator("#helpClose").click();

    /*  The switch is a labelled control on the chart's row, so it is held to
        the same measured promise the two panels there are: that row exists
        either way and is the same height whatever is in it, so this costs the
        chart nothing. Measured at the widths the top bar's wrap changes at. */
    for (const width of [390, 900, 1024, 1440]) {
      await drills.setViewportSize({ width, height: 800 });

      const cost = await drills.evaluate(() => {
        const row = () => Math.round(document.querySelector(".chart-bar").getBoundingClientRect().height);
        const frame = document.querySelector(".frame-switch");
        const withIt = row();

        frame.style.display = "none";
        const without = row();

        frame.style.display = "";
        return withIt - without;
      });

      check(`the frame switch costs the chart nothing at ${width}px (${cost}px)`, cost === 0);
    }

    await drills.setViewportSize({ width: 1100, height: 800 });

    const head = await drills.locator("#sheetTitle").textContent();

    await drills.locator("#frameDrills").click();
    await drills.waitForFunction(
      () => !document.querySelector("#drillSection").hidden
            && /^Play \S+ as a /.test(document.querySelector("#drillAsk").textContent),
      null, { timeout: 15000 });

    const ask = (await drills.locator("#drillAsk").textContent()).trim();

    check(`the drills ask for a chord in a shape (${ask})`, /^Play \S+ as a .+\.$/.test(ask));
    check("the chart is not in the drill frame",
          await drills.locator("#chartSheet").isHidden());
    check("the chart's own menu is not either",
          await drills.locator("#chartWrap").isHidden());
    check(`the head names the drill set (${await drills.locator("#sheetStyle").textContent()})`,
          (await drills.locator("#sheetStyle").textContent()).trim() === "Drills");

    //  Show me one - the dock's own button, which means the same thing here.
    await drills.locator("#showVoicing").click();
    await drills.waitForFunction(
      () => !document.querySelector("#drillRead").hidden, null, { timeout: 15000 });

    const hint = (await drills.locator("#drillHintText").textContent()).trim();
    const met = await drills.evaluate(
      () => document.querySelector("#drillVerdict").classList.contains("met"));

    check(`a hint is offered (${hint})`, /\S/.test(hint) && /\d|[A-G]/.test(hint));
    check(`the hint passes the drill it was offered for (${
            (await drills.locator("#drillVerdict").textContent()).trim()})`, met);

    /*  And on a chord the catalogue has an entry for, the hint says whose it
        is. The drill sets start on a ii-V-I whose Dm7 names no 9th, so the
        named voicings written for a minor chord are correctly not offered
        there - the minor 11ths set is where one fits. */
    await drills.locator("#drillButton").click();
    await drills.selectOption("#drillSet", "rootless-11ths");
    await drills.waitForFunction(
      () => /^Play \S*m11 /.test(document.querySelector("#drillAsk").textContent),
      null, { timeout: 10000 });

    await drills.locator("#showVoicing").click();
    await drills.waitForFunction(
      () => !document.querySelector("#drillHintText").hidden
            && /\S/.test(document.querySelector("#drillHintText").textContent),
      null, { timeout: 15000 });

    const credited = (await drills.locator("#drillHintText").textContent()).trim();

    check(`a catalogued hint is credited (${credited})`,
          /Rootless [AB] form/.test(credited) && /Evans|Barron|Levine/.test(credited));

    /*  The transition set, which is the same frame asking the other question:
        two chords rather than one, and nothing marked. Both settings under
        *Your hands* are hidden for it, because neither reaches the engine on
        this call and a control that does nothing is worse than one that is
        missing. */
    await drills.selectOption("#drillSet", "bebop-transitions");
    await drills.waitForFunction(
      () => /^Get from \S+ to \S+\.$/.test(document.querySelector("#drillAsk").textContent),
      null, { timeout: 10000 });

    const pairAsk = (await drills.locator("#drillAsk").textContent()).trim();

    check(`a transition set asks for a pair (${pairAsk})`,
          /^Get from \S+ to \S+\.$/.test(pairAsk));
    check("the hand and strictness settings are hidden for a pair",
          await drills.locator("#drillHandsGroup").isHidden()
            && await drills.locator("#drillLooseGroup").isHidden());
    check("the next button names what comes next",
          (await drills.locator("#drillNext").textContent()).trim() === "Next pair");

    //  Show me one, on a pair: the plainest device first, named, with its
    //  chords written out and a reason beside them.
    await drills.locator("#showVoicing").click();
    await drills.waitForFunction(
      () => !document.querySelector("#drillHintText").hidden
            && /\S/.test(document.querySelector("#drillHintText").textContent),
      null, { timeout: 15000 });

    const device = (await drills.locator("#drillHintText").textContent()).trim();

    check(`a transition is offered, named and explained (${device})`,
          /^Secondary dominant - \S+ \S+ \S+\./.test(device)
            && /Press again for another of \d+\./.test(device));

    //  Pressing again walks to the next device rather than repeating one.
    await drills.locator("#showVoicing").click();
    await drills.waitForFunction(
      (was) => document.querySelector("#drillHintText").textContent.trim() !== was,
      device, { timeout: 15000 });

    check("pressing again offers a different device",
          (await drills.locator("#drillHintText").textContent()).trim() !== device);

    /*  And a pair *is* marked now. Go to Gm7 -> Cmaj7 and play a whole G7,
        root included - so there is no collision and the device is named
        outright. The keys latch in this mode, so four clicks is one voicing. */
    await drills.locator("#drillNext").click();
    await drills.waitForFunction(
      () => /^Get from Gm7 to Cmaj7\.$/.test(document.querySelector("#drillAsk").textContent),
      null, { timeout: 10000 });

    for (const note of [55, 59, 62, 65]) {
      await drills.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await drills.waitForFunction(
      () => !document.querySelector("#drillRead").hidden
            && /\S/.test(document.querySelector("#drillVerdict").textContent),
      null, { timeout: 15000 });

    const named = (await drills.locator("#drillVerdict").textContent()).trim();

    check(`a played device is named (${named})`, named === "Secondary dominant");
    check("and the gap is counted",
          (await drills.locator("#drillPlayed").textContent()).trim() === "one chord in the gap");

    /*  The collision, which is the case worth driving in a real browser rather
        than only in C++: a bare F and B is the V and its tritone substitute at
        once, so the page has to name the function and refuse to choose. */
    await drills.locator("#clearKeys").click();

    for (const note of [53, 59]) {
      await drills.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await drills.waitForFunction(
      () => /^A dominant into /.test(document.querySelector("#drillVerdict").textContent),
      null, { timeout: 15000 });

    const shared = (await drills.locator("#drillVerdict").textContent()).trim();
    const listed = await drills.locator("#drillSaid li").count();

    check(`a rootless shell names the function, not the device (${shared})`,
          shared === "A dominant into Cmaj7");
    check(`and lists what it cannot choose between (${listed} lines)`, listed >= 3);

    /*  Nothing played is not a verdict. Clearing the keys takes the reading
        away rather than turning it into a "no" - the player has not answered,
        which is different from answering wrongly. */
    await drills.locator("#clearKeys").click();
    await drills.waitForFunction(
      () => document.querySelector("#drillRead").hidden, null, { timeout: 10000 });

    check("an empty gap shows no verdict at all",
          await drills.locator("#drillRead").isHidden());

    /*  **A progression says where you are in it.** Twelve tasks that are
        really four ii-V-Is used to read as "5 of 12", which says nothing about
        the thing being practised. The engine sends the grouping and the page
        counts from it, so the chords of the progression are named beside the
        one being asked for.  */
    await drills.selectOption("#drillSet", "rootless-ii-v-i");
    await drills.waitForFunction(
      () => /chord \d+ of \d+$/.test(document.querySelector("#drillProgress").textContent),
      null, { timeout: 10000 });

    const groupedAsk = (await drills.locator("#drillAsk").textContent()).trim();
    const groupedAt = (await drills.locator("#drillProgress").textContent()).trim();

    check(`a progression names its chords beside the one asked for (${groupedAsk})`,
          /^Play Dm7 as a .+\.  In Dm7 G7 Cmaj7\.$/.test(groupedAsk));
    check(`and says which chord of which progression (${groupedAt})`,
          /- 1 of 4, chord 1 of 3$/.test(groupedAt));

    await drills.locator("#drillNext").click();
    await drills.waitForFunction(
      () => /chord 2 of 3$/.test(document.querySelector("#drillProgress").textContent),
      null, { timeout: 10000 });

    check("and moving on moves within the progression",
          /- 1 of 4, chord 2 of 3$/.test(
            (await drills.locator("#drillProgress").textContent()).trim()));

    /*  **A drill reads the keyboard with In time armed**, which it did not.
        `applyFrame` leaves In time exactly as the player set it - a frame is
        somewhere you go and come back from - but both input handlers tested
        `transport.inTime` before they tested the frame, so every note struck
        in this frame went to the comping evaluator and the drill saw nothing
        at all. Armed here on purpose, because the bug is invisible otherwise.  */
    await drills.locator("#frameChart").click();
    await drills.waitForFunction(
      () => !document.querySelector("#chartSheet").hidden, null, { timeout: 10000 });
    await drills.locator("#playLive").click();
    await drills.locator("#frameDrills").click();
    await drills.waitForFunction(
      () => !document.querySelector("#drillSection").hidden, null, { timeout: 10000 });

    //  The picker is a popover and `applyFrame` closes it on the way out, so
    //  it has to be opened again before the set can be chosen.
    await drills.locator("#drillButton").click();
    await drills.selectOption("#drillSet", "rootless-11ths");
    await drills.waitForFunction(
      () => /^Play \S*m11 /.test(document.querySelector("#drillAsk").textContent),
      null, { timeout: 10000 });

    for (const note of [58, 62, 65, 69]) {
      await drills.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await drills.waitForFunction(
      () => !document.querySelector("#drillRead").hidden
            && /\S/.test(document.querySelector("#drillVerdict").textContent),
      null, { timeout: 15000 });

    check("a voicing drill is read with In time armed",
          /\S/.test((await drills.locator("#drillVerdict").textContent()).trim()));

    //  And a scale run too, which is the path that has no latch to fall back on.
    await drills.locator("#clearKeys").click();
    await drills.selectOption("#drillSet", "modes-of-major");
    await drills.waitForFunction(
      () => /^Play C Ionian, ascending\.$/.test(document.querySelector("#drillAsk").textContent),
      null, { timeout: 10000 });

    for (const note of [60, 62, 64, 65, 67, 69, 71]) {
      await drills.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await drills.waitForFunction(
      () => /^That is C Ionian\.$/.test(document.querySelector("#drillVerdict").textContent),
      null, { timeout: 15000 });

    check("and so is a scale run",
          (await drills.locator("#drillVerdict").textContent()).trim() === "That is C Ionian.");

    //  Back to Static, so nothing below inherits a clock it did not ask for.
    await drills.locator("#frameChart").click();
    await drills.waitForFunction(
      () => !document.querySelector("#chartSheet").hidden, null, { timeout: 10000 });
    await drills.locator("#playStatic").click();
    await drills.locator("#frameDrills").click();
    await drills.waitForFunction(
      () => !document.querySelector("#drillSection").hidden, null, { timeout: 10000 });
    await drills.locator("#drillButton").click();
    await drills.locator("#clearKeys").click();

    /*  The scale sets, which are the third question the same frame asks - and
        the one worth driving in a real browser rather than only in C++,
        because the run is a *sequence* and nothing the page already kept
        could hold one. `state.heldNotes` is sorted on every note and
        `midi.chord` is reset on release, so this is the check that the run
        buffer is actually accumulating in strike order.  */
    await drills.selectOption("#drillSet", "modes-of-major");
    await drills.waitForFunction(
      () => /^Play \S+ \S+, ascending\.$/.test(document.querySelector("#drillAsk").textContent),
      null, { timeout: 10000 });

    const scaleAsk = (await drills.locator("#drillAsk").textContent()).trim();

    check(`a scale set asks for a scale and says which way (${scaleAsk})`,
          /^Play C Ionian, ascending\.$/.test(scaleAsk));
    check("the hand and strictness settings are hidden for a scale",
          await drills.locator("#drillHandsGroup").isHidden()
            && await drills.locator("#drillLooseGroup").isHidden());
    check("the next button names what comes next",
          (await drills.locator("#drillNext").textContent()).trim() === "Next scale");

    /*  **The mode case, in the browser.** C major's own notes pass C Ionian;
        the same seven pitch classes starting on D do not, because D Dorian is
        a different scale with the same mask. This is the design's whole claim
        and the keyboard is where it has to hold.  */
    for (const note of [60, 62, 64, 65, 67, 69, 71]) {
      await drills.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await drills.waitForFunction(
      () => !document.querySelector("#drillRead").hidden
            && /^That is /.test(document.querySelector("#drillVerdict").textContent),
      null, { timeout: 15000 });

    const ionian = (await drills.locator("#drillVerdict").textContent()).trim();

    check(`a scale played in order is named (${ionian})`, ionian === "That is C Ionian.");
    check("and the run is shown in the order it was struck",
          (await drills.locator("#drillPlayed").textContent()).trim()
            === "C4 D4 E4 F4 G4 A4 B4");

    //  Clear means clear the run: nothing is held, so without it a diverged
    //  run could only be escaped by leaving the task.
    await drills.locator("#clearKeys").click();
    await drills.waitForFunction(
      () => document.querySelector("#drillRead").hidden, null, { timeout: 10000 });

    check("clearing takes the run and the reading away",
          await drills.locator("#drillRead").isHidden());

    /*  The same seven notes from the wrong one. The very first note is already
        not where C Ionian starts, and the tonic is the only thing separating
        one mode from another - so the app says that at once rather than after
        six more notes.  */
    for (const note of [62, 64, 65, 67]) {
      await drills.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await drills.waitForFunction(
      () => /starts on /.test(document.querySelector("#drillVerdict").textContent),
      null, { timeout: 15000 });

    const wrongMode = (await drills.locator("#drillVerdict").textContent()).trim();

    check(`starting on the wrong note is named at once (${wrongMode})`,
          /^C Ionian starts on C, not D\.$/.test(wrongMode));
    check("and it is not marked as played",
          !(await drills.locator("#drillVerdict").evaluate((n) => n.classList.contains("met"))));

    /*  **Diverged, keep going.** The run is not dead: play the rest of C Ionian
        correctly after the wrong start and it reaches the end of the shape -
        which the app says - but the tick is withheld, because the right notes
        and one other is not the scale. This is the whole affordance in one
        gesture, and the two halves of it are asserted separately.  */
    await drills.locator("#clearKeys").click();

    for (const note of [62, 60, 62, 64, 65, 67, 69, 71]) {
      await drills.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await drills.waitForFunction(
      () => /^All of it, but /.test(document.querySelector("#drillVerdict").textContent),
      null, { timeout: 15000 });

    const kept = (await drills.locator("#drillVerdict").textContent()).trim();

    /*  D *is* in C Ionian - it was played first, not wrongly - so the sentence
        has to say that rather than "D is not C Ionian", which is what the first
        draft said. A note in the scale and a note outside it are different
        mistakes. */
    check(`a slipped run still reaches the end (${kept})`,
          /^All of it, but C Ionian starts on C, not D\. Again\?$/.test(kept));
    check("but reaching the end with a slip is not a pass",
          !(await drills.locator("#drillVerdict").evaluate((n) => n.classList.contains("met"))));

    //  And the note that was not wanted is marked in the run, not just counted.
    const marked = await drills.locator("#drillPlayed .slip").allTextContents();

    check(`the slipped note is marked in the run (${JSON.stringify(marked)})`,
          marked.length === 1 && marked[0] === "D4");

    //  A clean run of the same scale does get the tick, so the check above is
    //  about the slip rather than about the verdict never saying yes.
    await drills.locator("#clearKeys").click();

    for (const note of [60, 62, 64, 65, 67, 69, 71]) {
      await drills.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await drills.waitForFunction(
      () => document.querySelector("#drillVerdict").classList.contains("met"),
      null, { timeout: 15000 });

    check("a clean run is the one that passes",
          (await drills.locator("#drillVerdict").textContent()).trim() === "That is C Ionian."
            && (await drills.locator("#drillPlayed .slip").count()) === 0);

    /*  **Spelled by the scale, not by a default accidental.** Raise the 4th of
        C Ionian and the sentence has to call it F# - the note is named against
        the F the cycle wanted, where a bare pitch class spelled flat would say
        Gb and read as a different degree entirely. The run readout has to
        agree with the sentence above it, which is why the engine sends each
        scale note beside the pitch class it belongs to.  */
    await drills.locator("#clearKeys").click();

    for (const note of [60, 62, 64, 66]) {
      await drills.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await drills.waitForFunction(
      () => /is not in C Ionian/.test(document.querySelector("#drillVerdict").textContent),
      null, { timeout: 15000 });

    const spelled = (await drills.locator("#drillVerdict").textContent()).trim();

    check(`a raised 4th is spelled against the degree it displaced (${spelled})`,
          /^F# is not in C Ionian - F comes next\. 3 of 7\.$/.test(spelled));

    const spelledRun = (await drills.locator("#drillPlayed").textContent()).trim();

    check(`and the run agrees with it (${spelledRun})`, spelledRun === "C4 D4 E4 F#4");
    check("with the note that is not in the scale marked",
          (await drills.locator("#drillPlayed .slip").allTextContents()).join() === "F#4");

        /*  Octave-blind: the same pitch classes an octave down still pass. An
        octave and not two, because the keyboard is drawn C3 to C5 by default
        and `ensureNotesVisible` widens it for notes the *page* puts there, not
        for a key a test wants to click - C2 simply is not in the document.  */
    await drills.locator("#clearKeys").click();

    for (const note of [48, 50, 52, 53, 55, 57, 59]) {
      await drills.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await drills.waitForFunction(
      () => /^That is C Ionian\.$/.test(document.querySelector("#drillVerdict").textContent),
      null, { timeout: 15000 });

    check("the octave it is played in does not matter",
          (await drills.locator("#drillVerdict").textContent()).trim() === "That is C Ionian.");

    /*  Show me one, on a scale: named, its notes written out, and lit on the
        keys as a shape.

        **What is not checked here is that the notes sounded one after
        another.** The oscillator hook is installed on the other page object in
        this file, before its own `goto`, and this block makes its own page -
        so asserting the ladder would mean a second copy of that harness for
        one presentation detail. The shape being lit is the substantive half
        and it is the half a player sees.  */
    await drills.locator("#clearKeys").click();
    await drills.locator("#showVoicing").click();
    await drills.waitForFunction(
      () => !document.querySelector("#drillHintText").hidden
            && /\S/.test(document.querySelector("#drillHintText").textContent),
      null, { timeout: 15000 });

    const shownScale = (await drills.locator("#drillHintText").textContent()).trim();

    check(`a scale is offered and spelled (${shownScale})`,
          /^C Ionian - C D E F G A B\.$/.test(shownScale));

    const lit = await drills.evaluate(
      () => document.querySelectorAll('.key[aria-pressed="true"]').length);

    check(`the whole scale is lit on the keys (${lit} keys)`, lit === 7);

    /*  And the chord-prompted set, which is the other skill: any scale that
        fits counts, and the page names the one that came out. Two notes in it
        cannot know yet, which is the narrowing being visible.  */
    await drills.selectOption("#drillSet", "scale-for-the-chord");
    await drills.waitForFunction(
      () => /^Play a scale that fits /.test(document.querySelector("#drillAsk").textContent),
      null, { timeout: 10000 });

    const chordAsk = (await drills.locator("#drillAsk").textContent()).trim();

    check(`a chord-prompted set asks for a scale that fits (${chordAsk})`,
          /^Play a scale that fits Dm7, ascending\.$/.test(chordAsk));

    for (const note of [62, 64]) {
      await drills.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await drills.waitForFunction(
      () => /scales it could be\.$/.test(document.querySelector("#drillVerdict").textContent),
      null, { timeout: 15000 });

    const narrowing = (await drills.locator("#drillVerdict").textContent()).trim();
    const candidates = await drills.locator("#drillSaid li").count();

    check(`two notes in, it says what it cannot know yet (${narrowing})`,
          /^2 notes in, and still \d+ scales it could be\.$/.test(narrowing));
    check(`and names what is still standing (${candidates} lines)`, candidates >= 2);

    //  Back to a voicing set, so the checks below run on the kind of task they
    //  were written for.
    await drills.selectOption("#drillSet", "rootless-11ths");
    await drills.waitForFunction(
      () => /^Play \S*m11 /.test(document.querySelector("#drillAsk").textContent),
      null, { timeout: 10000 });

    check("the hand settings come back for a voicing set",
          !(await drills.locator("#drillHandsGroup").isHidden()));

    //  Next means a different chord, and the hand that answered the last one
    //  is not an answer to this one. The text is read *before* the click, or
    //  the thing being waited for is the value already there.
    const before = await drills.locator("#drillProgress").textContent();

    await drills.locator("#drillNext").click();
    await drills.waitForFunction(
      (was) => document.querySelector("#drillProgress").textContent !== was,
      before, { timeout: 10000 });

    check("the next task clears the keys",
          await drills.evaluate(() => document.querySelectorAll(".key[aria-pressed=\"true\"]").length === 0));

    //  And back: a frame is somewhere you go and come back from.
    await drills.locator("#frameChart").click();
    await drills.waitForFunction(
      () => !document.querySelector("#chartSheet").hidden, null, { timeout: 10000 });

    check(`the chart's head comes back (${await drills.locator("#sheetTitle").textContent()})`,
          (await drills.locator("#sheetTitle").textContent()) === head);
    check("and the chart with it",
          (await drills.locator("#systems .bar").count()) > 0);

    /*  **A spotted substitution names every chord the notes spell.** The panel
        had no browser coverage at all, and this is the branch that only fires
        on a tie - the least likely to be noticed if it broke.

        Eb G Bb Db over a C7 bar heading for Fmaj7 is the backdoor dominant and
        the leading-tone diminished at once. The engine used to pick one
        silently by whichever rule came first; both have to appear. */
    await drills.locator("#chartButton").click();
    await drills.locator("#editToggle").click();
    await drills.fill("#progression", "| C7 | Fmaj7 |");
    await drills.dispatchEvent("#progression", "input");

    /*  Waits on the **chord text**, not on a bar count: the sheet pads to a
        full system, so a two-chord progression draws four bars and a count of
        two never arrives. The block above does it this way for the same
        reason. */
    await drills.waitForFunction(
      () => {
        const chords = [...document.querySelectorAll("#systems .chord")]
          .map((c) => c.textContent.trim());
        return chords.length === 2 && chords[0] === "C7";
      },
      null, { timeout: 10000 });

    /*  `#editToggle` lives inside the chart panel and closes it, so clicking
        `#chartButton` again would *re*-open it - and an open panel sits over
        the chart and swallows the click on the bar. Closed only if open. */
    if (await drills.locator("#chartPanel").isVisible()) {
      await drills.locator("#chartButton").click();
    }

    await drills.locator("#systems .bar").first().click();
    if (await drills.locator("#chordDialog[open]").count()) await drills.locator("#dialogClose").click();

    for (const note of [51, 55, 58, 61]) {
      await drills.locator(`#keyboard .key[data-note="${note}"]`).click();
    }

    await drills.waitForFunction(
      () => !document.querySelector("#spotted").hidden
            && /\S/.test(document.querySelector("#spottedText").textContent),
      null, { timeout: 15000 });

    const spotted = (await drills.locator("#spottedText").textContent()).trim();

    check(`a substitution is spotted (${spotted.slice(0, 80)})`, /That is \S/.test(spotted));
    check("and both chords the notes spell are named",
          /also/.test(spotted) && /bass tells them apart/.test(spotted));

    await drills.close();
  }

  /*  A bar carrying two chords, which the page now sends whole: `| C6 A7 |` is
      the last bar of a thousand standards, and a take told only `C6` reads the
      notes from beat three on against the wrong chord.

      What is checked here is only that the chart draws it, which is less than
      was wanted. Playing a note over such a bar and asserting which chord it
      was read against needs a key press, and a key press in an own-page block
      times out on Playwright's actionability check while the identical press
      works on the shared page - reproduced on a page that does nothing but
      load and switch to solo, so it is this suite rather than anything here.
      Written up in `docs/HANDOFF.md`.

      What does cover the rest: `EngineApiTests` drives the grammar end to end,
      including a note on beat three reading against the bar's second chord,
      and `web/unit-test.mjs` covers the running total this page does to build
      the text. The gap is the glue between them, which is three lines.

      On a page of its own because it rewrites the chart. */
  {
    const turnaround = await browser.newPage({ viewport: { width: 1100, height: 800 } });
    await turnaround.goto(`${origin}/index.html`, { waitUntil: "load" });
    await turnaround.waitForSelector("#engineStatus[data-state='ready']", { timeout: 60000 });
    if (await turnaround.locator("#helpDialog[open]").count()) await turnaround.locator("#helpClose").click();

    await turnaround.locator("#chartButton").click();
    await turnaround.locator("#editToggle").click();
    await turnaround.fill("#progression", "| C6 A7 | Dm7 G7 |");
    await turnaround.dispatchEvent("#progression", "input");
    await turnaround.waitForFunction(
      () => document.querySelectorAll("#systems .chord").length === 4, null, { timeout: 10000 });

    check(`a bar of two chords is drawn as two (${
            (await turnaround.locator("#systems .chord").allInnerTexts()).join(" ")})`,
          (await turnaround.locator("#systems .chord").count()) === 4);

    await turnaround.close();
  }
} catch (error) {
  check(`no exception (${error.message.split("\n")[0]})`, false);
} finally {
  check("the page reported nothing broken", complaints.length === 0);
  console.log(checks.join("\n"));
  complaints.slice(0, 10).forEach((c) => console.log(`     ${c}`));

  await browser.close();
  server.close();
}

console.log(process.exitCode ? "\nsmoke test FAILED" : "\nsmoke test passed");

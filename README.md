<div align="center">

<img src="assets/logo.png" alt="Bandoneón Studio logo" width="120">

# Bandoneón Studio

**Learn the Argentine bandoneon on your computer.**
See both keyboards opening and closing, follow a score button by button, and practise with lessons, scales, chords and games.

![Windows 10/11](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4?logo=windows&logoColor=white)
![Made with Blood](https://img.shields.io/badge/made%20with-Blood-c2410c)
![142 voices](https://img.shields.io/badge/bandone%C3%B3n-142%20voces-f7d21a)
![Lessons](https://img.shields.io/badge/lecciones-21-0064be)
[![MIT License](https://img.shields.io/badge/license-MIT-3da639)](LICENSE)

<img src="assets/screenshots/partitura.png" alt="Score mode: both keyboards with the buttons coloured by octave, the bellows banner and the bar strip with the suggested bellows direction for each bar" width="820">

### [⬇ Download for Windows](https://github.com/luciopablogutierrez/bandoneon-studio/releases/latest/download/BandoneonStudio-portable.zip)

Free and open source. Nothing to compile, and it never goes online.

[What it does](#what-it-does) · [Download](#download) · [Exercises](#exercises) · [Accessibility](#appearance-and-accessibility) · [Build it yourself](#building-from-source) · [Credits](#credits)

</div>

---

## What it does

### 🎹 Teclado: get to know the instrument

Both hands as you see them while you play: the **left hand** (33 buttons, bass and chords) and the **right hand** (38 buttons, the melody).

- Each button shows its note for the current bellows direction, coloured by octave like the classic charts: 2 violet, 3 orange, 4 green, 5 pink, 6 blue.
- Click a button to hear it. Switch between **Abriendo** ⊓ and **Cerrando** ⊔ with a click or the space bar.
- On the buttons you can show the note, the note with its octave, the historical button number, or nothing at all, to memorize.
- Two systems: the Argentine **142** and the German **144-voice Einheitsbandonion** (37 + 35 buttons). Lessons, fingerings and chord shapes stay those of the 142.
- **Play from your computer keyboard**: each button shows its key, Space turns the bellows and Enter changes hands.
- **Play from a MIDI keyboard** (or a MIDI bandoneon): pick it under *Teclado MIDI*. Each note sounds as hard as you strike it and lights up the button that gives it, with the current bellows when it can. It also answers the quiz and the wait-mode practice. *So far tested with simulated MIDI messages only, not with a real device.*
- The **Afinador** (tuner) listens through the microphone: it shows the note, how many cents it is off A = 440 or 442, and which buttons have that note.

#### The keyboard map

A piano under the two hands. Pick a **note**, a **chord** (seven qualities on any root) or one of the **17 scales**, and every button that gives it lights up in both hands: opening, closing or both at once. With both, each button shows its opening note on top and its closing note below. A list tells you which hand and bellows, with the 142 button number, and clicking a button afterwards moves the map to its note.

<p align="center">
<img src="assets/screenshots/mapa.png" alt="The keyboard map: middle C chosen on the piano, and the four buttons that give it lit in both hands, opening and closing" width="820">
</p>

### 🎼 Partitura: play real scores

Open a `.musicxml`, `.xml` or compressed `.mxl` file, from the button or by dropping it onto the window. The last five stay one click away.

- The top staff goes to the right hand and the bottom one to the left. While it plays, the buttons light up and the next ones are marked.
- **Bellows**: bow marks in the score set the direction. Without them, the app suggests one per bar so the fewest notes are missing, and you can flip any bar.
- **Practice tools**: speed from 30 to 150 %, metronome, a loop over a few bars, one hand while the app plays the other, and **wait mode**, which stops until you press the right buttons (with the mouse or through the microphone).
- Repeats and first and second endings are expanded.
- The score is engraved by **Verovio**, page by page, with the bar being played tinted and a cursor at the playing spot. Pages turn by themselves and a click on any bar jumps there. (Without the engraver DLLs the app falls back to its own simple staff.)

### 📚 Ejercicios: five ways to practise

Described [below](#exercises).

### 🧭 Getting around

- **Alt+1**, **Alt+2** and **Alt+3** open Teclado, Partitura and Ejercicios from anywhere; **Alt+T** switches between light and dark.
- **Moving down the page**: the mouse wheel, the scroll bar on the right (click anywhere on it to jump there), the **↑** and **↓** arrows, **Page Up** / **Page Down**, and **Home** / **End** for the top and the bottom.
- **Tab** goes through every control, and the page follows it, so you never lose the focus below the edge of the window.
- Every card has an **Ocultar** button that folds it down to its title, and **Mostrar** opens it again: the two hands, the keyboard map, *Explorá el teclado*, the tuner, Apariencia and the main Partitura or Ejercicios card. The app remembers which ones you folded.
- When an exercise uses only one hand, the other one fades and says *No se usa en este ejercicio*.
- The two hands always take the same space side by side, and the score, the piano of the map and the bar strip are centred in their cards. On long scores the bar strip wraps onto several rows, so every bar number stays readable.

---

## Download

### Windows

1. Download [`BandoneonStudio-portable.zip`](https://github.com/luciopablogutierrez/bandoneon-studio/releases/latest/download/BandoneonStudio-portable.zip) from the [latest release](https://github.com/luciopablogutierrez/bandoneon-studio/releases/latest).
2. Unzip it anywhere and open `bandoneon-studio.exe`.
3. Optional: to add it to the Start menu, right-click `install.ps1` > **Run with PowerShell**. No administrator rights needed, and `uninstall.ps1` removes it.

It runs on 64-bit Windows 10 and 11.

> [!NOTE]
> The exe is not signed, so Windows SmartScreen may warn you the first time. Click **More info** > **Run anyway**.

### Mac

There is no ready-made Mac download yet, and the Mac version has not been tested on a real Mac. If something fails, please [open an issue](https://github.com/luciopablogutierrez/bandoneon-studio/issues).

On a Mac with Apple Silicon (M1 or later) and macOS 15 or later, you can build it yourself with one command:

1. Install Xcode's command line tools (`xcode-select --install`), [cmake](https://cmake.org/download/) and [Blood](https://github.com/anomalyco/blood) 0.0.26.
2. Download this repository (green **Code** button > **Download ZIP**), unzip it, open Terminal in that folder and run `sh tools/package_mac.sh`.
3. Open `dist/BandoneonStudio-macOS-arm64.dmg` and drag **Bandoneon Studio** onto **Applications**.

> [!NOTE]
> The app is not signed with an Apple developer certificate, so the first time macOS will say it cannot check it. Go to **System Settings > Privacy & Security**, scroll down and click **Open Anyway**.

Intel Macs are not supported. macOS asks for permission the first time you turn on the microphone. Dropping a score on the window works only on Windows for now; use **Abrir partitura…** instead.

### Languages

🇦🇷 Spanish · 🇬🇧 English · 🇫🇷 French · 🇩🇪 German · 🇨🇳 Chinese · 🇯🇵 Japanese

The button next to the tuning switches language, and the app remembers your choice. English, French and German use each language's own music terms (for example *auf Zug* and *auf Druck* for the bellows in German). The Chinese and Japanese translations have not yet been reviewed by a native speaker. Note names on the buttons stay in Do Re Mi or C D E, whichever you choose.

---

## Exercises

| | |
|---|---|
| **Lecciones** | 21 lessons in order, from the buttons that sound the same both ways to the chromatic scale. |
| **Escalas** | 17 scales in all 12 keys, for either hand. |
| **Acordes** | 11 progressions for the left hand, with two accompaniments. |
| **Armonía** | The circle of fifths: each key's scale, degrees, functions and cadences. |
| **Juego de botones** | Two games to learn where every note is. |

<details>
<summary><b>More about each exercise</b></summary>

**Lecciones.** C major opening and closing with each hand, intervals from C, Estrellita, Ode to Joy, Happy Birthday, Silent Night, first chords (Dm and A7), the small circle, Felicia, La cumparsita, A harmonic minor, G major and D harmonic minor, plus three bellows technique lessons: changing the bellows on a held note, marcato in four, and the arrastre. Each lesson has a goal, a tip and, where the method sets it, the bellows direction for each bar. The fingers for C major come from the *Teclado Bando* charts.

**Escalas.** Four families: major and minor (natural, harmonic, and melodic, which comes down as the natural minor); the modes (Dorian, Phrygian, Lydian, Mixolydian, Locrian and Phrygian dominant); pentatonic and blues; and symmetric (chromatic, whole tone and both diminished). One or two octaves, opening, closing or changing when needed. The notes match those of Bajo Studio.

**Acordes.** From the Dm–A7 pair to the harmonies of public-domain tangos (Felicia, Don Juan, El porteñito, Derecho viejo, El choclo, La cumparsita), the II–V–I in D minor, the Andalusian cadence and the small circle. Major and minor chords use the recommended positions from the charts. Two accompaniments: marcato in four, and bass and chord.

**Armonía.** Pick a key on the circle of fifths and a mode (major, natural minor, harmonic minor). The app spells the scale, shows its relative key and the seventh chord on each degree, coloured by function (tonic, subdominant, dominant). Tap a chord to hear it and see it on the left hand. Eight typical cadences play in any key (major and minor II–V–I, small circle, Andalusian, circular, chromatic IV–#IV°–V–I, bVII–I and chained dominants), and a short study order suggests which keys to take on first.

**Juego de botones.** *Which note is it?* (a button lights up and you name it) and *where is it?* (the app names a note and you find the button), for either hand, at three levels: natural notes, all notes, and both bellows directions. It keeps your best streak.

</details>

<p align="center">
<img src="assets/screenshots/armonia.png" alt="Harmony: key and mode selectors, the scale spelled out and the seventh chords on each degree coloured by function" width="400">
<img src="assets/screenshots/acordes.png" alt="Chords: the left hand with the progressions list and the accompaniment selector" width="400">
</p>

**Listening to you.** With wait mode and the microphone, the app hears single notes and the notes of a left-hand chord, and it tells you when you pressed the right button with the bellows the wrong way round. It counts the mistakes in each bar, lists the bars with the most and drills the worst one slowly.

**Your progress.** The streak of days in a row, minutes today and this week, and the last seven days as small bars, on the Ejercicios tab.

**And also:** a tip card with practice advice, note names as Do Re Mi or C D E, a reed synth with two reeds an octave apart plus the air of the bellows and the clack of the button, a higher metronome click on the bars where the bellows turns, tuning in A = 440 or A = 442, and volume control. Your preferences are saved in `%APPDATA%\BandoneonStudio\prefs.json`.

---

## Appearance and accessibility

Open **Apariencia** in the top bar to choose:

- the **theme**: Claro, Oscuro, or Automático, which follows Windows or macOS;
- the **text size**, from 75 % to 200 %, with **A−** and **A+**;
- **Contraste alto** (high contrast);
- the **animations**: as the system asks, reduced or full.

**Alt+T** switches between light and dark from any screen. Your choices are saved and the theme is applied before the first frame. Every colour comes from a palette of named roles in `tokens.blood`, so no widget paints a fixed colour.

<p align="center">
<img src="assets/screenshots/oscuro.png" alt="The Teclado tab in the dark theme, with the octave colours on both hands and the keyboard map below" width="820">
</p>

<details>
<summary><b>WCAG 2.1 AA checklist</b> (a box is ticked only when a test or a render checks it)</summary>

- [x] Normal text is at least 4.5:1 on every background it sits on, in all four palettes (light, dark, and both in high contrast). `a11y.blood` measures each pair with the WCAG relative-luminance formula on every `blood test`.
- [x] High contrast reaches 7:1 (AAA) for text, and edges and rules are at least 3:1.
- [x] The octave stickers and the harmony chips keep readable text in the dark theme: the key label picks whichever text colour has more contrast on its fill.
- [x] State is never told by colour alone. The bellows pill shows ⊓/⊔ and the word, right and wrong buttons show ✓ and ✗, and automatic modes say in words what they follow.
- [x] Text scales from 0.75 to 2.0. Checked in renders of the Teclado tab at 100, 150 and 200 % (the other tabs only at 100 %): the top bar splits into two rows, the tuner moves below, and the charts keep their size while the note names grow up to 125 %.
- [x] The theme, the text size, high contrast and the motion choice survive a restart (test with an in-memory file system).
- [x] Reduced motion: the app reads Windows' *Animation effects* setting, and the choice can be forced either way.
- [x] Every control can be reached with Tab and says what it is. `ui_tests.blood` drives the real interface headless: the top bar, the theme and motion choices (radio buttons with their checked state), high contrast (a switch), A− and A+, volume and language each announce a name and a role. Each bandoneon button says its hand, its note opening and closing, and what it shows now (playing, right, wrong, marked on the map). The piano keys of the map are buttons too. In the find-the-button game a hidden button says only its hand and number.
- [x] Alt+T, Alt+1/2/3 and Space checked through the interface's own key handling (a headless tape, not a real keyboard).
- [x] Each card's Ocultar / Mostrar button names the card it folds ("Ocultar Mano izquierda"), and a folded hand takes its buttons out of the Tab order.
- [x] The Apariencia controls are the app's own, so they follow the text size and the palette (checked in renders at 100 and 150 %).
- [ ] Keyboard focus: pkg/ui draws the focus state itself (a pressed fill on the focused control). Its outline width cannot be set from the app, so a 3 px outline is not guaranteed.
- [x] Tab reaches the whole page: when the focus goes below or above the window, the page scrolls to it (pkg/ui does this only for text fields, so the app does it in `page_scroll`). A headless test tabs from the top down to the map's piano with no wheel at all.
- [x] Page Up, Page Down, Home, End and the arrows move the page (headless test).
- [ ] Not yet tried with a screen reader (NVDA, Narrator, VoiceOver), nor with real key presses on a keyboard.
- [ ] The macOS side (dark mode and *Reduce motion* through CFPreferences) is written but not yet run on a Mac.

</details>

---

## Example scores

Two scores to try, in the `ejemplos` folder:

- **`estrellita.musicxml`**: a two-staff arrangement of the traditional tune.
- **`el_choclo_villoldo.musicxml`**: the melody of *El choclo* (1903) by Ángel Villoldo (1861–1919), in G minor. Transcription by MuseScore user latourprendgarde, released under CC0 1.0 ([source](https://musescore.com/user/17725/scores/872771)), rebuilt from the note data of the [PDMX](https://huggingface.co/datasets/openmusic/pdmx) dataset (Long, Novack, Berg-Kirkpatrick and McAuley, CC BY 4.0). Slurs, dynamics and chord symbols were lost in that dataset, and the repeats are written out.

---

## Building from source

Bandoneón Studio is written in [Blood](https://github.com/anomalyco/blood), a language that compiles to native code. It uses Blood's interface library `pkg/ui`, which draws with Direct3D 12 on Windows.

**You will need** 64-bit Windows 10 or 11, [Blood](https://github.com/anomalyco/blood) 0.0.26 or later, LLVM with `clang` (`winget install LLVM.LLVM`) and Visual Studio Build Tools with "Desktop development with C++" and the Windows SDK. Then:

```powershell
git clone https://github.com/luciopablogutierrez/bandoneon-studio.git
cd bandoneon-studio
blood test
powershell -ExecutionPolicy Bypass -File tools\build.ps1
.\bandoneon-studio.exe
```

**Engraved score.** Run `powershell -ExecutionPolicy Bypass -File tools\build_score_engine.ps1` once. It fetches Verovio 6.5.0 and lunasvg 3.5.0 from GitHub, builds them and puts `bandoscore.dll`, `verovio.dll` and `score\` next to the exe (it also needs git and Python).

**Portable zip.** `tools\package.ps1` builds it in `dist\`.

### On macOS

`audio_mac.c` is the macOS side of the native code: sound and microphone through AudioQueue, MIDI through CoreMIDI, and the system's Open dialog. The synth, the recorded sound and the engraver are shared with Windows in `bando_core.h`.

On a Mac with Apple Silicon and macOS 15 or later, with Xcode's command line tools, git, cmake and Blood 0.0.26, run `sh tools/package_mac.sh`. It builds Verovio and lunasvg, the program, `Bandoneon Studio.app` and `dist/BandoneonStudio-macOS-arm64.dmg`. The workflow `.github/workflows/macos.yml` can do the same on a GitHub Mac and attach the disk image to a release.

<details>
<summary><b>Code map</b></summary>

| File | What it holds |
|---|---|
| `layout_data.blood`, `layout_data_144.blood`, `layout.blood` | The 142 and 144 voices: position, opening and closing note of every button, the 142's historical numbers and C major fingers, and which computer key plays each button. |
| `score.blood` | MusicXML reader (partwise, ties, chords, grace notes, repeats, endings, bowings, tempo) and `.mxl` unzipping. |
| `timeline.blood` | The playing order, the timeline of notes per hand and the suggested bellows. |
| `lessons.blood`, `exercises.blood`, `harmony.blood` | Lessons, scales, chord voicings, progressions, the quiz, degrees, functions and cadences. |
| `notation.blood` | The grand staff: spelling, bars and the cursor position. |
| `progress.blood` | The practice log: minutes per day, streak, hardest bar. |
| `pitch.blood` | Pitch detection for the microphone (YIN) and chord notes (Goertzel on harmonics 3 to 6). |
| `map.blood` | The note map: which buttons give a note, or the notes of a chord or scale, per hand and bellows. |
| `midi.blood` | MIDI input: unpacks the note events the native side queues, the strength-to-volume curve and the button for each note. The native side uses winmm on Windows and CoreMIDI on macOS. |
| `tokens.blood`, `theme.blood`, `a11y.blood` | Appearance: the four palettes of named colour roles and the text sizes; light, dark and automatic themes with the `Look` service that asks the system (mocked in tests); the WCAG contrast check and the tests that measure every palette. |
| `i18n.blood`, `i18n_data.blood` | The six languages: `t`, `tf` and `tl` look each Spanish text up in the catalog. `i18n_data.blood` is generated: edit `i18n/strings.tsv` and run `python tools/i18n.py build` (`extract` adds new texts from the code first). |
| `bando_core.h`, `audio_win.c`, `audio_mac.c` | Native code through ffi: the shared synth, SoundFont player, click and engraver loader, plus the Windows and macOS sound devices, microphone, MIDI input, clock and Open dialog. |
| `engrave.blood`, `score_engine/bandoscore.cpp` | The engraved score: Verovio lays out the pages, lunasvg turns them into pixels, and the app tracks which page and bar to show. `tools/build_score_engine.ps1` builds `bandoscore.dll` and `verovio.dll`. |
| `main.blood` | The interface. |
| `ui_tests.blood` | Headless interface tests: keys, Tab order and what each control announces. |

</details>

---

## Credits

- **Button positions** from the keyboard grids of [nicokaiser/bandoneon](https://github.com/nicokaiser/bandoneon) (MIT). The notes of all 71 buttons match nicokaiser, the chart by Omar Caccia and *Teclado Bando*.
- **The recorded sound** is the SoundFont "Bandoneon version 2" by Jörg Bleymehl (2016, a 1930 ELA bandoneon), played with [TinySoundFont](https://github.com/schellingb/TinySoundFont) (MIT). The button next to the language switches to the reed synth.
- **The score** is engraved by [Verovio](https://github.com/rism-digital/verovio) (LGPL-3.0, shipped as a separate `verovio.dll`) and rasterised by [lunasvg](https://github.com/sammycage/lunasvg) (MIT).
- **Historical numbering, fingering and chord positions** from *Teclado Bando* by Mauro Segura Herrera.
- **Lesson order and pedagogy** inspired by the methods of Satorre and Madrigal. Only public-domain melodies are included; tango progressions are chord changes, not the written scores.

## License and legal

[MIT](LICENSE). See also the [legal notice](LEGAL.md), the [privacy policy](PRIVACY.md) (the app collects nothing and never goes online) and the [third-party notices](THIRD-PARTY-NOTICES.md).

---

<div align="center">

Hecho con ♥ y un bandoneón <img src="assets/logo.png" alt="" width="20" align="center"> por **Lucio Gutierrez** @luciopabloguti & **Diego Douineau** @diego.doui

</div>

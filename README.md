<div align="center">

<img src="assets/logo.png" alt="Bandoneón Studio logo" width="128">

# Bandoneón Studio

A desktop app for learning the Argentine bandoneon. It shows both keyboards of a 142-voice Rheinische instrument with the bellows opening and closing, reads MusicXML scores in real time and lights up the buttons to press, and teaches with lessons, scales, chords, harmony and a button game.

![Windows 10/11](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4?logo=windows&logoColor=white)
![Made with Blood](https://img.shields.io/badge/made%20with-Blood-c2410c)
![142 voices](https://img.shields.io/badge/bandone%C3%B3n-142%20voces-f7d21a)
![Lessons](https://img.shields.io/badge/lecciones-18-0064be)
[![MIT License](https://img.shields.io/badge/license-MIT-3da639)](LICENSE)

<img src="assets/screenshots/partitura.png" alt="Score mode: both keyboards with the buttons coloured by octave, the bellows banner and the bar strip with the suggested bellows direction for each bar" width="820">

**[⬇ Download for Windows](https://github.com/luciopablogutierrez/bandoneon-studio/releases/latest/download/BandoneonStudio-portable.zip)** · no compiling needed

</div>

## Download

1. Download [`BandoneonStudio-portable.zip`](https://github.com/luciopablogutierrez/bandoneon-studio/releases/latest/download/BandoneonStudio-portable.zip) from the [latest release](https://github.com/luciopablogutierrez/bandoneon-studio/releases/latest).
2. Unzip it anywhere and open `bandoneon-studio.exe`. To add it to the Start menu, right-click `install.ps1` > **Run with PowerShell** (no administrator rights needed; `uninstall.ps1` removes it).

It runs on 64-bit Windows 10 and 11. The exe is not signed, so Windows SmartScreen may warn the first time: click **More info** > **Run anyway**. The interface is in Spanish.

## What it does

| Tab | What it is for |
|---|---|
| **Teclado** | Both hands as you see them while playing: left hand (33 buttons, bass and chords) and right hand (38 buttons, the melody). Each button shows its note for the current bellows direction, coloured by octave like the classic charts (2 violet, 3 orange, 4 green, 5 pink, 6 blue). Click a button to hear it; switch between **Abriendo** ⊓ and **Cerrando** ⊔, show the other direction's note, the historical button number or nothing at all to memorize. |
| **Partitura** | Open a `.musicxml`, `.xml` or compressed `.mxl` score. The top staff goes to the right hand and the bottom one to the left. While it plays, the buttons light up and the next ones are marked. Bow marks in the score set the bellows; without them the app suggests a direction per bar so the fewest notes are missing, and you can flip any bar. Speed from 30 to 150 %, metronome, loop over a few bars, practice one hand while the app plays the other, and **wait mode**, which stops until you press the right buttons (by mouse or through the microphone). Repeats and first and second endings are expanded. |
| **Ejercicios** | Five kinds of practice, described below. |

### Exercises

- **Lecciones**: 18 lessons in order, from the buttons that sound the same both ways to the chromatic scale. C major opening and closing with each hand, intervals from C, Estrellita, Ode to Joy, Happy Birthday, Silent Night, first chords (Dm and A7), the small circle, Felicia, La cumparsita, A harmonic minor, G major and D harmonic minor. Each has a goal, a tip and, where the method sets it, the bellows direction for each bar. The fingers for C major come from the Teclado Bando charts.
- **Escalas**: major, natural minor, harmonic minor and chromatic in all 12 keys, for either hand, one or two octaves, opening, closing or changing when needed.
- **Acordes**: 11 progressions for the left hand, from the Dm–A7 pair to the harmonies of public-domain tangos (Felicia, Don Juan, El porteñito, Derecho viejo, El choclo, La cumparsita), the II–V–I in D minor, the Andalusian cadence and the small circle. Major and minor chords use the recommended positions from the charts; two accompaniments: marcato in four, and bass and chord.
- **Armonía**: pick a key on the circle of fifths and a mode (major, natural minor, harmonic minor). The app spells the scale, shows its relative key and the seventh chord on each degree, coloured by function (tonic, subdominant, dominant); tap one to hear it and see it on the left hand. Eight typical cadences (major and minor II–V–I, small circle, Andalusian, circular, chromatic IV–#IV°–V–I, bVII–I and chained dominants) play in any key, and a short study order suggests which keys to take on first.
- **Juego de botones**: two games, *which note is it?* (a button lights up and you name it) and *where is it?* (the app names a note and you find the button), for either hand, at three levels: natural notes, all notes, and both bellows directions. It keeps your best streak.

And also: a tip card with practice advice, note names as Do Re Mi or C D E, a soft reed synth with two reeds an octave apart, volume control and preferences saved in `%APPDATA%\BandoneonStudio\prefs.json`.

<p align="center">
<img src="assets/screenshots/armonia.png" alt="Harmony: key and mode selectors, the scale spelled out and the seventh chords on each degree coloured by function" width="400">
<img src="assets/screenshots/acordes.png" alt="Chords: the left hand with the progressions list and the accompaniment selector" width="400">
</p>

## Example score

`ejemplos/estrellita.musicxml` is a two-staff arrangement of the traditional tune, ready to open from the Partitura tab.

## Building from source

Bandoneón Studio is written in [Blood](https://github.com/anomalyco/blood), a language that compiles to native code, and uses its interface library `pkg/ui`, which draws with Direct3D 12 on Windows.

You will need 64-bit Windows 10 or 11, [Blood](https://github.com/anomalyco/blood) 0.0.26 or later, LLVM with `clang` (`winget install LLVM.LLVM`) and Visual Studio Build Tools with "Desktop development with C++" and the Windows SDK. Then:

```powershell
git clone https://github.com/luciopablogutierrez/bandoneon-studio.git
cd bandoneon-studio
blood test
powershell -ExecutionPolicy Bypass -File tools\build.ps1
.\bandoneon-studio.exe
```

`tools\package.ps1` builds the portable zip in `dist\`.

## Code map

| File | What it holds |
|---|---|
| `layout_data.blood`, `layout.blood` | The 142 voices: position, opening and closing note of every button, historical numbers and C major fingers. |
| `score.blood` | MusicXML reader (partwise, ties, chords, grace notes, repeats, endings, bowings, tempo) and `.mxl` unzipping. |
| `timeline.blood` | The playing order, the timeline of notes per hand and the suggested bellows. |
| `lessons.blood`, `exercises.blood`, `harmony.blood` | Lessons, scales, chord voicings, progressions, the quiz, degrees, functions and cadences. |
| `pitch.blood` | Pitch detection for the microphone (YIN). |
| `main.blood` | The interface. |
| `audio_win.c` | Reed synth, metronome click, microphone input and the open-file dialog. |

## Credits

- Button layout from the data published by [Bandoneon Sim](https://bandoneonsim.com/) (Dave Ludlow and Ignacio Irigaray), checked button by button against the classic keyboard charts.
- Historical numbering, fingering and chord positions from *Teclado Bando* by Mauro Segura Herrera.
- Lesson order and pedagogy inspired by the methods of Satorre and Madrigal. Only public-domain melodies are included; tango progressions are chord changes, not the written scores.

## License

[MIT](LICENSE).

<div align="center">

Hecho con ♥ y un bandoneón por **Lucio Gutierrez** @luciopabloguti & **Diego Douineau** @diego.doui

</div>

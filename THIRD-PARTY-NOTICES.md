# Third-party notices and credits

Bandoneón Studio is MIT-licensed (see [LICENSE](LICENSE)). This file lists everything in it that comes from someone else, with its license or the basis on which it is used.

## Software built into the program

- **Blood** (compiler, standard library and the `pkg/ui` interface library), MIT License, Copyright (c) 2026 Anomaly, https://github.com/anomalyco/blood. The runtime and libraries are compiled into `bandoneon-studio.exe`. Blood's license and its own third-party notices (Unicode License V3 and others) are in [licenses/blood/](licenses/blood/).
- **Verovio** 6.5.0, the music engraving library that draws the score in the Score tab, GNU Lesser General Public License v3.0 or later, Copyright (c) the Verovio contributors (RISM Digital Center), https://github.com/rism-digital/verovio. It ships unmodified as a separate `verovio.dll` that the program loads at run time, so you can replace it with your own build; `tools/build_score_engine.ps1` shows how it is built. Its licenses are in [licenses/verovio/](licenses/verovio/). Verovio's resource files (`score/data`) and its music fonts come with it: Leipzig (Copyright (c) 2014 Etienne Darbellay, Jean-François Marti and Laurent Pugin; `score/Leipzig.ttf`, license in `licenses/verovio/Leipzig-OFL.txt`) and Bravura (Copyright (c) Steinberg Media Technologies GmbH), both under the SIL Open Font License 1.1.
- **lunasvg** 3.5.0 and **plutovg**, which turn Verovio's pages into pixels, MIT License, Copyright (c) 2020-2025 Samuel Ugochukwu, https://github.com/sammycage/lunasvg. They are compiled into `bandoscore.dll` together with our own bridge code (`score_engine/bandoscore.cpp`). Licenses in [licenses/lunasvg/](licenses/lunasvg/).
- **TinySoundFont**, which plays the recorded bandoneon, MIT License, Copyright (C) 2017-2023 Bernhard Schelling (based on SFZero, Copyright (C) 2012 Steve Folta), https://github.com/schellingb/TinySoundFont. It is compiled into the exe from `vendor/tsf.h`. License in [licenses/tinysoundfont/](licenses/tinysoundfont/).
- **Microsoft Visual C++ runtime** (`vcruntime140.dll`, `vcruntime140_1.dll`, `msvcp140.dll`, in the portable zip only), redistributed app-locally as the Visual Studio redistributable terms allow. Copyright Microsoft Corporation.

## Scores

- `ejemplos/estrellita.musicxml`: a traditional melody (public domain), arranged for this project.
- `ejemplos/el_choclo_villoldo.musicxml`: *El choclo* (1903) by Ángel G. Villoldo (1861–1919), public domain in Argentina. Transcription by MuseScore user latourprendgarde, released under CC0 1.0 (https://musescore.com/user/17725/scores/872771). Rebuilt from the note data of PDMX: Long, Novack, Berg-Kirkpatrick and McAuley, *PDMX: A Large-Scale Public Domain MusicXML Dataset for Symbolic Music Processing*, arXiv:2409.10831, dataset under CC BY 4.0 (https://huggingface.co/datasets/openmusic/pdmx). Changes: slurs, dynamics and chord symbols were lost in the dataset and the repeats are written out.
- The lesson melodies (Estrellita, Oda a la alegría, Cumpleaños feliz, Noche de paz) are public-domain tunes, entered note by note for this project.
- The tango progressions in Acordes (Felicia, Don Juan, El porteñito, Derecho viejo, El choclo, La cumparsita) are chord changes only, from works whose composers died more than 70 years ago.

## Data about the instrument

- **Button positions:** computed by `tools/layout_from_grid.py` from the keyboard grids of nicokaiser/bandoneon, MIT License, Copyright (c) 2012-present Nico Kaiser, https://github.com/nicokaiser/bandoneon (license in [licenses/nicokaiser-bandoneon/](licenses/nicokaiser-bandoneon/)). The arrangement of the buttons is the instrument's own; the geometry code is ours.
- **Notes of every button:** the 71 buttons of the 142 match in three sources: nicokaiser/bandoneon, the 142 keyboard chart by Omar Caccia (https://www.omarcaccia.com/) and *Teclado Bando* by Mauro Segura Herrera.
- **Historical button numbers, C major fingering and recommended chord positions:** from *Teclado Bando* by Mauro Segura Herrera. One chart (F# minor) was corrected where it shows B instead of A.
- **Lesson order and teaching approach:** inspired by the methods of Satorre (*El bandoneón intuitivo*) and Marcos Madrigal (*Método de bandoneón*, 2002), and by *Armonía, escalas, estudio*. No text, figures or scores from these books are reproduced; the tips are written in our own words.

## Sounds

- **Recorded bandoneon:** `sound/bandoneon_v2.sf2`, the SoundFont "Bandoneon version 2" by Jörg Bleymehl (2016), played on a 1930 ELA bandoneon, www.joergbleymehl.de. The copy comes from the MIT-licensed repository https://github.com/jebentancour/Bandonberry, unchanged. Its own license, quoted from the file: "You may use bandoneon_v2 without restriction for your own music creation, private or commercial. This SoundFont bank is provided to the community free of charge. Please feel free to use it in your software projects." We are asking the author to confirm that he is happy for it to be shipped with this app; if he asks us to, we will remove it.

## Fonts and images

The interface uses the system fonts of Windows. The logo and icons were drawn for this project (`tools/logo.ps1`).

If anything here is missing or wrong, please open an issue: see [LEGAL.md](LEGAL.md).

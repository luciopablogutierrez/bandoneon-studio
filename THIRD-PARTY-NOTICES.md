# Third-party notices and credits

Bandoneón Studio is MIT-licensed (see [LICENSE](LICENSE)). This file lists everything in it that comes from someone else, with its license or the basis on which it is used.

## Software built into the program

- **Blood** (compiler, standard library and the `pkg/ui` interface library), MIT License, Copyright (c) 2026 Anomaly, https://github.com/anomalyco/blood. The runtime and libraries are compiled into `bandoneon-studio.exe`. Blood's license and its own third-party notices (Unicode License V3 and others) are in [licenses/blood/](licenses/blood/).
- **Microsoft Visual C++ runtime** (`vcruntime140.dll`, in the portable zip only), redistributed app-locally as the Visual Studio redistributable terms allow. Copyright Microsoft Corporation.

## Scores

- `ejemplos/estrellita.musicxml`: a traditional melody (public domain), arranged for this project.
- `ejemplos/el_choclo_villoldo.musicxml`: *El choclo* (1903) by Ángel G. Villoldo (1861–1919), public domain in Argentina. Transcription by MuseScore user latourprendgarde, released under CC0 1.0 (https://musescore.com/user/17725/scores/872771). Rebuilt from the note data of PDMX: Long, Novack, Berg-Kirkpatrick and McAuley, *PDMX: A Large-Scale Public Domain MusicXML Dataset for Symbolic Music Processing*, arXiv:2409.10831, dataset under CC BY 4.0 (https://huggingface.co/datasets/openmusic/pdmx). Changes: slurs, dynamics and chord symbols were lost in the dataset and the repeats are written out.
- The lesson melodies (Estrellita, Oda a la alegría, Cumpleaños feliz, Noche de paz) are public-domain tunes, entered note by note for this project.
- The tango progressions in Acordes (Felicia, Don Juan, El porteñito, Derecho viejo, El choclo, La cumparsita) are chord changes only, from works whose composers died more than 70 years ago.

## Data about the instrument

- **Button layout (positions and notes):** from the layout data published by Bandoneon Sim (https://bandoneonsim.com/, Dave Ludlow and Ignacio Irigaray), checked button by button against printed keyboard charts and against *Teclado Bando*.
- **Historical button numbers, C major fingering and recommended chord positions:** from *Teclado Bando* by Mauro Segura Herrera. One chart (F# minor) was corrected where it shows B instead of A.
- **Lesson order and teaching approach:** inspired by the methods of Satorre (*El bandoneón intuitivo*) and Marcos Madrigal (*Método de bandoneón*, 2002), and by *Armonía, escalas, estudio*. No text, figures or scores from these books are reproduced; the tips are written in our own words.

## Fonts and images

The interface uses the system fonts of Windows. The logo and icons were drawn for this project (`tools/logo.ps1`).

If anything here is missing or wrong, please open an issue: see [LEGAL.md](LEGAL.md).

# Contributing to Bandoneón Studio

Thanks for joining in. Open an [issue](https://github.com/luciopablogutierrez/bandoneon-studio/issues) for bugs, ideas or anything unclear in this guide.

## What you can contribute

- Lessons and exercises, and public-domain melodies in MusicXML for `ejemplos/`.
- Fixes to the keyboard data, fingerings or chord positions, with the source you checked them against.
- Better sound, interface or texts.
- Bug reports with the steps to reproduce them, and a score file if one is involved.

Please do not add copyrighted scores or melodies.

## Setting up

You need 64-bit Windows 10 or 11, [Blood](https://github.com/anomalyco/blood) 0.0.26 or later, LLVM with `clang` and Visual Studio Build Tools with the Windows SDK.

```powershell
git clone https://github.com/<your-user>/bandoneon-studio.git
cd bandoneon-studio
powershell -ExecutionPolicy Bypass -File tools\build.ps1
.\bandoneon-studio.exe
```

## Before sending a change

- `blood check` and `blood test` pass. The tests check the 142 voices, the score reader, that every lesson can be played and that every cadence can be voiced in all 12 keys.
- `.\bandoneon-studio.exe --headless-render shot.png --frames 3` renders the screen you changed, and it looks right.
- The README says what changed, if users will notice it.

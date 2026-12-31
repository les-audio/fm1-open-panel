# Open Panel for the FM-1

Open Panel is a small C module that an FM-1 firmware builds in. When an app on the computer asks over USB MIDI, the
firmware says which firmware it is and reports what is played on its panel: each button and key pressed and released,
and each knob turned, with the time it happened. Any app may read it, and the module is MIT OR MPL-2.0.

## Mutiny

Mutiny (https://mutiny.audio) is a website where FM-1 owners play these firmwares in the browser and in rooms with
other people. Its pages, read on 2026-12-20, offer:

- **Install**: https://install.mutiny.audio lists Open Panel builds, each with its sha256 and a link to its source on
  les.audio, and installs one on the FM-1 over USB. It listed 44 builds on 2026-12-23.
- **Party**: open a room, send the link, and play with other people.
- **Loom**: combine up to eight FM-1s and patch them together live. It offered 38 of these firmwares on 2026-12-23.
- **Learn**: ask Les about the firmware, with a real FM-1 or an emulated one.

### What Mutiny reads through Open Panel

This is what Mutiny's code does on 2026-12-20. In a room seat with a real FM-1, in Learn with a real FM-1, and on the
installer's live panel page, the page reads the owner's own FM-1 through Open Panel:

- **Which firmware it runs** (IDENTITY). Mutiny matches the name and version against its own list of builds and shows
  the name from that list, never the unit's own words. In a room, the other people see which build each seat runs.
- **What is played on its panel** (EVENTS and HELD): keys, buttons and knobs. The live panel page draws them on an FM-1
  as they happen. In Learn and in a room, Les reads them with the owner's question.

What Mutiny sends the FM-1 through Open Panel is HELLO and BYE, and nothing else. One send path in its code lets out
only those two messages, byte for byte, and never while an install is running. A room's other messages to an FM-1 (its
MIDI clock, and other players' notes when the owner switches that on) are plain MIDI and not part of Open Panel.

Open Panel is the part that connects a real FM-1's controls to the browser. The rest of Mutiny is separate work
built around it: the firmwares rebuilt to run in the browser, the Loom's cables, sequencing and mixer, and keeping a
room in time. In the browser builds and the Loom nothing reads from the module; the page plays the firmware directly.

What the module itself guarantees, whatever app reads it (from `src/panelmsg.c`):

- It sends nothing until an app says HELLO, and stops 5 s after the last one.
- It reads the panel. The only commands it takes are HELLO, BYE and, in module v6 in a firmware built for it, QUIET,
  which quiets the FM-1's own speaker and headphones while the app renews it (below). Nothing an app sends through
  Open Panel changes the firmware's settings, sounds or saved work. Mutiny sends no QUIET.
- It writes nothing to flash and keeps no log.

The builds Mutiny pins are in https://mutiny.audio/firmware-pins.json: 53 pins over 44 firmwares on 2026-12-23, each one
a build on Les's list.

## Les

Les (https://les.audio) has the FM-1 guide and firmware pages. Les builds the Open Panel builds listed below,
installs them, and hosts each build's full source and its note of what changed. Its build list, as JSON, is
https://les.audio/api/fm1/flasher.

Les's jam page (https://les.audio/jam) reads Open Panel too, and it uses QUIET: with a build that takes it, the page
plays the FM-1's sound itself and keeps the FM-1's own speaker and headphones quiet while it does.

## The builds that carry Open Panel

On 2026-12-23, Les's build list had 134 builds with Open Panel: one current build for each of 73 firmwares, and 61
earlier builds it keeps listed, so that no build Mutiny pins is taken off the list. They come from the 94 firmware
releases below.

For every build in this table, the full modified source and its note are on les.audio, linked in each row. This
repository's `firmwares/` folder (below) holds three worked examples: the patches of the three first builds.

- **Note** is the release's note of what changed: the upstream commit, every file changed and why, and how it was
  built.
- **Source** is the full modified source of the release's newest build. An earlier build of a rebuilt release links its
  own copy from Les's build list, and https://les.audio/jam/install/source/SHA256SUMS lists every copy with its sha256.
- **Module** is the `panelmsg.c` in that source: v5 is `src/panelmsg.c` here, v6 is `src/panelmsg-v6.c`. v4 is the
  module before v5, protocol 1; it is not in this repository, and each v4 release's source has its files.
- **Les**: `current` is the build Les installs now; `earlier` is a build it keeps listed.
- **Mutiny**: `installer` when install.mutiny.audio lists a build of this release, `pinned` when
  firmware-pins.json pins one.
- **Maker** is as Les's build list names them. **Upstream** is the repository the note names; the note gives the
  commit.

| Firmware | Release | Maker | Upstream | Module | Les | Mutiny | Note | Source |
|---|---|---|---|---|---|---|---|---|
| AISLING | 1.8 | CU_STE | [stephencummins/fm1-aisling](https://github.com/stephencummins/fm1-aisling) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/aisling-1.8-MODIFIED.md) | [source](https://les.audio/jam/install/source/aisling-1.8-open-panel.tar.gz) |
| AISLING | 1.9.1 | CU_STE | [stephencummins/fm1-aisling](https://github.com/stephencummins/fm1-aisling) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/aisling-1.9.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/aisling-1.9.1-open-panel.tar.gz) |
| AMB-1 | 1.3.2 | Charles Vestal | [charlesvestal/fm1-amb](https://github.com/charlesvestal/fm1-amb) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/amb-1.3.2-MODIFIED.md) | [source](https://les.audio/jam/install/source/amb-1.3.2-open-panel.tar.gz) |
| AMB-1 | 1.3.3 | Charles Vestal | [charlesvestal/fm1-amb](https://github.com/charlesvestal/fm1-amb) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/amb-1.3.3-MODIFIED.md) | [source](https://les.audio/jam/install/source/amb-1.3.3-open-panel.tar.gz) |
| Argo | 1.8.5 | echoe | [echoe/argo_fm1](https://github.com/echoe/argo_fm1) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/felucca8-1.8.5-MODIFIED.md) | [source](https://les.audio/jam/install/source/felucca8-1.8.5-open-panel.tar.gz) |
| Argo | 1.8.8 | echoe | [echoe/argo_fm1](https://github.com/echoe/argo_fm1) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/felucca8-1.8.8-MODIFIED.md) | [source](https://les.audio/jam/install/source/felucca8-1.8.8-open-panel.tar.gz) |
| ATEK303 | 1.6.1 | Animatek | [animatek/FM1-Animatek](https://github.com/animatek/FM1-Animatek) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/atek303-1.6.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/atek303-1.6.1-open-panel.tar.gz) |
| Bunker Evolved | 1.0.0 | Kid Bunka (on Felucca by Leo Kuroshita, Hügelton Instruments) | [kidbee85-beep/bunker-evolved](https://github.com/kidbee85-beep/bunker-evolved) | v4 | current |  | [note](https://les.audio/jam/install/source/open-panel/bunker-1.0.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/bunker-1.0.0-open-panel.tar.gz) |
| Carnac OS | 0.9.6 | OrbVorgis | [OwenKirby/carnac-os](https://github.com/OwenKirby/carnac-os) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/carnac-0.9.6-MODIFIED.md) | [source](https://les.audio/jam/install/source/carnac-0.9.6-open-panel.tar.gz) |
| Chipbox | 1.7.0-signatureshowcase | pbarilla | [pbarilla/chipbox](https://github.com/pbarilla/chipbox) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/chipbox-1.7.0-signatureshowcase-MODIFIED.md) | [source](https://les.audio/jam/install/source/chipbox-1.7.0-signatureshowcase-open-panel.tar.gz) |
| CHOPPAH | 1.6 | Laurens Profittlich | [profikid/fm1-break-choppah](https://github.com/profikid/fm1-break-choppah) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/choppah-1.6-MODIFIED.md) | [source](https://les.audio/jam/install/source/choppah-1.6-open-panel.tar.gz) |
| ChoralRoot | 0.47 | Quixotic7 | [Quixotic7/ChoralRootFM1](https://github.com/Quixotic7/ChoralRootFM1) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/choralroot-0.47-MODIFIED.md) | [source](https://les.audio/jam/install/source/choralroot-0.47-open-panel.tar.gz) |
| Clipper | 1.3.1 | isod89 | [isod89/clipper-fm1](https://github.com/isod89/clipper-fm1) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/clipper-1.3.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/clipper-1.3.1-open-panel.tar.gz) |
| CoralFlower | 0.7.1 | FicusFicusov | [FicusFicusov/CoralFlower](https://github.com/FicusFicusov/CoralFlower) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/coralflower-0.7.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/coralflower-0.7.1-open-panel.tar.gz) |
| CoralFlower | 8.0.2 | FicusFicusov | [FicusFicusov/CoralFlower](https://github.com/FicusFicusov/CoralFlower) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/coralflower-8.0.2-MODIFIED.md) | [source](https://les.audio/jam/install/source/coralflower-8.0.2-open-panel.tar.gz) |
| CS-1 | 0.3.4 | twochannels | [twochannels/CS-1](https://github.com/twochannels/CS-1) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/cs1-0.3.4-MODIFIED.md) | [source](https://les.audio/jam/install/source/cs1-0.3.4-open-panel.tar.gz) |
| DARK-1 | 1.0.7 | Polystellarflow | [sparky480v/Dark-1](https://github.com/sparky480v/Dark-1) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/dark1-1.0.7-MODIFIED.md) | [source](https://les.audio/jam/install/source/dark1-1.0.7-open-panel.tar.gz) |
| DRIFT | 1.1.1 | Fabian Freitag (FBNFRTG) (on Felucca by Leo Kuroshita, Hügelton Instruments) | [FBNFRTG/drift-fm1](https://github.com/FBNFRTG/drift-fm1) | v4 | current |  | [note](https://les.audio/jam/install/source/open-panel/drift-1.1.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/drift-1.1.1-open-panel.tar.gz) |
| DUB-1 | 1.6.2 | sbegueria | [sbegueria/fm1-dub](https://github.com/sbegueria/fm1-dub) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/dub-1.6.2-MODIFIED.md) | [source](https://les.audio/jam/install/source/dub-1.6.2-open-panel.tar.gz) |
| DUB-1 MEDEKAT | 1.9.0-medekat | Maggismo | [Maggismo/fm1-dub](https://github.com/Maggismo/fm1-dub) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/fm1-dub-1.9.0-medekat-MODIFIED.md) | [source](https://les.audio/jam/install/source/fm1-dub-1.9.0-medekat-open-panel.tar.gz) |
| DUELL | 1.5.6 | OSCILL/R (on Felucca by Leo Kuroshita, Hügelton Instruments) | [oscillr/DUELL](https://github.com/oscillr/DUELL) | v4 | current |  | [note](https://les.audio/jam/install/source/open-panel/duell-1.5.6-MODIFIED.md) | [source](https://les.audio/jam/install/source/duell-1.5.6-open-panel.tar.gz) |
| ECHOFIELD | 0.2.15 | PhilipsKnobs | [Philip-Bos/echofield-fm1](https://github.com/Philip-Bos/echofield-fm1) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/echofield-0.2.15-MODIFIED.md) | [source](https://les.audio/jam/install/source/echofield-0.2.15-open-panel.tar.gz) |
| Elixir | 1.7.1 | Dan Majka (dmajka) | [dmajka/elixir](https://github.com/dmajka/elixir) | v4 | current |  | [note](https://les.audio/jam/install/source/open-panel/elixir-1.7.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/elixir-1.7.1-open-panel.tar.gz) |
| Fart Machine One | 1.1.0 | adamcharleswilsonmusic-code | [adamcharleswilsonmusic-code/Fart-Machine-One](https://github.com/adamcharleswilsonmusic-code/Fart-Machine-One) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/fart-1.1.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/fart-1.1.0-open-panel.tar.gz) |
| Felucca | 1.8.2 | Leo Kuroshita (Hügelton Instruments) | [hugelton/Felucca](https://github.com/hugelton/Felucca) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/felucca-1.8.2-MODIFIED.md) | [source](https://les.audio/jam/install/source/felucca-1.8.2-open-panel.tar.gz) |
| Felucca | 1.8.5 | Leo Kuroshita (Hügelton Instruments) | [hugelton/Felucca](https://github.com/hugelton/Felucca) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/felucca-1.8.5-MODIFIED.md) | [source](https://les.audio/jam/install/source/felucca-1.8.5-open-panel.tar.gz) |
| FiMba-1 | 0.7.0 | jadamsowers | [jadamsowers/fm1-fimba](https://github.com/jadamsowers/fm1-fimba) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/fimba-0.7.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/fimba-0.7.0-open-panel.tar.gz) |
| FM1 Move | 0.3.1 | Nicodesy06 | [Nicodesy06/FM1-MOVE](https://github.com/Nicodesy06/FM1-MOVE) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/fm1move-0.3.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/fm1move-0.3.1-open-panel.tar.gz) |
| FM1 Quest | 0.9 | Hericdk | [hericdk/fm1-quest](https://github.com/hericdk/fm1-quest) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/fm1quest-0.9-MODIFIED.md) | [source](https://les.audio/jam/install/source/fm1quest-0.9-open-panel.tar.gz) |
| fm1-chord | 0.3 | math0ne | [math0ne/fm1-chord](https://github.com/math0ne/fm1-chord) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/chord-0.3-MODIFIED.md) | [source](https://les.audio/jam/install/source/chord-0.3-open-panel.tar.gz) |
| fm1-dock | 0.9.0 | Joakim Eriksson | [joakimeriksson/fm1-dock](https://github.com/joakimeriksson/fm1-dock) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/fm1dock-0.9.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/fm1dock-0.9.0-open-panel.tar.gz) |
| fm1-dock | 1.1.3 | Joakim Eriksson | [joakimeriksson/fm1-dock](https://github.com/joakimeriksson/fm1-dock) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/fm1dock-1.1.3-MODIFIED.md) | [source](https://les.audio/jam/install/source/fm1dock-1.1.3-open-panel.tar.gz) |
| FM1-GM | 1.2.0 | jartificer | [jartificer/fm1-gm](https://github.com/jartificer/fm1-gm) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/fm1gm-1.2.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/fm1gm-1.2.0-open-panel.tar.gz) |
| FMini-1 | 2.6.0 | Ruppert | [ruppert/fmini-1](https://github.com/ruppert/fmini-1) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/fmini-2.6.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/fmini-2.6.0-open-panel.tar.gz) |
| FoMni | 0.5.1 | Charles Vestal | [charlesvestal/fm1-fomni](https://github.com/charlesvestal/fm1-fomni) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/fomni-0.5.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/fomni-0.5.1-open-panel.tar.gz) |
| Frodhes | 0.9.11 | Leonardo Mirabal | [leonardoMirabal/frodhes](https://github.com/leonardoMirabal/frodhes) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/frodhes-0.9.11-MODIFIED.md) | [source](https://les.audio/jam/install/source/frodhes-0.9.11-open-panel.tar.gz) |
| Frodhes | 0.9.20 | Leonardo Mirabal | [leonardoMirabal/frodhes](https://github.com/leonardoMirabal/frodhes) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/frodhes-0.9.20-MODIFIED.md) | [source](https://les.audio/jam/install/source/frodhes-0.9.20-open-panel.tar.gz) |
| FuMi-1 | 1.1.1 | cartesive | [cartesive/fumi-1](https://github.com/cartesive/fumi-1) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/fumi-1.1.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/fumi-1.1.1-open-panel.tar.gz) |
| GHOULBOX | 2.4.1 | Jason Persinger | [jasonpersinger/ghoulbox-fm1-dungeon-synth](https://github.com/jasonpersinger/ghoulbox-fm1-dungeon-synth) | v4 | current |  | [note](https://les.audio/jam/install/source/open-panel/ghoulbox-2.4.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/ghoulbox-2.4.1-open-panel.tar.gz) |
| Golana | 1.3 | Gadlele (on Felucca by Leo Kuroshita, Hügelton Instruments) | [Gadlele/Golana](https://github.com/Gadlele/Golana) | v4 | current |  | [note](https://les.audio/jam/install/source/open-panel/golana-1.3-MODIFIED.md) | [source](https://les.audio/jam/install/source/golana-1.3-open-panel.tar.gz) |
| GR!MM | 3.0 | GR!MM | [GRiMMBIENT/grimm](https://github.com/GRiMMBIENT/grimm) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/grimm-3.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/grimm-3.0-open-panel.tar.gz) |
| h1 | 0.4.0 | Jake Handy | [jakehandy/h1](https://github.com/jakehandy/h1) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/h1-0.4.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/h1-0.4.0-open-panel.tar.gz) |
| HADAL-1 | 1.0.1 | Polystellarflow | [sparky480v/hadal-1](https://github.com/sparky480v/hadal-1) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/hadal1-1.0.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/hadal1-1.0.1-open-panel.tar.gz) |
| HYP-1 | 1.5.70 | RedtailWorks | [RustyPawz/fm1-HYP1](https://github.com/RustyPawz/fm1-HYP1) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/hyp1-1.5.70-MODIFIED.md) | [source](https://les.audio/jam/install/source/hyp1-1.5.70-open-panel.tar.gz) |
| HYP-1 | 1.5.83 | RedtailWorks | [RustyPawz/fm1-HYP1](https://github.com/RustyPawz/fm1-HYP1) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/hyp1-1.5.83-MODIFIED.md) | [source](https://les.audio/jam/install/source/hyp1-1.5.83-open-panel.tar.gz) |
| K-WASUB | 1.2.1b | Omnipotard (Guizmoh) | [Guizmoh/K-WASUB_Firmware_for_FM1](https://github.com/Guizmoh/K-WASUB_Firmware_for_FM1) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/kwasub-1.2.1b-MODIFIED.md) | [source](https://les.audio/jam/install/source/kwasub-1.2.1b-open-panel.tar.gz) |
| K-WASUB | 1.2.20b | Omnipotard (Guizmoh) | [Guizmoh/K-WASUB_Firmware_for_FM1](https://github.com/Guizmoh/K-WASUB_Firmware_for_FM1) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/kwasub-1.2.20b-MODIFIED.md) | [source](https://les.audio/jam/install/source/kwasub-1.2.20b-open-panel.tar.gz) |
| KARMA | 3.1.5 | Ariel Muchnik | [eatyourgreensstudio-dotcom/karma-fm1](https://github.com/eatyourgreensstudio-dotcom/karma-fm1) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/karma-3.1.5-MODIFIED.md) | [source](https://les.audio/jam/install/source/karma-3.1.5-open-panel.tar.gz) |
| KARMA | 3.1.6 | Ariel Muchnik | [eatyourgreensstudio-dotcom/karma-fm1](https://github.com/eatyourgreensstudio-dotcom/karma-fm1) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/karma-3.1.6-MODIFIED.md) | [source](https://les.audio/jam/install/source/karma-3.1.6-open-panel.tar.gz) |
| LOAF BREAKER | 0.9.112 | FLEXOR | [FLEXOR-R/loaf-breaker](https://github.com/FLEXOR-R/loaf-breaker) | v5 | earlier |  | [note](https://les.audio/jam/install/source/open-panel/loafbreaker-0.9.112-MODIFIED.md) | [source](https://les.audio/jam/install/source/loafbreaker-0.9.112-open-panel.tar.gz) |
| LOAF BREAKER | 0.9.136 | FLEXOR | [FLEXOR-R/loaf-breaker](https://github.com/FLEXOR-R/loaf-breaker) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/loafbreaker-0.9.136-MODIFIED.md) | [source](https://les.audio/jam/install/source/loafbreaker-0.9.136-open-panel.tar.gz) |
| Loom FM-1 | 1.8.9.1 | Co-oscillator (Daniel Miller) (on Felucca by Leo Kuroshita, Hügelton Instruments) | [Co-oscillator/Loom-FM-1](https://github.com/Co-oscillator/Loom-FM-1) | v4 | current |  | [note](https://les.audio/jam/install/source/open-panel/loomfm1-1.8.9.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/loomfm1-1.8.9.1-open-panel.tar.gz) |
| LOOM-8 | 0.17 | Charles Vestal | [charlesvestal/fm1-loom](https://github.com/charlesvestal/fm1-loom) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/loom-0.17-MODIFIED.md) | [source](https://les.audio/jam/install/source/loom-0.17-open-panel.tar.gz) |
| LOOM-8 | 0.37 | Charles Vestal | [charlesvestal/fm1-loom](https://github.com/charlesvestal/fm1-loom) | v5, one change (below) | current | installer | [note](https://les.audio/jam/install/source/open-panel/loom-0.37-MODIFIED.md) | [source](https://les.audio/jam/install/source/loom-0.37-open-panel.tar.gz) |
| Melodee | 1.6.1 | keremimo | [keremimo/melodee](https://github.com/keremimo/melodee) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/melodee-1.6.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/melodee-1.6.1-open-panel.tar.gz) |
| MONK-1 | 0.10 | Charles Vestal | [charlesvestal/fm1-monk](https://github.com/charlesvestal/fm1-monk) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/monk-0.10-MODIFIED.md) | [source](https://les.audio/jam/install/source/monk-0.10-open-panel.tar.gz) |
| MONO2K | 1.12 | Iñigo Hernandez | [InigoHernandez/mono2k](https://github.com/InigoHernandez/mono2k) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/mono2k-1.12-MODIFIED.md) | [source](https://les.audio/jam/install/source/mono2k-1.12-open-panel.tar.gz) |
| MONO2K | 1.13 | Iñigo Hernandez | [InigoHernandez/mono2k](https://github.com/InigoHernandez/mono2k) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/mono2k-1.13-MODIFIED.md) | [source](https://les.audio/jam/install/source/mono2k-1.13-open-panel.tar.gz) |
| Mutable Dreams | 2.3 | Kid Bunka | [kidbee85-beep/mutable-dreams](https://github.com/kidbee85-beep/mutable-dreams) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/mutable-2.3-MODIFIED.md) | [source](https://les.audio/jam/install/source/mutable-2.3-open-panel.tar.gz) |
| NACHTFAHRT | 1.0.2 | Cranky Man | [FartyPants/fm1-nachtfahrt](https://github.com/FartyPants/fm1-nachtfahrt) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/nachtfahrt-1.0.2-MODIFIED.md) | [source](https://les.audio/jam/install/source/nachtfahrt-1.0.2-open-panel.tar.gz) |
| NCC | 0.7 | Fenderberg (Remco) (on Felucca by Leo Kuroshita, Hügelton Instruments) | [fenderberg/fm1-nc-companion](https://github.com/fenderberg/fm1-nc-companion) | v4 | current |  | [note](https://les.audio/jam/install/source/open-panel/fm1-nc-companion-0.7-MODIFIED.md) | [source](https://les.audio/jam/install/source/fm1-nc-companion-0.7-open-panel.tar.gz) |
| Niagara Drift | 0.3.1 | Evan Yerburgh | [evanyerburgh/niagara-drift](https://github.com/evanyerburgh/niagara-drift) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/niagara-0.3.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/niagara-0.3.1-open-panel.tar.gz) |
| Niagara Drift | 0.5 | Evan Yerburgh | [evanyerburgh/niagara-drift](https://github.com/evanyerburgh/niagara-drift) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/niagara-0.5-MODIFIED.md) | [source](https://les.audio/jam/install/source/niagara-0.5-open-panel.tar.gz) |
| No Man Sky FM | 0.9 | Hericdk | [hericdk/nomanskyFM](https://github.com/hericdk/nomanskyFM) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/nmsfm-0.9-MODIFIED.md) | [source](https://les.audio/jam/install/source/nmsfm-0.9-open-panel.tar.gz) |
| OberVave | 3.5.2 | zvenson | [zvenson/obervave](https://github.com/zvenson/obervave) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/obervave-3.5.2-MODIFIED.md) | [source](https://les.audio/jam/install/source/obervave-3.5.2-open-panel.tar.gz) |
| OberVave | 4.0 | zvenson | [zvenson/obervave](https://github.com/zvenson/obervave) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/obervave-4.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/obervave-4.0-open-panel.tar.gz) |
| OPN-1 | 2.0.1 | putchdev | [putchdev/opn-1](https://github.com/putchdev/opn-1) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/opn1-2.0.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/opn1-2.0.1-open-panel.tar.gz) |
| ORBIT | 1.0.0 | dspaudio (Wonkyoo Nam; on SLOOP by isod89 and Felucca by Leo Kuroshita, Hügelton Instruments) | [dspaudio/orbit](https://github.com/dspaudio/orbit) | v4 | current |  | [note](https://les.audio/jam/install/source/open-panel/orbit-1.0.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/orbit-1.0.0-open-panel.tar.gz) |
| Penumbra | 1.8 | Lunar Eclipse Forge | [MadMooneyham/Penumbra](https://github.com/MadMooneyham/Penumbra) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/penumbra-1.8-MODIFIED.md) | [source](https://les.audio/jam/install/source/penumbra-1.8-open-panel.tar.gz) |
| Penumbra | 1.14 | Lunar Eclipse Forge | [MadMooneyham/Penumbra](https://github.com/MadMooneyham/Penumbra) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/penumbra-1.14-MODIFIED.md) | [source](https://les.audio/jam/install/source/penumbra-1.14-open-panel.tar.gz) |
| PERF-1 | 0.17.0 | deamonSLINKY | [deamonSLINKY/PERF-1](https://github.com/deamonSLINKY/PERF-1) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/perf1-0.17.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/perf1-0.17.0-open-panel.tar.gz) |
| PlayLoop FM | 2.6.1 | Perplex On, on Felucca by Leo Kuroshita, Hügelton Instruments | [PerplexOn/playloop-fm](https://github.com/PerplexOn/playloop-fm) | v4 | current |  | [note](https://les.audio/jam/install/source/open-panel/playloopfm-2.6.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/playloopfm-2.6.1-open-panel.tar.gz) |
| PurpleMonkey | 0.12 | Quixotic7 | [Quixotic7/PurpleMonkeyFM1](https://github.com/Quixotic7/PurpleMonkeyFM1) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/purplemonkey-0.12-MODIFIED.md) | [source](https://les.audio/jam/install/source/purplemonkey-0.12-open-panel.tar.gz) |
| Ravel | 1.42.0 | De-Pattern | [De-Pattern/Ravel_FM1](https://github.com/De-Pattern/Ravel_FM1) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/ravel-1.42.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/ravel-1.42.0-open-panel.tar.gz) |
| Ravel | 1.50.0 | De-Pattern | [De-Pattern/Ravel_FM1](https://github.com/De-Pattern/Ravel_FM1) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/ravel-1.50.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/ravel-1.50.0-open-panel.tar.gz) |
| REMOTE FM1 | 0.4.1 | Michael P Jones (Quixotic7) | [Quixotic7/RemoteFM1](https://github.com/Quixotic7/RemoteFM1) | v4 | current |  | [note](https://les.audio/jam/install/source/open-panel/remotefm1-0.4.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/remotefm1-0.4.1-open-panel.tar.gz) |
| Shine On | 3.5 | zvenson | [zvenson/shineon](https://github.com/zvenson/shineon) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/shineon-3.5-MODIFIED.md) | [source](https://les.audio/jam/install/source/shineon-3.5-open-panel.tar.gz) |
| Shine On | 3.5.2 | zvenson | [zvenson/shineon](https://github.com/zvenson/shineon) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/shineon-3.5.2-MODIFIED.md) | [source](https://les.audio/jam/install/source/shineon-3.5.2-open-panel.tar.gz) |
| SID-1 | 1.0.1 | putchdev | [putchdev/sid-1](https://github.com/putchdev/sid-1) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/sid1-1.0.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/sid1-1.0.1-open-panel.tar.gz) |
| Sillage | 3.9.1 | T-TAURI | [lelacnoir-lab/Sillage](https://github.com/lelacnoir-lab/Sillage) | v4 | current |  | [note](https://les.audio/jam/install/source/open-panel/sillage-3.9.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/sillage-3.9.1-open-panel.tar.gz) |
| Skiff | 2.6 | illuminus5 | [illuminus5/skiff](https://github.com/illuminus5/skiff) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/skiff-2.6-MODIFIED.md) | [source](https://les.audio/jam/install/source/skiff-2.6-open-panel.tar.gz) |
| SLOOP | 2.8.5 | isod89 | [isod89/sloop-fm1](https://github.com/isod89/sloop-fm1) | v6 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/sloop-2.8.5-MODIFIED.md) | [source](https://les.audio/jam/install/source/sloop-2.8.5-open-panel.tar.gz) |
| SLOOP DX7 Banks | 2.5-b28-test | majnikool | [majnikool/sloop-fm1](https://github.com/majnikool/sloop-fm1) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/sloopbanks-2.5-b28-test-MODIFIED.md) | [source](https://les.audio/jam/install/source/sloopbanks-2.5-b28-test-open-panel.tar.gz) |
| sloopDX | 4.0.1 | zvenson | [zvenson/dxsloop](https://github.com/zvenson/dxsloop) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/sloopdx-4.0.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/sloopdx-4.0.1-open-panel.tar.gz) |
| sloopDX | 4.0.2 | zvenson | [zvenson/dxsloop](https://github.com/zvenson/dxsloop) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/sloopdx-4.0.2-MODIFIED.md) | [source](https://les.audio/jam/install/source/sloopdx-4.0.2-open-panel.tar.gz) |
| Tonitor | 2026.11.10 | Nuno Zimas | [nzimas/tonitor](https://github.com/nzimas/tonitor) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/tonitor-2026.11.10-MODIFIED.md) | [source](https://les.audio/jam/install/source/tonitor-2026.11.10-open-panel.tar.gz) |
| Tuna | 1.2 | delirioux | [delirioux/tuna](https://github.com/delirioux/tuna) | v5 | current | installer, pinned | [note](https://les.audio/jam/install/source/open-panel/tuna-1.2-MODIFIED.md) | [source](https://les.audio/jam/install/source/tuna-1.2-open-panel.tar.gz) |
| winampFM | 0.9 | Hericdk | [hericdk/winampFM](https://github.com/hericdk/winampFM) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/winampfm-0.9-MODIFIED.md) | [source](https://les.audio/jam/install/source/winampfm-0.9-open-panel.tar.gz) |
| X0X | 1.2.2 | Charles Vestal | [charlesvestal/fm1-x0x](https://github.com/charlesvestal/fm1-x0x) | v5 | earlier |  | [note](https://les.audio/jam/install/source/open-panel/x0x-1.2.2-MODIFIED.md) | [source](https://les.audio/jam/install/source/x0x-1.2.2-open-panel.tar.gz) |
| X0X | 1.3 | Charles Vestal | [charlesvestal/fm1-x0x](https://github.com/charlesvestal/fm1-x0x) | v5 | earlier | pinned | [note](https://les.audio/jam/install/source/open-panel/x0x-1.3-MODIFIED.md) | [source](https://les.audio/jam/install/source/x0x-1.3-open-panel.tar.gz) |
| X0X | 1.3.1 | Charles Vestal | [charlesvestal/fm1-x0x](https://github.com/charlesvestal/fm1-x0x) | v5 | current | installer | [note](https://les.audio/jam/install/source/open-panel/x0x-1.3.1-MODIFIED.md) | [source](https://les.audio/jam/install/source/x0x-1.3.1-open-panel.tar.gz) |
| X0X-RMX | 1.1.0 | Mr-Roboto | [Mr-Roboto/fm1-x0x-rmx](https://github.com/Mr-Roboto/fm1-x0x-rmx) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/x0xrmx-1.1.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/x0xrmx-1.1.0-open-panel.tar.gz) |
| ZEN-1 | 1.2 | aceyprime | [aceyprime/zen-1](https://github.com/aceyprime/zen-1) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/zen-1.2-MODIFIED.md) | [source](https://les.audio/jam/install/source/zen-1.2-open-panel.tar.gz) |
| zp12 | 3.0 | zvenson | [zvenson/zp12](https://github.com/zvenson/zp12) | v5 | current |  | [note](https://les.audio/jam/install/source/open-panel/zp12-3.0-MODIFIED.md) | [source](https://les.audio/jam/install/source/zp12-3.0-open-panel.tar.gz) |

Les also hosts a note and a source copy with Open Panel for Mutable Dreams 2.5
([note](https://les.audio/jam/install/source/open-panel/mutable-2.5-MODIFIED.md),
[source](https://les.audio/jam/install/source/mutable-2.5-open-panel.tar.gz)), but its build list had no build of that
release on 2026-12-23.

## The module files

| File | What it is | sha256 |
|---|---|---|
| `src/panelmsg.c` | Module v5, the main-loop side. 80 of the releases above carry it byte for byte | `db989bff8f349bf1087cd042ad03868393935305359d63ec5d72f5efa33b3368` |
| `src/panelmsg-v6.c` | Module v6: v5, and QUIET for a firmware that has the hook. SLOOP 2.8.5 carries it byte for byte, as `firmware/src/panelmsg.c` | `dd9758a0cdb3cf2f47e1585534ccb30b2bee62bd4e43f0828c0d6dcddb6feb46` |
| `src/panelmsg.h` | The scan side, the same for v5 and v6. 82 of the releases above carry it byte for byte; the 12 with v4 carry v4's own | `62612ea4bceb697bc060a52f8c4b37449ae81de3bfe8dea1da144da1678797f4` |

A firmware copies `panelmsg-v6.c` in as `panelmsg.c`. Without the QUIET hook, v6 builds the same code as v5: every line
it adds is inside `#ifdef PANELMSG_QUIET`.

LOOM-8 0.37 carries v5 with one change: every division the module does at run time goes through one function,
`panelmsg__div`. Its note says why: on the FM-1, a division by a constant compiles to a 32x32 to 64-bit multiply, and
that multiply beside a load now and then leaves a register a bit off. That file (sha256
`ebe7ba312d47db7ad61a234c465c04f74ba3b965c08eaad39ae5f78ea7b2b253`) is in LOOM-8 0.37's source.

## What it sends, and when

- **Nothing until an app says hello.** It answers only the computer the FM-1 is plugged into by USB, and only after
  that computer sends HELLO.
- **Then, as SysEx** (`F0 00 03 0C 50 4D <command> ... F7`; `00 03 0C` is Grooveloom, Inc.'s MIDI manufacturer ID):
  - IDENTITY: the firmware's name and version, as its build sets them, and the platform, `felucca-hal`. Its flags say
    whether the module is listening, and, in module v6 in a firmware with the QUIET hook, flag 4 says it takes QUIET;
  - EVENTS: each press and release of a button (ids 0 to 13) or key (14 to 40), and each knob turn (48 to 54), in the
    order the panel scan reported them, each with its time in the FM-1's audio frames (IDENTITY gives the unit:
    44,117.647 frames a second on an FM-1 as it comes), up to 8 a message;
  - HELD: what is held down and each knob's running total. It comes first in a session, is due every 500 ms after
    that, and follows anything the module had to drop, with the count of what it dropped. Every message carries a
    sequence number, so one lost on the way shows as a gap.
- **It never waits.** It sends only into an empty SysEx out queue, at most 125 messages a second.
- **It stops** 5 s after the app's last HELLO (an app repeats it about every 2 s), at BYE, on a new USB connection,
  when a firmware update starts, and when the panel is recalibrated (HARDWARE CALIBRATION).
- **QUIET, module v6 only, in a firmware built with the hook.** An app that plays the FM-1's sound through the computer
  sends QUIET 1, in a session, to quiet the firmware's own speaker and headphones. The USB audio stays the same,
  sample for sample. The app sends it again every second. Quiet ends 4 s after the last QUIET 1 the module read, at
  QUIET 0, and at once when the session stops. The firmware also ends it on its own 4.5 s after the last QUIET 1 the
  module read, even while its main loop is held. Quiet is never saved, and the FM-1 always starts not quiet. A
  firmware without the hook ignores QUIET, as it ignores any command it doesn't know.
- **It writes nothing to flash and keeps no log.** What it holds is in RAM only.
- **Idle cost.** With nobody listening, it adds two one-byte reads and two branches to each panel scan (10,000 a
  second), and once a main-loop pass it checks the USB connection and looks at the SysEx the computer sent for a
  HELLO. QUIET adds nothing to the scan.

## Adding Open Panel to a firmware

The opening comments of `src/panelmsg.c` (or `src/panelmsg-v6.c`) and `src/panelmsg.h` say what a firmware needs. In
short, a firmware adds:

- The module's two files, `panelmsg.h` and a `panelmsg.c` (v5, or v6 for QUIET), and a build switch. Switched off, the
  module is not compiled in.
- In the panel scan interrupt, `panelmsg_tick()` in place of the HAL's `fm1_input_tick()`: it runs the HAL's tick and
  reads what it changed.
- In the main loop, `panelmsg_poll()` just before the updater's `ota_service()`, and `panelmsg_update()` where the
  update session starts.
- Its name and version, `PANELMSG_FW_NAME` and `PANELMSG_FW_VERSION`, which IDENTITY sends.
- For QUIET (v6): `PANELMSG_QUIET(ms)`, defined before the include. It must return at once. The firmware ramps its own
  output to 0 and back where its audio is rendered, after the USB audio tap, and ends quiet itself once `ms` have
  passed. SLOOP 2.8.5 does this in `firmware/src/audio.c` (`out_quiet_block`) and connects it in
  `firmware/src/felucca.c` (`FELUCCA_OUT_QUIET`).
- In an app on fm1-base, in place of the scan hook above, `app/openpanel/op.c` and `op.h` (MIT OR MPL-2.0) place the
  module behind the platform's `plat.h` (`PANELMSG_WIRE_SUPPLIED`, `PANELMSG_FRAMES_ROUTED`), and the app's 1 kHz tick
  reads the scan. The same
  `op.c` is in the 14 releases above that have it: AMB-1, ATEK303, CHOPPAH, ECHOFIELD, h1, HADAL-1, HYP-1, LOAF BREAKER,
  LOOM-8 and Mutable Dreams. The source of any of them has both files.

The three patches in `firmwares/` are worked examples, and every build's source on les.audio is another. The comments
mention a SPEC.md. It is not part of this repository.

## What it costs

Measured on the three first builds in `firmwares/` (module v5), each against the same source built with Open Panel
switched off (which gives the maker's own file, below). RAM is `.data` + `.bss` as the build reports it. All three
have the FM-1's 581,564 B app slot. These numbers are for those three first builds only.

| Firmware | App image | RAM | Slot left |
|---|---|---|---|
| SLOOP 2.8.5 | 574,744 B (+2,924) | 59,932 B of 98,304 (+592) | 6,820 B |
| Skiff 2.6 | 580,088 B (+3,068) | 86,808 B of 94,208 (+592) | 1,476 B |
| Carnac OS 0.9.6 | 567,212 B (+3,120) | 73,548 B of 98,304 (+576) | 14,352 B |

## The three first builds (`firmwares/`)

These are the first three builds with Open Panel, as this repository first published them on 2026-11-15: SLOOP 2.8.5,
Skiff 2.6 and Carnac OS 0.9.6, each with module v5. Each folder holds a patch against the maker's release tag, the
build's `MODIFIED.md`, and a README naming the tag and commit. Les's current builds of those three releases carry later
changes too; their source and notes are in the table above.

Besides the module and its hooks (above), the patches add:

- Carnac OS: it reads the HAL's changes the same way in its own interrupt, so X0X's HAL is unchanged.
- The build script passes the switch, `BUILDING.md` lists it (SLOOP, Skiff), and `LICENSING.md` gets a row for Open
  Panel.
- Skiff only: while an app listens, `usb.c` keeps a USB MIDI packet the computer hasn't taken yet, where it would
  otherwise drop it after 20 ms. Without that, messages were dropped there without being counted. Its browser
  emulator gets one stand-in line.
- Carnac OS only: its installer page and `make_site.py` accept the version `0.9.6+`.

### Switching it on and off

Each firmware has a build switch. Switched off, the module is not compiled in. None of the three adds a menu setting:
built in, the module stays silent until an app says hello.

| Firmware | Switch | Default | What "off" gives |
|---|---|---|---|
| SLOOP 2.8.5 | `FELUCCA_OPEN_PANEL=0` or `1` in the build's environment (it needs `FELUCCA_OTA`, which is on) | on | The maker's `sloop-2.8.5.fwsc`, byte for byte (sha256 `b0446eff…`), with the compiler's date (`__DATE__`, shown on ABOUT) set to the maker's build day, Nov 4 2026 |
| Skiff 2.6 | `FELUCCA_OPEN_PANEL=0` or `1`, the FM-1 build only (an SMK-37 build leaves it out) | on | The maker's `skiff-2.6.fwsc`, byte for byte (sha256 `c5b97c5c…`), with the compiler's date set to the maker's build day, Nov 12 2026 |
| Carnac OS 0.9.6 | `--open-panel` to `build_fm1.py`, which then needs a version with a suffix (`0.9.6+`) | off | With `--release 0.9.6`, the maker's `carnac-0.9.6.fwsc`, byte for byte (sha256 `6d81a8d1…`) |

Each was measured by building the first build's source with the switch off and comparing with the file in the maker's
GitHub release.

What each of the three first builds sends as its name and version: SLOOP `SLOOP` and `SLOOP 2.8.5`; Skiff `Skiff` and
`v2.6`; Carnac OS `CARNAC OS` and `0.9.6+`.

### Building

All three build with the JieLi Linux toolchain and the JieLi AC79 SDK, set up as the maker's own build documentation
says. Each `MODIFIED.md` lists the environment its build used. In the commands below, `OP` is this repository's
folder.

SLOOP 2.8.5, to `build/felucca.fwsc`:

```sh
git clone https://github.com/isod89/sloop-fm1 && cd sloop-fm1
git checkout v2.8.5
git apply "$OP/firmwares/sloop-2.8.5/sloop-2.8.5-open-panel.patch"
cp "$OP/src/panelmsg.c" "$OP/src/panelmsg.h" firmware/src/
./build.sh
```

Skiff 2.6, to `build/skiff-2.6.fwsc`:

```sh
git clone https://github.com/illuminus5/skiff && cd skiff
git checkout v2.6
git apply "$OP/firmwares/skiff-2.6/skiff-2.6-open-panel.patch"
cp "$OP/src/panelmsg.c" "$OP/src/panelmsg.h" firmware/src/
./build.sh --release 2.6
```

Carnac OS 0.9.6, to `build/out/synth.fwsc` (X0X's tree needs LF line endings, as Carnac's README says):

```sh
git clone https://github.com/OwenKirby/carnac-os && cd carnac-os
git checkout v0.9.6 && git submodule update --init
git apply "$OP/firmwares/carnac-0.9.6/carnac-0.9.6-open-panel.patch"
mkdir -p src/hardware/openpanel
cp "$OP/src/panelmsg.c" "$OP/src/panelmsg.h" src/hardware/openpanel/
python3 src/hardware/build_fm1.py --x0x x0x-firmware --out build/out --release 0.9.6+ --open-panel
```

## The message format

The opening comment of `src/panelmsg.c` describes every message byte by byte, and the rules the module keeps;
`src/panelmsg-v6.c` adds QUIET to it. The opening comment of `src/panelmsg.h` describes the scan side and how a
firmware hooks it in.

## Licences

- **The module** (`src/`) is MIT OR MPL-2.0, at your option, Copyright (c) 2026 Grooveloom, Inc.: `LICENSE-MIT`,
  `LICENSE-MPL-2.0`. The notices in module v6 and earlier, which the releases above carry byte for byte, name
  Bitbazooka LLC; the next module version names Grooveloom, Inc.
- **`firmwares/`** changes GPL-3.0-only code, so it is GPL-3.0-only: `firmwares/LICENSE`. Each firmware stays under its
  maker's licence. Its `LICENSING.md` covers its own third-party parts, and the patch adds Open Panel's row there.

## Credits

Each firmware is its maker's work. The table above names each maker and links each upstream repository. For the three
patch folders:

- SLOOP by isod89, on Felucca by Hügelton Instruments: https://github.com/isod89/sloop-fm1
- Skiff by illuminus5, a fork of Felucca by Hügelton Instruments: https://github.com/illuminus5/skiff
- Carnac OS by OrbVorgis, https://github.com/OwenKirby/carnac-os, on X0X by Charles Vestal,
  https://github.com/charlesvestal/fm1-x0x

Questions about this repository: open an issue here.

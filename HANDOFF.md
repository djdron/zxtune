# Handoff

State of the `cmake` branch as of 2026-12-29. Update or delete this file when it gets outdated.

## What this fork is for

[djdron/zxtune](https://github.com/djdron/zxtune) is a fork of [vitamin-caig/zxtune](https://github.com/vitamin-caig/zxtune). Its purpose is player plugins based on the zxtune core:

- `apps/foo_input_zxtune` - foobar2000 component (Windows x86, x64, arm64ec; macOS universal)
- `apps/xmp-zxtune` - XMPlay plugin (Windows x86 only, XMPlay itself is 32-bit)

All the work is in the `cmake` branch (default). Upstream uses its own makefiles, the fork adds CMake files next to them. `AGENTS.md` and `.agents` come from upstream and describe the upstream workflow.

## Current state

- Based on upstream `r5112` (`c94a1d16d`, 2026-10-02).
- foobar2000 component 0.0.11 is [published](https://www.foobar2000.org/components/view/foo_input_zxtune) on 2026-12-29.
- XMPlay plugin is ported from the 2015 code. The version in `cmake` is rev.5, it adds the options page. It is released when the tag `xmp-zxtune-rev5` exists.
- The `fb2k-component` of 0.0.11 is built from `fd324a7e6`: [artifacts](https://github.com/djdron/zxtune/actions/runs/52594217287). Only this file was changed after it.

## Layout

| Path | Contents |
|---|---|
| `apps/zxtune_plugin/` | Code shared by both plugins. Start here when the core API changes |
| `.../zxtune_plugin.cmake` | Compiler options, list of core and 3rdparty libraries. Included after `project()` |
| `.../zxtune_player.h` | Player wrapper: rendering, seeking, service creation |
| `.../zxtune_register_plugins.cpp` | Registration of format groups |
| `.../zxtune_file_types.cpp` | Supported extensions, built from the plugins list plus manual additions |
| `.../zxtune_options.h` | Options interface, every plugin implements it |
| `apps/foo_input_zxtune/src/foo_options.cpp` | Options in Preferences / Advanced / Decoding / ZXTune |
| `apps/foo_input_zxtune/dist/` | Changelog and list of extensions, packed into the component |
| `apps/foo_input_zxtune/test/` | Minimal foobar2000 replacement for Linux: plays files with the component code, prints info and hash of the sound. Not used in CI |
| `apps/xmp-zxtune/src/xmp_options.cpp` | Options of the XMPlay plugin: table of options, loading and saving in the config store of XMPlay |
| `apps/xmp-zxtune/src/xmp_options_page.cpp` | Options page, plain WinAPI. The dialog must have resource ID 1000 |
| `apps/xmp-zxtune/test/xmp_host.cpp` | Minimal XMPlay replacement: loads the DLL, plays files, checks results. Used in CI |

`CMakeLists.txt` of `apps/zxtune123` and `apps/libzxtune` are stale and were not built.

## Building

The code is built with clang only (ClangCL on Windows). MSVC doesn't support the GNU string literal operator templates used in the core.

```sh
# foobar2000, Windows: -A Win32 | x64 | ARM64EC
cmake -S apps/foo_input_zxtune -B build -A x64 -T ClangCL -DFOOBAR_SDK_ROOT=<sdk> -DWTL_ROOT=<wtl>
# foobar2000, macOS
cmake -S apps/foo_input_zxtune -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES=arm64 -DFOOBAR_SDK_ROOT=<sdk>
# XMPlay
cmake -S apps/xmp-zxtune -B build -A Win32 -T ClangCL -DXMPLAY_SDK_ROOT=<sdk>
```

- On Linux the same `CMakeLists.txt` builds only the test host `foo_host`, see [below](#comparing-the-sound).
- Runtime is static (`/MT`). SDK libraries should be built beforehand in the `Release-Static` configuration, or set `FOOBAR_SDK_CONFIG`.
- The exact steps, including the SDK build, are in `.github/workflows`.

## Windows 7

XMPlay and foobar2000 work on Windows 7, but the runtime library of MSVC 14.51+ doesn't support it: `std::chrono::system_clock` (used by openmpt) imports `GetSystemTimePreciseAsFileTime`. `apps/zxtune_plugin/zxtune_win7.cpp` replaces this import, `.github/scripts/check_win7.ps1` checks the imports in CI. Not tested on real Windows 7. If a new version of MSVC imports something else, add it to both files.

## CI

- `foo_input_zxtune.yml` builds all the platforms and packs `fb2k-component`. `xmp-zxtune.yml` builds the DLL and plays all the files from `samples` with it (at least 116 should have sound).
- Both run on every push to any branch. A new push cancels the running build of the same branch, and a cancelled macOS job doesn't save its cache.
- macOS jobs use the Xcode compilation cache: about 40 minutes without it, 3-10 with it. The cache depends on the Xcode version. Other branches see only their own cache and the one of the default branch. The 1 GB size limit has not been reached yet, so it's untested.
- `macos-26-intel` runners are sometimes unavailable: jobs are cancelled after 15 minutes with "The job was not acquired by Runner of type hosted". It's not a code problem, use *Re-run failed jobs*.
- SDK checksums are pinned in the workflows. The XMPlay SDK link always points to the latest version, so update `SDK_SHA256` when it changes.

## Releases

`release.yml` publishes GitHub releases by tags: `foo_input_zxtune-0.0.12` for the foobar2000 component, `xmp-zxtune-rev5` for the XMPlay plugin.

1. Change the version: `DECLARE_COMPONENT_VERSION` in `foo_input_zxtune.cpp` and two `MACOSX_BUNDLE_*VERSION*` lines in `CMakeLists.txt`, or `about_short` in `xmp_zxtune.cpp` and two lines in `xmp_zxtune.rc`. The workflow compares them with the tag.
2. For foobar2000 add the `## 0.0.12` section with the list of changes to `README.md`, for XMPlay it is `## XMPlay plugin rev.5`. It becomes the text of the release.
3. Push the tag. The plugin is built from the tagged commit and published.
4. Upload the same file to foobar2000.org, there is no automation for it.

Release of 0.0.11 was tagged before this workflow appeared. For such tags run the workflow by hand: *Actions / release / Run workflow*, with the existing tag and id of the build of the same commit. The files of that build are published as is.

## Merging upstream

1. Merge the release tag (or `develop`) into a branch made from `cmake`.
2. Compare changed `Makefile`s of `src/*` and `3rdparty/*` with the `CMakeLists.txt` files: new sources, new libraries, defines.
3. Fix API calls in `apps/zxtune_plugin`, then in both plugins.
4. Register new format groups in `zxtune_register_plugins.cpp`, check the extensions.
5. Update version strings ("based on r..."), `README.md` and `dist/changelog.txt`.
6. [Compare the sound](#comparing-the-sound) of `samples` before and after.

Before fixing a bug in the core, check if it's already fixed in upstream `develop`, and take that fix if it can be applied separately.

Expected conflicts, take the upstream versions:

- `aym_base.cpp`, `turbosound.cpp`, `dac_base.cpp`, `saa_base.cpp`, `tfm_base.cpp` in `src/module/players`: renderers are replaced with `FramedRenderer`, our check for the end of track in `SetPosition` is not needed anymore.

- `src/module/players/external/xmp.cpp` is rewritten in `develop`, our fix (`State = {}`) is not needed anymore.
- `src/module/players/external/openmpt.cpp` is rewritten too, but `MAX_DURATION` is still 1 hour there. Set 4 hours again, `no return.ftm` from Modland is 3 hours long because of nested repeats.
- `src/module/players/external/openmpt.cpp`: keep `StartrekkerHolder` (`.nt` / `.as` companion files of Startrekker AM modules, see `Module::CompanionFile`). It needs the `load.startrekker_instruments` ctl, which is our patch of `3rdparty/openmpt` (`libopenmpt_impl.cpp`, `Sndfile.h`, `Load_mod.cpp`). Only foobar2000 and XMPlay plugins look for companions.
- `src/formats/chiptune/digital/abysshighestexperience.cpp` is already the same as in `develop`.

## Comparing the sound

```sh
# Ubuntu 24.04: apt install clang libc++-dev libc++abi-dev cmake ninja-build
cmake -S apps/foo_input_zxtune -B build -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DFOOBAR_SDK_ROOT=<sdk>
ninja -C build foo_host
find samples -type f ! -name '*.mak' | sort | tr '\n' '\0' | xargs -0 build/foo_host > new.txt
```

- Do the same for the old revision and compare the outputs with `diff`. Both should be built with the same compiler and flags, otherwise hashes can differ without a reason.
- openmpt uses one random generator for dithering and random effects, so hash of a module can depend on the files played before it. Run `foo_host` for every file separately (`xargs -0 -n 1`) if the list of files is changed. A few modules with random effects still differ when the number of openmpt calls changes.
- Every track is played for 8 seconds from the start, 2 from the middle and 1 from the start again, so changes in other places are not noticed. It does not check that seeking gets to the right position or that the end of track is reached.
- `foo_host --set fade_in=2 <files>` plays with changed options, `--options` prints the options tree, `--info` prints the version and extensions.
- Revisions before the one that added `foo_host` don't have it: copy `test/` and the Linux parts of `apps/foo_input_zxtune/CMakeLists.txt` and `3rdparty/openmpt/CMakeLists.txt` there.

## Options of the XMPlay plugin

- They are stored in the `ZXTune` section of `xmplay.ini`. `DisabledFormats` has 8-digit hashes (FNV-1a of ID and description), so a format gets enabled again if its description is changed.
- `XMPFUNC_REGISTRY::GetString` returns the size without the terminating zero, but the buffer needs a place for it. The last hash lost its last digit because of that, `xmp_host` does the same now.
- The page is 262x214 dialog units, it fills the whole options window of XMPlay (checked with 100% scale and HiDPI). The sample in the SDK is only 175 units high, so it's possible that old versions of XMPlay have a smaller window.
- Sound options are applied while playing: the page changes `OptionsVersion()`, then `process()` calls `PlayerWrapper::ApplyOptions()` in the playing thread, and the core players track changes of parameters themselves. Default duration, silence detection and fading are set up when the track is opened, so they are used from the next one. The foobar2000 component does the same, but it has no notifications: `decode_run` calls `ApplyOptions()` every 0.1 s, only for playback, not for converting. Unchanged values don't change the version of parameters, so it's cheap. Only the options used when the track is opened have the `needs_restart_playback` flag there.
- Stereo separation is common for both plugins: `PlayerWrapper::MixStereo()` mixes the final output, 100% keeps it unchanged. The slider exists only in XMPlay, because Advanced Preferences of foobar2000 have no such control. The right part of the page has no space left for new options.
- Files with several tracks are opened by separate archive plugins with the same ID as the player ones. Disabling should filter both, see `MultitrackPluginsFilter` in `zxtune_register_plugins.cpp`.

## Fixes sent to the authors

| Pull request or issue | Contents |
|---|---|
| [vitamin-caig/zxtune#2313](https://github.com/vitamin-caig/zxtune/pull/2313) | NCSF crash, AMF (ASYLUM) and FMT detection, LIQ samples, V2M sound, silent KSS. Merged on 2026-12-30 |
| [vitamin-caig/zxtune#2316](https://github.com/vitamin-caig/zxtune/pull/2316) | All the tracks of multitrack SAP files, wrong sound after seeking back. Branch `upstream-sap`, keep it until the PR is closed |
| [vitamin-caig/zxtune#2317](https://github.com/vitamin-caig/zxtune/pull/2317) | Silent HES files from CD games, write past the end of buffer in HES ADPCM. Merged on 2026-12-30 |
| [vitamin-caig/zxtune#2320](https://github.com/vitamin-caig/zxtune/pull/2320) | Follow-up to #2317: unmapped memory in HES. Merged on 2026-12-30 |
| [vitamin-caig/zxtune#2322](https://github.com/vitamin-caig/zxtune/pull/2322) | SSF files with empty program section. Branch `upstream-ssf`, keep it until the PR is closed |
| [vitamin-caig/zxtune#2318](https://github.com/vitamin-caig/zxtune/pull/2318) | Hang after seeking to the end of streamed tracks, wrong position after seeking in SID and in GME based formats. Branch `upstream-seek`, keep it until the PR is closed |
| [vitamin-caig/zxtune#2319](https://github.com/vitamin-caig/zxtune/pull/2319) | Click at the start of GSF tracks, rest of the old sound after seeking back, use after free while opening VGM and S98. Branch `upstream-sound`, keep it until the PR is closed |
| [vitamin-caig/zxtune#2324](https://github.com/vitamin-caig/zxtune/pull/2324) | Silent GSF rips which hang if EEPROM works. Branch `upstream-gsf-eeprom`, keep it until the PR is closed |
| [vitamin-caig/zxtune#2325](https://github.com/vitamin-caig/zxtune/pull/2325) | Silent GBS files with both vblank and timer interrupts. Branch `upstream-gbs-interrupts`, keep it until the PR is closed |
| [vitamin-caig/zxtune#2326](https://github.com/vitamin-caig/zxtune/pull/2326) | GT2, Astroidea XMF, Dynamic Studio and compact DSMI modules. Branch `upstream-openmpt-formats`, keep it until the PR is closed |
| [vitamin-caig/zxtune#2327](https://github.com/vitamin-caig/zxtune/pull/2327) | NSF files of Famicom Disk System with load address below 0x8000. Branch `upstream-nsf-fds`, keep it until the PR is closed |
| [vitamin-caig/zxtune#2328](https://github.com/vitamin-caig/zxtune/pull/2328) | Files of old TFM Music Maker saved in 2009-2010. Branch `upstream-tfe`, keep it until the PR is closed |
| [vitamin-caig/zxtune#2329](https://github.com/vitamin-caig/zxtune/pull/2329) | MED4 and EMOD loaders of libxmp. Branch `upstream-med4-emod`, keep it until the PR is closed |
| [vitamin-caig/zxtune#2330](https://github.com/vitamin-caig/zxtune/pull/2330) | Exact seeking in modules played by libxmp. Branch `upstream-xmp-seek`, keep it until the PR is closed |
| [vitamin-caig/zxtune#2331](https://github.com/vitamin-caig/zxtune/pull/2331) | OpenMPT modules up to 4 hours. Branch `upstream-openmpt-duration`, keep it until the PR is closed |
| [vitamin-caig/zxtune#2332](https://github.com/vitamin-caig/zxtune/pull/2332) | VTX files with player frequency up to 200 Hz. Branch `upstream-vtx-200hz`, keep it until the PR is closed |
| [libgme#182](https://github.com/libgme/game-music-emu/issues/182), [libgme#183](https://github.com/libgme/game-music-emu/issues/183) | Issues about the same HES problems in upstream GME, where ADPCM is not connected to the output at all. Don't send patches there: `AGENTS.md` of libgme forbids AI-generated code |
| [pfusik/asap#6](https://github.com/pfusik/asap/pull/6) | **Rejected**: the author thinks that broken files should be fixed instead of the player. Opening of SAP files calling SETVBV and with CR line ends. In `cmake` it is patched directly in the generated `3rdparty/asap/asap.c`, don't lose it when ASAP is updated from upstream |
| [farbrausch/fr_public#110](https://github.com/farbrausch/fr_public/pull/110) | V2M FM oscillators |
| [jgilje/v2m-player#24](https://github.com/jgilje/v2m-player/pull/24) | V2M FM oscillators, merged |

The same fixes are already in `cmake`.

Already fixed in `develop` in a different way:

- Burst of full volume sound in the last frame of tracks with fadeout. `pipeline.cpp` has the upstream fix now (its part of `7d8d55123`).
- Hang of frame based players (AY, digital, TFM, SAA) after seeking to the end. The upstream fix is a part of the big rework (`FramedRenderer`, `736bf6006` and commits it depends on), so there is our own small one.

Found in `develop` while testing, not reported: `AYMD39.ay` and `SongInLines5.ay` throw an exception when played after seeking to the end (`ChunksCache::Add` gets a chunk older than the previous one). There is no such problem in `cmake`.

## To do

- [ ] Finish checking both plugins in the real players and on Windows 7. They were tested mostly with test hosts. XMPlay: seeking to the very end of track (it hung once in Contra Advance minigsf, fixed in `dedf84f73`), seeking in SID and NSF, subsongs, info windows, who opens MOD/XM/IT/S3M. foobar2000: a playlist made with 0.0.10. Already checked in foobar2000: V2M, SAP, HES, minigsf (in a folder and in 7z), preferences, no noise between GSF tracks. A piece of the previous track in XMPlay with Bluetooth headphones is not a plugin problem: it happens with mp3 and flac too.
- [ ] Merge `pr-review` (fixes made after the review of the upstream PRs: GSF DC offset, short SID skips, HES unmapped memory, SAP seeking) when the author answers, and add it to the changelog of 0.0.12.
- [ ] `3rdparty/xmp` is an old libxmp, updating it would fix a lot in MED2-4 loaders. Loop, sample length and sanity fixes of `med4_load.c` were taken from the current one, but higher bits of the instrument number in MED4 and instrument numbers in EMOD are wrong there too: candidates for PRs to libxmp.
- Merges to `cmake`: fast-forward (rebase the branch first if needed), no merge commits.
- Silent HES from Modland are damaged files, not bugs: `bloody wolf.hes` has reversed order of bits in all the banks, `cosmic fantasy 4.hes` has a broken return from the init code (3 bytes at 0x13A). Copies from hes.joshw.info play well. `dizzy-secret.mod` (Startrekker AM) uses only empty samples.
- `foo_reload_info.cpp`: menu command which reads every archive once (`archive_list_` with readers + `add_hint_forced_reader`), libraries of mini* files are kept in `FilesCache` while it works. Tested only with an imitation of the player. `pfc::scan_filename` does not know about `|` in `unpack://` paths on macOS, use `FileNamePos`.
- Tags of both plugins are prepared in `apps/zxtune_plugin/zxtune_tags.cpp`. `Program` property is the name of the game for console formats (Album) and the tracker for the rest (`tool` in foobar2000, never `PERFORMER`: `%artist%` takes it if there is no `ARTIST`). `xsf_metainformation.cpp` differs from `develop`: the game is always in `Program`, not in the comment.
- GSF: EEPROM of the emulated console always reads as 0 (`GBASavedataReadEEPROM`), rips rely on it. Our patch of `3rdparty/mgba`, keep it when the library is updated.
- GBS: bit 6 of the timer mode (`(mode & 0x78) == 0x40`) means interrupt handlers at load address + 0x40 (vertical blank) and + 0x48 (timer). Our patch of `3rdparty/gme` (`Gbs_Core`), libgme does not accept code written by AI.
- `src/core/plugins/players/external/openmpt_base.cpp`: GT2, XMF, `DSm` and compact `DMF` are added here, not in `develop`.
- [ ] Crashes on damaged files (`xsf: fix crashes on broken files` and the next 4 commits). Most of them are in `3rdparty`, don't lose them when a library is updated. Found by opening and playing of files with cut end and changed bytes under AddressSanitizer. Branches for upstream are ready, one commit each: `upstream-xsf-broken`, `upstream-v2m-broken`, `upstream-hvl-broken`, `upstream-liq-bounds`, `upstream-gym-broken`. Send the PRs when the author handles #2324-#2332.
- [ ] Startrekker AM companion files (`.nt`, `.as`) are only here: they need changes in the upstream applications, ask the author first.

## Ideas

- **Replace the V2M engine with [V2 Redux](https://github.com/spheenik/v2redux)** (CC0), planned for 0.0.12. It plays every format version with the engine of its time. Checked: v6 files are the same as rendered by `v2/synth.asm`, v5 ones have the same spectrum as `genthree/_viruz2a.asm` (both are in [farbrausch/fr_public](https://github.com/farbrausch/fr_public)). Speed is close to the current one: 3.1 s against 2.3 s for 184 s of sound. `swell.v2m` is v5, the exact engine build for it is unknown.

## Known issues

- Old KSS files (`KSCC` signature) don't store tracks count, so all 256 are shown. About 3/4 of them are empty, repeated or garbage. Searching for the real ones was tried and rejected: it requires running the player code of every track, 0.25 s per file and up to 6 s, too slow for scanning.
- V2M files of format v5 and older have 1-2.5 dB less bass than in the original demos (6 dB for `fr027`), other differences are possible too. They are converted to v6 and played by the v6 engine, which has DC filters that the old ones didn't have. See ideas.
- HES files don't store tracks count too, so all 256 are shown (32 before). All 421 HES files from Modland were checked (6 s of every track), the only silent one is `final lap twin.hes`: its player starts the track and stops it in the same frame, because the variable at `$25A9` is not set by the rip and is 0 in cleared memory (with `$7F` there it plays). It's a problem of the rip, not fixed. `cychorider.hes` has only one track.
- Atari files were checked with the whole [ASMA](https://asma.atari.org/) collection of 2025-12-20: ASAP loads all 6323 SAP. Three of them (`Greenmon`, `Hello`, `Ray` by Artur Jurgawka) have an empty second track, it is empty in the files.
- Banks with HES data are writable now (`Hes_Core::set_mmr`), because data of CD games is loaded to RAM. HuCard games have ROM there, but the file doesn't say which one it is. Some tracks of about 25 other files sound different because of that, almost all of them have high (wrong) numbers.
- Not supported variants found on Modland: GYM packed with `EZPK`, `waltz.cop` with an unknown Sam Coupe player, MMD3 without samples.
- Not tested, no files found: DTT, J2B, STIM, STX.

## Test files

- Last check on 2026-12-28: 1070 random files of 129 groups from Modland, no crashes and hangs.
- 2026-12-29: random seeking, including the end of track, on 900 files, and on `samples` with address and undefined behavior sanitizers. No crashes and hangs, no memory errors except harmless out of range reads in `fmopn.c` and `Z80_Cpu_run.h` (indexes stay inside of the same structure). The test was not committed.
- 2027-01-02: all the STC (3674), ASC, STP, SQT, PSC, PT1, PSM, FTC, GTR, ST1, ST3 and VT2 files of Modland, 234 VGZ for all the systems and 1700 random files of other formats. Not opened on purpose: `part 6.stc`, `film editor demo.sap`, `debilizator 1 pytadlo o in.sap` are damaged, `thx 2pg.asc` has shortened tables, 5 `st11` files have garbage in unused samples and positions. Not supported: FLS, FXM, YM with digital drums (`MIX1` and `YM5` / `YM6` with samples), COP with compiled player (`01 ?? 00 3e ff 32 01 80`, 9 files), MoonSound VGM need the YRW801 ROM.
- Extensions of the files played by a plugin should be registered in `zxtune_file_types.cpp` if they differ from its ID. To find the lost ones, play 2-3 files of every extension from the Modland index and look for `ours=0` in the output of `foo_host`.
- Text format of Vortex Tracker 2.5+ is described by its [sources](https://github.com/Volutar/vortextracker), `LoadModuleFromText` and `VTM2TextFile` in `trfuncs.pas`.
- [Modland](https://ftp.modland.com/pub/modules/), index of all the files is in [allmods.zip](https://ftp.modland.com/allmods.zip).
- Console rips: `psf`, `psf2`, `usf`, `gsf`, `2sf`, `ssf`, `dsf`, `s98` subdomains of joshw.info.
- V2M reference is the original `v2/synth.asm` from [farbrausch/fr_public](https://github.com/farbrausch/fr_public). It can be assembled with nasm as 32-bit code and linked instead of `synth_core.cpp`.

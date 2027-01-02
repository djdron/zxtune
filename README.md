## ZXTune is open-source crossplatform chiptunes player.

Official page is https://zxtune.bitbucket.io

Based on ZXTune Player (C) 2008 - 2026 by Vitamin/CAIG, https://github.com/vitamin-caig/zxtune

r5112

foobar2000 plugin by djdron (C) 2013 - 2026.

https://github.com/djdron/zxtune/tree/cmake

https://www.foobar2000.org/components/view/foo_input_zxtune

ZX tunes archive: http://zxtunes.com/authors_list.php?&ln=eng

Adds decoding support for various audio formats.

# Supported features:
- ## AUDIO FORMATS
  - ### AY/YM
    Registers dumps
    - Amstrad AYC (AYC)
    - PSG Stream (PSG)
    - StSound Project/Leonard/Oxygen (YM)
    - Vortex Project/V_Soft (VTX)
    
    Memory dumps
    - AY/EMUL (AY)
    
    Trackers
    - Fast Tracker v1.xx (FTC)
    - Global Tracker v1.xx (GTR)
    - Pro Sound Creator v1.xx (PSC)
    - Pro Sound Maker (PSM)
    - Pro Tracker v1.x/2.x/3.x (PT1/PT2/PT3)
    - Sound Master v0.xx/1.xx-2.xx (AS0/ASC)
    - Sound Tracker Pro compiled (STP)
    - Sound Tracker v1.x compiled/uncompiled (STC/ST1)
    - Sound Tracker v3.x uncompiled (ST3)
    - SQ-Tracker (SQT)
    - TurboSound Container (TS)
    - Vortex Tracker II (TXT/VT2)

  - ### DIGITAL FORMATS
    ZX Spectrum
    - Chip Tracker v1.xx (CHI)
    - Digital Music Maker (DMM)
    - Digital Studio AY/Covox (DST)
    - Extreme Tracker v1.xx (ET1)
    - ProDigiTracker v0.xx (PDT)
    - Sample Tracker (STR)
    - SQ Digital Tracker (SQD)

    PC
    - Astroidea XMF (XMF)
    - Asylum Music Format v1.0 (AMF)
    - Chuck Biscuits / Black Artist (CBA)
    - Composer 667 (667)
    - Composer 669/UNIS 669 (669)
    - Composer 670 (C67)
    - Davey W Taylor's FM Tracker (FMT)
    - Digital Sound Interface Kit RIFF (DSM)
    - Digitrakker (MDL)
    - Disorder Tracker 2 (PLM)
    - DSMI Advanced Module Format (AMF/DMF)
    - Dynamic Studio Professional (DSM)
    - EasyTrax (ETX)
    - Epic MegaGames MASI (PSM)
    - Extreme's Tracker (AMS)
    - Farandole Composer (FAR)
    - Fast Tracker II (XM)
    - Funktracker (FNK)
    - Galaxy Sound System (J2B)
    - Generic Digital Music (GDM)
    - His Master's Noise (MOD)
    - Hively Tracker (HVL)
    - Imago Orpheus v1.0 (IMF)
    - Impulse Tracker (IT)
    - Liquid Tracker (LIQ)
    - Liquid Tracker NO (LIQ)
    - Mad Tracker 2.xx (MT2)
    - Multitracker (MTM)
    - Poly Tracker (PTM)
    - Real Tracker (RTM)
    - Scream Tracker 2 (STM)
    - Scream Tracker 3 (S3M)
    - Slamtilt (STIM)
    - STMIK 0.2 (STX)
    - Ultra Tracker (ULT)
    - Un4seen MO3 (MO3)
    - Velvet Studio (AMS)
    - Viruz II Synthesizer (V2M)
    - X-Tracker (DMF)

    Amiga
    - Abyss' Highest eXperience (AHX)
    - ChipTracker (KRIS)
    - DIGI Booster (DBM)
    - DigiBooster Pro (DBM)
    - Face The Music (FTM)
    - Future Composer 1.0-1.4 (FC)
    - Game Music Creator (GMC)
    - Images Music System (IMS)
    - MED 1.12/2.00/2.10 (MED)
    - OctaMED (MED)
    - Oktalyzer (OKT)
    - Protracker 3 (PT36)
    - Protracker Studio (PSM)
    - Protracker/Compatible (MOD)
    - PumaTracker (PUMA)
    - Quadra Composer (EMOD)
    - SoundFX v1.3/2.0 (SFX)
    - Soundtracker 2.6/Ice Tracker (MTN)
    - Soundtracker Pro II (STP)
    - Soundtracker/Compatible (MOD)
    - Startrekker (MOD)
    - Symphonie (SYMMOD)

    Atari
    - Digital Tracker (DTM)
    - Graoumf Tracker (GTK)
    - Graoumf Tracker 2 (GT2)
    - TCB Tracker (TCB)

    Acorn
    - Desktop Tracker (DTT)
    - Digital Symphony (DSYM)

  - ### YM2203/TURBOFM
    Registers dumps
    - TurboFM Compiled (TFC)
    - TurboFM Dump (TFD)

    Trackers
    - TFM Music Maker v0.1-1.2/1.3+ (TF0/TFE)

  - ### PHILIPS SAA1099
    - E-Tracker (COP)

  - ### COMMODORE MOS6581
    - C64 RSID/PSID (SID)

  - ### NES/SNES
    - Extended Nintendo Sound Format (NSFE)
    - NES Sound Format (NSF)
    - SNES SPC700 (SPC)

  - ### Nintendo DS
    - Nintendo DS Sound Format (2SF)
    - Nitro Composer Sound Format (NCSF)

  - ### Nintendo Ultra64
    - Nintendo Ultra64 Sound Format (USF)

  - ### PLAYSTATION
    - Portable Sound Format (PSF)

  - ### PLAYSTATION 2
    - Portable Sound Format 2 (PSF2)

  - ### SEGA DREAMCAST
    - Sega Dreamcast Format (DSF)

  - ### SEGA SATURN
    - Sega Saturn Format (SSF)

  - ### GAMEBOY
    - GameBoy Sound (GBS)

  - ### GameBoy Advance
    - GameBoy Advance Sound Format (GSF)

  - ### ATARI
    - Raster Music Tracker (RMT)
    - Slight Atari Player (SAP)

  - ### TURBOGRAFX
    - Home Entertainment System (HES)

  - ### MULTIDEVICE
    - Genesis YM2612 (GYM)
    - MultiTrackContainer (MTC)
    - Sound 98 (S98)
    - Video Game Music (VGM)

  - ### MSX HOME COMPUTER
    - Konami Sound System (KSS/KSSX)

- ## CONTAINER FORMATS
  - ### Packers
    - ASC LZS Packer
    - CharPres
    - Code Cruncher v3
    - Compressor Code v4/v4+
    - DataSqueezer
    - ESV Cruncher
    - GamePacker v1/v1+
    - Hrum
    - Hrust v1.x/2.x
    - LZH Packer v1/v2
    - MegaLZ
    - MicroSpace Packer
    - Pack v2
    - Powerfull Code Decreaser v6.1/6.1i/6.2
    - Trush
    - Turbo-LZ/Turbo-LZ+

  - ### Archivers
    - HRiP
    - ZXZip

  - ### Disk images
    - DSK
    - FullDiskImage
    - Hobeta
    - SCL
    - TeleDisk
    - TRD

  - ### Snapshots
    - SNA
    - SZX
    - Z80

# Options:

Preferences / Advanced / Decoding / ZXTune:
- Default track duration, stop after silence, fade in/out
- Sample interpolation for digital music (MOD, S3M, XM, IT etc.)
- Stereo separation: from original sound (100%) to mono (0%), useful for tracks with hard panned channels
- AY/YM: clock rate, chip type, channels layout, interpolation
- SID: filter emulation, interpolation
- SAA1099: clock rate, interpolation

Changes are applied while playing, except default duration, silence and fading: playback is restarted for them. Parameters stored in the track itself (e.g. chip clock rate in YM/VTX) have priority over options.
Use "Reload info from file(s)" for already added tracks after changing default duration.

XMPlay plugin has the same options in Options / Decoders / ZXTune. Formats which should be played by XMPlay itself or by other plugins can be disabled there too, it requires restart of XMPlay. Other options are applied while playing, except default duration, silence and fading: they are used from the next track.

# Changelog:

## XMPlay plugin rev.5
- [+] Options page: Options / Decoders / ZXTune
- [+] Formats can be disabled, so they are played by XMPlay itself or by other plugins
- [+] Options of sound: AY/YM, SID, SAA1099, interpolation, stereo separation. They are applied while playing
- [+] Default track duration, stop after silence, fade in/out

## 0.0.12
- [+] Stereo separation option
- [*] Sound options are applied without restart of playback
- [*] Fixes from the latest zxtune sources:
  - sound of ASC Sound Master, Sound Tracker Pro, Fast Tracker, ProDigiTracker, Pro Tracker 2 and 3 modules (slides, noise, retrigger)
  - opening of some Fast Tracker and SPC files
- [*] Fixed opening of SSF files where all the data is stored in libraries (e.g. Nights Into Dreams)
- [*] Fixed disabling of formats with several tracks in a file (SID, NSF, SAP, HES, GBS, KSS etc.) in Preferences
- [*] Fixed sound of MED4 modules: silence instead of some samples, wrong notes for instruments above 15, samples longer than 64 KB, multi-octave samples
- [+] Synthesized instruments in Startrekker AM modules, companion file should be in the same folder (e.g. `name.mod.nt` for `name.mod`)
- [+] Supported Graoumf Tracker 2 (GT2), Astroidea XMF, Dynamic Studio Professional (DSM) and compact DSMI (DMF) formats, ADSC extension of AudioSculpture modules
- [+] More information about tracks: name of the game in Album, date, names of samples in Comment (if the module has no comment), platform in Details
- [+] Library / Reload info of ZXTune files: updates information about all the files of the library played by the component. Every archive is read only once, so it is much faster for solid 7z and rar
- [*] macOS: fixed opening of minigsf, minipsf etc. from the root folder of archives
- [*] Name of the tracker is shown in Details (Tool) instead of Performer: foobar2000 used it as the artist if the real one is unknown. Information about already added files is not updated automatically, neither by rescan of the library nor by adding the folder again: use Library / Reload info of ZXTune files, or Tagging / Reload info for the tracks which are not in the library
- [*] Fixed silence in GBS files which use both vertical blank and timer interrupts (e.g. Little Nicky, Noobow, Yu-Gi-Oh! Dark Duel Stories)
- [*] Fixed silence in some GSF sets (Mario & Luigi: Superstar Saga, Payback)
- [*] Fixed missing instruments in EMOD modules
- [*] Fixed opening of NSF files for Famicom Disk System and TFM Music Maker 0.5 files saved in 2009-2010
- [+] Supported text modules of Vortex Tracker 2.5 and newer (VT2), including TurboSound ones and modules for other frequencies of the chip
- [*] Fixed opening of .vgz files, the extension was lost in 2020. Also added .rsid, .stp2, .st11, .st13, .dsyn and .as3m
- [*] Fixed opening of Sound Tracker modules (STC) with "SOUND TRACKER COMPILATION OF" and "KSA SOFTWARE COMPILATION OF" text inside, title and author are taken from it. Also fixed some uncompiled modules (ST1) and packed YM files
- [*] Fixed seeking in MED, LIQ, EMOD, FNK, DTT, STX and STIM modules (got to the beginning of the pattern, up to a minute earlier)
- [*] Fixed crashes and hangs on damaged files (GSF, 2SF, USF, PSF2, AHX, HVL, V2M, LIQ, MED, GYM, RMT)

## 0.0.11
- [+] Playback options in Preferences / Advanced / Decoding / ZXTune
- [+] macOS x64 platform support
- [+] latest foobar2000 SDK used (2026-12-03)
- [*] Windows: foobar2000 v2.0 or newer is required
- [*] Fixed opening of .mtn and .pt36 files
- [*] Fixed opening of .minipsf, .minipsf2, .miniusf, .minigsf, .mini2sf, .minincsf, .minissf and .minidsf files
- [*] Fixed loading of additional files (.psflib, .gsflib, .2sflib etc.)
- [*] Fixed crash on some NCSF tracks
- [*] Fixed sound of V2M tracks with FM oscillators
- [*] Fixed opening of some SAP files (Atari OS calls, damaged line ends)
- [*] Fixed opening of HVL files without some sample names
- [*] Fixed opening of VTX files with high player frequency
- [*] Fixed silent KSS files (MoonBlaster music and others)
- [*] Fixed silent HES files from CD games (Cal II, Xak I & II) and memory corruption on some HES tracks
- [*] Fixed wrong sound or crash after seeking back in some SAP tracks
- [*] Fixed click at the start of some GSF tracks and rest of the previous sound after seeking back
- [*] Fixed short burst of full volume sound at the end of tracks with fadeout (GSF, PSF, SPC etc.)
- [*] Fixed hang after seeking to the very end of track (most of formats)
- [*] Fixed seeking in NSF, NSFE, GBS, KSS, HES and GYM (got to the half of the requested position) and SID (got twice as far)
- [*] Fixed usage of freed memory while opening VGM and S98 files
- [+] All the tracks of KSS, HES and SAP files are available
- [*] Tracks up to 4 hours are supported for tracker formats, long ones are started faster
- [*] The last 23 ms of tracks are not dropped anymore
- [*] Fixed random silence or immediate end of DTT, EMOD, FNK, LIQ, MED, STIM and STX tracks
- [*] Fixed opening of AMF (ASYLUM) and FMT files
- [*] Fixed playback of LIQ tracks with looped 16-bit samples
- [+] Supported .mmd0, .mmd1, .mmd2, .mmd3, .digi, .smod and .mms extensions

All features from upstream included:

Rev5112 from 02.10.2026
- [*] Speedup raw scaner

Rev5110 from 22.09.2026
- [+] Supported 667, CBA, ETX, FC, FTM, GMC, KRIS and PUMA formats playback (since 0.0.10)
- [*] Fixed playback, hanging and crashes for 2SF, USF and SSF/DSF files
- [*] Fixed crash on TFE modules with empty patterns
- [*] Fixed duration of corrupted SPC tracks
- [*] Improved support of TeleDisk images

Previous versions: https://www.foobar2000.org/components/view/foo_input_zxtune/releases

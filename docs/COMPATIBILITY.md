# CipherLynx v0.2 — ROM compatibility

## Results

| Configuration | Startup pass | Fail | Not applicable |
|---|---:|---:|---:|
| Original BIOS | 119 | 0 | 0 |
| Alternate BIOS | 119 | 0 | 0 |
| No BIOS | 3 | 0 | 116 |

**119/119 (100%) observed title-screen or equivalent startup compatibility with either firmware dump.** Three BS93 executables pass without firmware; 116 ordinary LNX images are not BIOS-optional. Every supplied game image was attempted in each of the three modes (357 fresh launches). Two BIOS files in the collection are firmware, not game entries. Alternate dumps, demos and prototypes are counted separately.

## Method

- Release candidate CP55, version 0.2.0; default Lynx II; experimental LCD contention disabled. Each run uses fresh machine and isolated save data.
- Fresh 20-emulated-second sweep with captures at 2, 5, 10 and 20 seconds. All 964 captured frames match CP54 recorded evidence; all runtime metrics match too. Earlier CP49 visual verification and CP54 problem-ROM classifications are the basis of title/equivalent judgments; this pass verifies the same frames, rather than claiming a new manual playthrough of every title.
- The two firmware variants match in all 476 paired captures. The 12 BIOS-free BS93 captures match their BIOS-backed counterparts. 116 no-BIOS rejections are expected.
- Repeated slow-start tests for both Ishido images and Super Off-Road (45 s), and Malibu Bikini Volleyball (90 s), matching all eight earlier firmware-backed snapshots. Repeated 35-second scripted input probes for Dragnet, Lode Runner, diagnostic cartridge and both T-Tris images; all 65 captures match earlier input-driven evidence. Repeated World Class Soccer 50-second scripted match, matching both earlier final frames.
- **PASS** = recognizable title/menu, gameplay or equivalent demo/diagnostic output. **FAIL** = confirmed unexpected launch/milestone failure. **N/A — BIOS required** = intentional rejection of ordinary cartridge without real firmware, not a game failure.
- This is not full gameplay certification, physical hardware accuracy, performance or GUI validation. Dragnet audio fidelity, diagnostic external link, and exact Timer 6 silicon timing remain unverified. No external cable or peer was connected.

## Firmware and collection identity

| Input | SHA-256 |
|---|---|
| Atari Lynx.7z | `a6e3452da695f0fbcda45f44a1a2bd97087322db59bb37af39f5dcb3dd711a66` |
| Original 512-byte BIOS | `c26a36c1990bcf841155e5a6fea4d2ee1a4d53b3cc772e70f257a962ad43b383` |
| Alternate 512-byte BIOS | `2e3aaf5ab638ad7d735232736bad78c90c4fce98f7a7974fd1d734f0c2e57d60` |

## Complete per-ROM chart

| # | ROM image | Format | Original BIOS | Alternate BIOS | No BIOS | Verified milestone / observation |
|---:|---|---|---|---|---|---|
| 1 | APB - All Points Bulletin (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | APB logo and credits. |
| 2 | Alien Vs Predator (Prototype) (1993) [!].lnx | LNX | PASS | PASS | N/A — BIOS required | Alien vs Predator title. |
| 3 | Awesome Golf (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Golf title and course artwork. |
| 4 | Baseball Heroes (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Baseball Heroes illustrated title. |
| 5 | Basketbrawl (1992) [a1].lnx | LNX | PASS | PASS | N/A — BIOS required | Basketbrawl title. |
| 6 | Basketbrawl (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Basketbrawl title. |
| 7 | Batman Returns (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Batman Returns logo. |
| 8 | Battle Wheels (1993) (Beyond Games) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Battle Wheels title. |
| 9 | Battle Wheels (1993).lnx | LNX | PASS | PASS | N/A — BIOS required | Battle Wheels title. |
| 10 | Battlezone 2000 (1996).lnx | LNX | PASS | PASS | N/A — BIOS required | Battlezone 2000 title. |
| 11 | Bill & Ted's Excellent Adventure (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Bill & Ted title. |
| 12 | Block Out (1990) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Main menu. |
| 13 | Block Out (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Main menu. |
| 14 | Blue Lightning (1989) [a1].lnx | LNX | PASS | PASS | N/A — BIOS required | Blue Lightning title; later intro credits. |
| 15 | Blue Lightning (1989).lnx | LNX | PASS | PASS | N/A — BIOS required | Blue Lightning title; later intro credits. |
| 16 | Blue Lightning Demo (1989) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Demo aircraft sequence; title at 5s. |
| 17 | Blue Lightning Demo (1989).lnx | LNX | PASS | PASS | N/A — BIOS required | Demo aircraft sequence; title at 5s. |
| 18 | Bubble Trouble (1997) (Telegames).lnx | LNX | PASS | PASS | N/A — BIOS required | Title and start prompt. |
| 19 | California Games (1991) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | California Games title. |
| 20 | California Games (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | California Games title. |
| 21 | Centipede (Prototype) (1987) (Shadowsoft).lnx | LNX | PASS | PASS | N/A — BIOS required | Centipede title and scores (portrait). |
| 22 | Checkered Flag (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Checkered Flag title. |
| 23 | Chip's Challenge (1989) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Chip's Challenge title; credits later. |
| 24 | Chip's Challenge (1989).lnx | LNX | PASS | PASS | N/A — BIOS required | Chip's Challenge title; credits later. |
| 25 | Conquest of Zow (1996).lnx | LNX | PASS | PASS | N/A — BIOS required | Conquest of Zow title/animation. |
| 26 | Crystal Mines II (1990) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Crystal Mines II title. |
| 27 | Crystal Mines II (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Crystal Mines II title. |
| 28 | Desert Strike - Return to the Gulf (1993) (Telegames).lnx | LNX | PASS | PASS | N/A — BIOS required | Desert Strike title. |
| 29 | Dinolympics (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Dinolympics title and music option. |
| 30 | Dirty Larry - Renegade Cop (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Dirty Larry title; story at 20s. |
| 31 | Double Dragon (1993) (Telegames).lnx | LNX | PASS | PASS | N/A — BIOS required | Double Dragon title. |
| 32 | Dracula - The Undead (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Dracula title. |
| 33 | Dragnet (1995).lnx | LNX | PASS | PASS | N/A — BIOS required | Archived INSERT NAME screen matches; sample-based demo; sustained nonzero stereo PCM during striped display. |
| 34 | Electrocop (1989) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Electrocop title. |
| 35 | Electrocop (1989).lnx | LNX | PASS | PASS | N/A — BIOS required | Electrocop title. |
| 36 | European Soccer Challenge (1993) (Telegames) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | One-player selection screen. |
| 37 | European Soccer Challenge (1993) (Telegames).lnx | LNX | PASS | PASS | N/A — BIOS required | One-player selection screen. |
| 38 | Eye of the Beholder (Prototype) (1990) (NuFX).lnx | LNX | PASS | PASS | N/A — BIOS required | Eye of the Beholder title. |
| 39 | Fat Bobby (1997) (Telegames).lnx | LNX | PASS | PASS | N/A — BIOS required | Fat Bobby title and start prompt. |
| 40 | Fidelity Ultimate Chess Challenge (1991) (Telegames) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Ultimate Chess Challenge title. |
| 41 | Fidelity Ultimate Chess Challenge (1991) (Telegames).lnx | LNX | PASS | PASS | N/A — BIOS required | Ultimate Chess Challenge title. |
| 42 | Gates of Zendocon, The (1989) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Gates of Zendocon title and options. |
| 43 | Gates of Zendocon, The (1989).lnx | LNX | PASS | PASS | N/A — BIOS required | Gates of Zendocon title and options. |
| 44 | Gauntlet - The Third Encounter (1990) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Gauntlet title (portrait); later intro artwork. |
| 45 | Gauntlet - The Third Encounter (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Gauntlet title (portrait); later intro artwork. |
| 46 | Gordo 106 - The Mutated Lab Monkey (1993).lnx | LNX | PASS | PASS | N/A — BIOS required | Gordo 106 title and continue prompt. |
| 47 | Hard Drivin' (1993) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Hard Drivin’ title and start prompt. |
| 48 | Hard Drivin' (1993).lnx | LNX | PASS | PASS | N/A — BIOS required | Hard Drivin’ title and start prompt. |
| 49 | Hockey (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Hockey title. |
| 50 | Hydra (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Hydra title and craft artwork. |
| 51 | Ishido - The Way of the Stones (1991) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Ishido title; fireworks and credits at 45s. |
| 52 | Ishido - The Way of the Stones (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Ishido title; fireworks and credits at 45s. |
| 53 | Jimmy Conners Tennis (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Jimmy Connors Tennis title. |
| 54 | Joust (1993) (Williams) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Joust title. |
| 55 | Joust (1993) (Williams).lnx | LNX | PASS | PASS | N/A — BIOS required | Joust title. |
| 56 | Klax (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Klax title (portrait). |
| 57 | Krazy Ace Minature Golf (1997) (Telegames).lnx | LNX | PASS | PASS | N/A — BIOS required | Krazy Ace miniature golf title. |
| 58 | Kung Food (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Kung Food title and start prompt. |
| 59 | Lemmings (1993).lnx | LNX | PASS | PASS | N/A — BIOS required | Lemmings title; animated intro at 20s. |
| 60 | Lexis (1999) (Songbird).lnx | LNX | PASS | PASS | N/A — BIOS required | Lexis title (portrait); later title animation. |
| 61 | Lode Runner (1996) (Kurt Olsen).lnx | BS93 | PASS | PASS | PASS | Recognizable title and level screen; new BIOS-free BS93 mode exercised. |
| 62 | Loopz (Prototype) (1992) (Handmade Software).lnx | LNX | PASS | PASS | N/A — BIOS required | Loopz evaluation-version menu and start prompt. |
| 63 | Lynx Casino (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Lynx Casino title and animated artwork. |
| 64 | Lynx Diagnostic Cart V0.02 (1989).lnx | LNX | PASS | PASS | N/A — BIOS required | Production menu and green Pass! screen after scripted input; ComLynx X also reported on original consoles. |
| 65 | Malibu Bikini Volleyball (1993).lnx | LNX | PASS | PASS | N/A — BIOS required | Attract-mode volleyball court; named boot splash at 5s and credits at 45s. |
| 66 | Marlboro Go! (Prototype) (1993) (Digital Image).lnx | LNX | PASS | PASS | N/A — BIOS required | Marlboro Go! title and credits; sponsor logo later. |
| 67 | Ms. Pac-Man (1990) [a1].lnx | LNX | PASS | PASS | N/A — BIOS required | Ms. Pac-Man title and start prompt. |
| 68 | Ms. Pac-Man (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Ms. Pac-Man title and start prompt. |
| 69 | NFL Football (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | NFL Football title (portrait). |
| 70 | Ninja Gaiden (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Ninja Gaiden title. |
| 71 | Ninja Gaiden III - The Ancient Ship of Doom (1993).lnx | LNX | PASS | PASS | N/A — BIOS required | Ninja Gaiden III title; animated story later. |
| 72 | Pac-Land (1991) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Pac-Land title and player-selection prompt. |
| 73 | Pac-Land (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Pac-Land title and player-selection prompt. |
| 74 | Paperboy (1990) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Paperboy title and credits. |
| 75 | Paperboy (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Paperboy title and credits. |
| 76 | Pinball Jam (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Pinball Jam table selection / start prompt. |
| 77 | Pit Fighter - The Ultimate Competition (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Pit Fighter attract sequence. |
| 78 | Power Factor (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Power Factor title. |
| 79 | Qix (1991) (Telegames) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Qix title. |
| 80 | Qix (1991) (Telegames).lnx | LNX | PASS | PASS | N/A — BIOS required | Qix title. |
| 81 | Raiden (1997) (Telegames).lnx | LNX | PASS | PASS | N/A — BIOS required | Raiden title (portrait). |
| 82 | Rampage (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Rampage title. |
| 83 | Rampart (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Rampart title; animated introduction later. |
| 84 | Road Riot 4WD (Beta) (1994).lnx | LNX | PASS | PASS | N/A — BIOS required | Road Riot 4WD title. |
| 85 | RoadBlasters (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | RoadBlasters title and attract sequence. |
| 86 | Robo-Squash (1990) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Robo-Squash title and continue prompt. |
| 87 | Robo-Squash (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Robo-Squash title and continue prompt. |
| 88 | Robotron 2084 (1991) (Williams).lnx | LNX | PASS | PASS | N/A — BIOS required | Robotron 2084 title. |
| 89 | Rygar - Legendary Warrior (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Rygar title. |
| 90 | S.T.U.N. Runner (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | S.T.U.N. Runner title; later story text. |
| 91 | Scrapyard Dog (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Scrapyard Dog title and credits. |
| 92 | Shadow of the Beast (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Shadow of the Beast title; publisher logo and title animation later. |
| 93 | Shanghai (1990) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Shanghai title. |
| 94 | Shanghai (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Shanghai title. |
| 95 | Steel Talons (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Steel Talons mission-selection prompt. |
| 96 | Super Asteroids & Missile Command (1995) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Super Asteroids / Super Missile Command title. |
| 97 | Super Asteroids & Missile Command (1995).lnx | LNX | PASS | PASS | N/A — BIOS required | Super Asteroids / Super Missile Command title. |
| 98 | Super Off-Road (1996) (Telegames).lnx | LNX | PASS | PASS | N/A — BIOS required | Super Off-Road title after slow intro; black at 20s. |
| 99 | Super Skweek (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Super Skweek title. |
| 100 | Switchblade II (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Switchblade II title. |
| 101 | T-Tris (1996) by Bastian Schick [a1].lnx | BS93 | PASS | PASS | PASS | Archived screenshots support intentional rainbow credits and overlapping title; active falling-block gameplay with input in all BIOS modes. |
| 102 | T-Tris (1996) by Bastian Schick.lnx | BS93 | PASS | PASS | PASS | Fixed indefinite serial-timeout wait through isolated Timer 6 selector 7 direct clock; falling blocks, timer and score progress in all BIOS modes. Original intro matches archived screenshots. |
| 103 | Todd's Adventure in Slime World (1990) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Slime World title. |
| 104 | Todd's Adventure in Slime World (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Slime World title. |
| 105 | Toki (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Toki title/attract scene. |
| 106 | Tournament Cyberball 2072 (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Tournament Cyberball 2072 title. |
| 107 | Turbo Sub (1991) [a1].lnx | LNX | PASS | PASS | N/A — BIOS required | Turbo Sub title and start prompt. |
| 108 | Turbo Sub (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Turbo Sub title and start prompt. |
| 109 | Viking Child (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Viking Child main menu. |
| 110 | Warbirds (1990) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Warbirds title and later aircraft animation. |
| 111 | Warbirds (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Warbirds title and later aircraft animation. |
| 112 | World Class Soccer (1992).lnx | LNX | PASS | PASS | N/A — BIOS required | Title and readable credits; black/white interval followed by further output; input selects teams and Automatic Setup reaches actual match and scoring screen. |
| 113 | Xenophobe (1990) [a1].lnx | LNX | PASS | PASS | N/A — BIOS required | Xenophobe title and animated intro. |
| 114 | Xenophobe (1990) [a2].lnx | LNX | PASS | PASS | N/A — BIOS required | Xenophobe title and animated intro. |
| 115 | Xenophobe (1990) [a3].lnx | LNX | PASS | PASS | N/A — BIOS required | Xenophobe title and animated intro. |
| 116 | Xenophobe (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Xenophobe title and animated intro. |
| 117 | Xybots (1991).lnx | LNX | PASS | PASS | N/A — BIOS required | Xybots title and start prompt. |
| 118 | Zarlor Mercenary (1990) [o1].lnx | LNX | PASS | PASS | N/A — BIOS required | Zarlor Mercenary title. |
| 119 | Zarlor Mercenary (1990).lnx | LNX | PASS | PASS | N/A — BIOS required | Zarlor Mercenary title. |

## Previously flagged images

- Dragnet: sample demonstration; recognizable introductory output and sustained nonzero PCM. Exact audio fidelity is unverified.
- Both T-Tris variants: original rainbow/overlapping title effects are intentional; the standard image’s Timer 6 timeout was corrected in CP51.
- Lynx Diagnostic Cart: diagnostic menu and local green Pass! screen; external ComLynx peer is not certified.
- World Class Soccer: title, credits and scripted match/goal screen. No full match or physical console comparison claimed.

No confirmed startup blocker remains. See [hardware implementation](HARDWARE.md) for remaining emulator work and [testing](TESTING.md) for reproduction.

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

## Identifying your ROM by SHA-256

Hashes below identify the **complete, uncompressed ROM file bytes**, including any LNX or BS93 header. They are not hashes of the surrounding ZIP/7z archive. Extract the ROM before hashing; do not remove or change its header. Filenames can differ without affecting the hash. A matching hash identifies the exact image tested, not a guarantee of full gameplay compatibility. An unlisted hash is unverified, not necessarily incompatible.

On Linux, run:

```bash
sha256sum "your-rom.lnx"
```

On Windows PowerShell, run:

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath "your-rom.lnx"
```

Search this page for the complete 64-character hash (case-insensitive). Each value was independently recalculated from the supplied ROM archive and matched to the CP55 raw sweep records in all three BIOS configurations.

## Complete per-ROM chart

| # | ROM image | Format | SHA-256 | Original BIOS | Alternate BIOS | No BIOS | Verified milestone / observation |
|---:|---|---|---|---|---|---|---|
| 1 | APB - All Points Bulletin (1990).lnx | LNX | `3abc4f5fdd00b54f39d0bed3709872f801641de953d7ea39f7185396ea7802a7` | PASS | PASS | N/A — BIOS required | APB logo and credits. |
| 2 | Alien Vs Predator (Prototype) (1993) [!].lnx | LNX | `8b81b5e04047653b9d7afe612fc522ddebf3a8db19b27c403f1dc605001782a1` | PASS | PASS | N/A — BIOS required | Alien vs Predator title. |
| 3 | Awesome Golf (1991).lnx | LNX | `aa1d5930f70673da746ecd905fc682ace4c1e1258d912f4e2ad8e22f790ad4a0` | PASS | PASS | N/A — BIOS required | Golf title and course artwork. |
| 4 | Baseball Heroes (1991).lnx | LNX | `c491f6d6bda63ac4b63f7b904550429c198aec18fc09c6ce3ea10870632805c2` | PASS | PASS | N/A — BIOS required | Baseball Heroes illustrated title. |
| 5 | Basketbrawl (1992) [a1].lnx | LNX | `99f771ef53e016d95631aee4c7307ef5c30cb5a6b46241bf80367ba09392a0c5` | PASS | PASS | N/A — BIOS required | Basketbrawl title. |
| 6 | Basketbrawl (1992).lnx | LNX | `f3ebfd7c714268804605c55a420f2c21616d604b7d75128ff520c3e38c33f6bf` | PASS | PASS | N/A — BIOS required | Basketbrawl title. |
| 7 | Batman Returns (1992).lnx | LNX | `b6ba49d1b1a670eb0dc813777c772f2a257f6d4bbdb79ee3a0d04c790e69508a` | PASS | PASS | N/A — BIOS required | Batman Returns logo. |
| 8 | Battle Wheels (1993) (Beyond Games) [o1].lnx | LNX | `c1923f7b4bb39b858cfdaceb4632b73630d362026b03044e34fe895bf56e3681` | PASS | PASS | N/A — BIOS required | Battle Wheels title. |
| 9 | Battle Wheels (1993).lnx | LNX | `a2a2f021ab6103d1d1b59ceca8bcb74e6a258884a62b17c2537ab781b0a0f169` | PASS | PASS | N/A — BIOS required | Battle Wheels title. |
| 10 | Battlezone 2000 (1996).lnx | LNX | `db00af7ef1a844cfc989278da32b93f385d70ded99ae9a22c938677c162b16d9` | PASS | PASS | N/A — BIOS required | Battlezone 2000 title. |
| 11 | Bill & Ted's Excellent Adventure (1991).lnx | LNX | `35648caa8014302cf6b4fef02cee311c69d17d440f30dbcb38cd4af6d37e0077` | PASS | PASS | N/A — BIOS required | Bill & Ted title. |
| 12 | Block Out (1990) [o1].lnx | LNX | `aaf6ad2fd5bab29bd954949ad86dde6971306468859f828cb096a47408fa4da4` | PASS | PASS | N/A — BIOS required | Main menu. |
| 13 | Block Out (1990).lnx | LNX | `3d724d5ad0951f88c454d1ea7da85196e8757ff6f5900268f0c4ed85315c1a75` | PASS | PASS | N/A — BIOS required | Main menu. |
| 14 | Blue Lightning (1989) [a1].lnx | LNX | `76e91e416adf049585cc8b0f7a78b58acdd9f347f1055b409bb57247d0fad6b2` | PASS | PASS | N/A — BIOS required | Blue Lightning title; later intro credits. |
| 15 | Blue Lightning (1989).lnx | LNX | `148fcef35ad7985d2ba19a5fe7900ca7194e3267a7b4a3e422b07f9a471e7273` | PASS | PASS | N/A — BIOS required | Blue Lightning title; later intro credits. |
| 16 | Blue Lightning Demo (1989) [o1].lnx | LNX | `675d238f770bbb492c77e8a0efbd497a2a9f407b01cdc2940571abe9f44fc522` | PASS | PASS | N/A — BIOS required | Demo aircraft sequence; title at 5s. |
| 17 | Blue Lightning Demo (1989).lnx | LNX | `4fccb2c68f89aa2b2475ad4a360c40a11bf29d7823ccbab77e0d5681f8267a46` | PASS | PASS | N/A — BIOS required | Demo aircraft sequence; title at 5s. |
| 18 | Bubble Trouble (1997) (Telegames).lnx | LNX | `429387a16d030a8c61564ab29f70e6daf1f3f5344b7b1962c5c6b068bdca1753` | PASS | PASS | N/A — BIOS required | Title and start prompt. |
| 19 | California Games (1991) [o1].lnx | LNX | `bbbd4b8360acf5a2cd61f8b56f640ba79ad2d7d947df125032127bee4c27b367` | PASS | PASS | N/A — BIOS required | California Games title. |
| 20 | California Games (1991).lnx | LNX | `daddc150143a09ae792289ab0f1215fe0955f34bdc09fb595e8cf027340e5200` | PASS | PASS | N/A — BIOS required | California Games title. |
| 21 | Centipede (Prototype) (1987) (Shadowsoft).lnx | LNX | `a7ced6f5cdc3b66ccfdf9260869cc8388bdb75b327bd9debbbef200d78d2e1bb` | PASS | PASS | N/A — BIOS required | Centipede title and scores (portrait). |
| 22 | Checkered Flag (1991).lnx | LNX | `b4d50ed4ebc53aaf047bbccc25d22495e350eba7b8cc163225bc5fedbaba434b` | PASS | PASS | N/A — BIOS required | Checkered Flag title. |
| 23 | Chip's Challenge (1989) [o1].lnx | LNX | `8a48e059bc64464a739cf2c0c07e34dc6fb4f1da7d971d77347e4623979f393f` | PASS | PASS | N/A — BIOS required | Chip's Challenge title; credits later. |
| 24 | Chip's Challenge (1989).lnx | LNX | `abf9e5e26420123f9e88c28cf9bc29c25e3265cc33f586e1cfc1cb953855313a` | PASS | PASS | N/A — BIOS required | Chip's Challenge title; credits later. |
| 25 | Conquest of Zow (1996).lnx | LNX | `93cfd6e736e491be230ba852ee8fd8485c49d4a8278a66055dd1815110b4009a` | PASS | PASS | N/A — BIOS required | Conquest of Zow title/animation. |
| 26 | Crystal Mines II (1990) [o1].lnx | LNX | `c541bf007ab40fb6122904e30a455d87143b3a27e50748b4c319fbb2dccad39d` | PASS | PASS | N/A — BIOS required | Crystal Mines II title. |
| 27 | Crystal Mines II (1990).lnx | LNX | `2aa089a9c245afb3b62368c18efdf834a7c05165289ee535f890a63ed08e5a49` | PASS | PASS | N/A — BIOS required | Crystal Mines II title. |
| 28 | Desert Strike - Return to the Gulf (1993) (Telegames).lnx | LNX | `51ade82ac5ef99d27294f31ac2ce8c59108a71728a834d60fe881503281348e2` | PASS | PASS | N/A — BIOS required | Desert Strike title. |
| 29 | Dinolympics (1992).lnx | LNX | `89e4fd222dab7446e0f33a7fc5c03ad747a6554c633ab514ad374c59577947a9` | PASS | PASS | N/A — BIOS required | Dinolympics title and music option. |
| 30 | Dirty Larry - Renegade Cop (1992).lnx | LNX | `64ecbcbda992d0d81e43de061f25a16636040b95929a7941d12c7881d7243f6a` | PASS | PASS | N/A — BIOS required | Dirty Larry title; story at 20s. |
| 31 | Double Dragon (1993) (Telegames).lnx | LNX | `4825d9d1fc47c7d2b90741544cef69b01057fc90f903d669df7a6b2b619ae50c` | PASS | PASS | N/A — BIOS required | Double Dragon title. |
| 32 | Dracula - The Undead (1991).lnx | LNX | `821927785d39589d63ad4f73f946f5814fc084e0608b722c9d876f5b9dfd4515` | PASS | PASS | N/A — BIOS required | Dracula title. |
| 33 | Dragnet (1995).lnx | LNX | `262c713b6f5139aa3029fd8b1d93fc1ca8d5f257477a21daddc03475a5b52333` | PASS | PASS | N/A — BIOS required | Archived INSERT NAME screen matches; sample-based demo; sustained nonzero stereo PCM during striped display. |
| 34 | Electrocop (1989) [o1].lnx | LNX | `2b3d7539b9fec16c4a90c1a1c6acd9a7557e7c9ce8fbf399ddee649c8dddb13b` | PASS | PASS | N/A — BIOS required | Electrocop title. |
| 35 | Electrocop (1989).lnx | LNX | `3718fdcc548fdcfcd78584abfa49f0848caed70249a3257bf77be324f3770246` | PASS | PASS | N/A — BIOS required | Electrocop title. |
| 36 | European Soccer Challenge (1993) (Telegames) [o1].lnx | LNX | `80c2aabef973bd8a3bc3aca4c3873acaf582bb6c0a8cd4352d9f3ab705a29a51` | PASS | PASS | N/A — BIOS required | One-player selection screen. |
| 37 | European Soccer Challenge (1993) (Telegames).lnx | LNX | `1b432868f1a441e68186766d7c058b2899571b6bf97c28f8e094d80b016dfdac` | PASS | PASS | N/A — BIOS required | One-player selection screen. |
| 38 | Eye of the Beholder (Prototype) (1990) (NuFX).lnx | LNX | `a8e36fd16f65558ab4929fe65d478eafc330f1801387feee1d1188248bcfef4d` | PASS | PASS | N/A — BIOS required | Eye of the Beholder title. |
| 39 | Fat Bobby (1997) (Telegames).lnx | LNX | `a38240e99d4acf55cbce46ce1e35fdcebc5b662784dd658f69b70dede05abfb3` | PASS | PASS | N/A — BIOS required | Fat Bobby title and start prompt. |
| 40 | Fidelity Ultimate Chess Challenge (1991) (Telegames) [o1].lnx | LNX | `172dad5e3ff72e6c4b9559aee6fb9bf5f9a08c7aca613e51d002a2c04315f60a` | PASS | PASS | N/A — BIOS required | Ultimate Chess Challenge title. |
| 41 | Fidelity Ultimate Chess Challenge (1991) (Telegames).lnx | LNX | `e87714656cb5aad5fd6d470838b158bb4b9f891c9b2215d8e93d630da8b4dfce` | PASS | PASS | N/A — BIOS required | Ultimate Chess Challenge title. |
| 42 | Gates of Zendocon, The (1989) [o1].lnx | LNX | `dd8dbfad6b0a2934e7a2dc8a59f70981c2e798295186272fffd5eae9f6b07585` | PASS | PASS | N/A — BIOS required | Gates of Zendocon title and options. |
| 43 | Gates of Zendocon, The (1989).lnx | LNX | `609d230e949e9e430b668048930456927dd6953966e90dfcb748600a0c962f18` | PASS | PASS | N/A — BIOS required | Gates of Zendocon title and options. |
| 44 | Gauntlet - The Third Encounter (1990) [o1].lnx | LNX | `0a22e195438cc476d1e810b5bdf8d8c0e64942745ee34b8a05c5721d905a3182` | PASS | PASS | N/A — BIOS required | Gauntlet title (portrait); later intro artwork. |
| 45 | Gauntlet - The Third Encounter (1990).lnx | LNX | `21a83624a636fde4d6f6a01363ebd7644dd5c3da19013525aae11ff0aeb2eb60` | PASS | PASS | N/A — BIOS required | Gauntlet title (portrait); later intro artwork. |
| 46 | Gordo 106 - The Mutated Lab Monkey (1993).lnx | LNX | `8b1f7aed4d4099a08ab89b06d3d990b7f5ca0f0495cf97f063d0fababba0b754` | PASS | PASS | N/A — BIOS required | Gordo 106 title and continue prompt. |
| 47 | Hard Drivin' (1993) [o1].lnx | LNX | `16671cb91f45ebf19084fa27b5dc29222d413a4015d7f544765915df780829ea` | PASS | PASS | N/A — BIOS required | Hard Drivin’ title and start prompt. |
| 48 | Hard Drivin' (1993).lnx | LNX | `f274c44f7a9d474fc0871c4d616a43d213d6259f6beae91f0e5f34574e8d46be` | PASS | PASS | N/A — BIOS required | Hard Drivin’ title and start prompt. |
| 49 | Hockey (1992).lnx | LNX | `ce544c374a3194497f6c2b3182d7ff634116a8a5ea8d5ac8ef2457af33d71dde` | PASS | PASS | N/A — BIOS required | Hockey title. |
| 50 | Hydra (1992).lnx | LNX | `9199cc877bafb02e336b2b2806bf4625443c21379cd618a9857b83cf05c80f56` | PASS | PASS | N/A — BIOS required | Hydra title and craft artwork. |
| 51 | Ishido - The Way of the Stones (1991) [o1].lnx | LNX | `52447e27ab8839f3ce8245cf205b8efdda9256545301953fa8ca65f83bd07923` | PASS | PASS | N/A — BIOS required | Ishido title; fireworks and credits at 45s. |
| 52 | Ishido - The Way of the Stones (1991).lnx | LNX | `3a9a740822cc2f2556b48ab6fe67129961d2d781682ea61bfb426860b39b9d60` | PASS | PASS | N/A — BIOS required | Ishido title; fireworks and credits at 45s. |
| 53 | Jimmy Conners Tennis (1991).lnx | LNX | `b719914eaf3f2e841da9a298064b31089cbeb919d7319d7b4052639d2c42a628` | PASS | PASS | N/A — BIOS required | Jimmy Connors Tennis title. |
| 54 | Joust (1993) (Williams) [o1].lnx | LNX | `df5dc45a3125446d7a17749e873a43f9435a33458bbaa16d3a3d2c4fcf25d31d` | PASS | PASS | N/A — BIOS required | Joust title. |
| 55 | Joust (1993) (Williams).lnx | LNX | `b09394ce1d7962c88eb716233413717332314269bc32baa0b33ffa6691a91c16` | PASS | PASS | N/A — BIOS required | Joust title. |
| 56 | Klax (1990).lnx | LNX | `ab61cf96743fd1310b74ca9b340e1bfd19f5a9b7077e2e77f519f7964df707c1` | PASS | PASS | N/A — BIOS required | Klax title (portrait). |
| 57 | Krazy Ace Minature Golf (1997) (Telegames).lnx | LNX | `a5d7a5f3c7716218278ef5162ea99b5c95143f24375cb7fd2a8bb7367a65c4e0` | PASS | PASS | N/A — BIOS required | Krazy Ace miniature golf title. |
| 58 | Kung Food (1992).lnx | LNX | `f1421048b0f92358dbb38e9506e5551428570db0ca7f885bc2d43632bfa60f3f` | PASS | PASS | N/A — BIOS required | Kung Food title and start prompt. |
| 59 | Lemmings (1993).lnx | LNX | `cc7d786aa5758aaf4687bd024e0dd895cdf0a267966267a76f816c51c323819b` | PASS | PASS | N/A — BIOS required | Lemmings title; animated intro at 20s. |
| 60 | Lexis (1999) (Songbird).lnx | LNX | `d392cc64d2bcce309dc590ace8cfdf8522653a3f581afe62c9097c391a07ee16` | PASS | PASS | N/A — BIOS required | Lexis title (portrait); later title animation. |
| 61 | Lode Runner (1996) (Kurt Olsen).lnx | BS93 | `76c0c704bca2ad2f45904ee9db62d2fd8e8f9591400163e8fd2dd47dbe7dd61c` | PASS | PASS | PASS | Recognizable title and level screen; new BIOS-free BS93 mode exercised. |
| 62 | Loopz (Prototype) (1992) (Handmade Software).lnx | LNX | `4835d91864a58e9da10bc343eaa0ce6db8edf2a177940bc130a1458f22e19849` | PASS | PASS | N/A — BIOS required | Loopz evaluation-version menu and start prompt. |
| 63 | Lynx Casino (1992).lnx | LNX | `b33db06e013c1769356d5f53113ce6a152a857a50820f45a44f79de181e8d9db` | PASS | PASS | N/A — BIOS required | Lynx Casino title and animated artwork. |
| 64 | Lynx Diagnostic Cart V0.02 (1989).lnx | LNX | `46fdda50c66f7a9c990727230df5d8f0f86c859c99bb70b2c190413f2139bb70` | PASS | PASS | N/A — BIOS required | Production menu and green Pass! screen after scripted input; ComLynx X also reported on original consoles. |
| 65 | Malibu Bikini Volleyball (1993).lnx | LNX | `5d4b86cd498feda68e1996bf8d45a793df089afc737b2a94593783a12d0b1ade` | PASS | PASS | N/A — BIOS required | Attract-mode volleyball court; named boot splash at 5s and credits at 45s. |
| 66 | Marlboro Go! (Prototype) (1993) (Digital Image).lnx | LNX | `094c110bcd89fe2b8f4ea59c90cf5a4a7c8795f6005123d0ceff8b3aa6abbde0` | PASS | PASS | N/A — BIOS required | Marlboro Go! title and credits; sponsor logo later. |
| 67 | Ms. Pac-Man (1990) [a1].lnx | LNX | `8e39f9592ea9de51a88d9c306941618317e237054bf048904fa8cd255d57dde4` | PASS | PASS | N/A — BIOS required | Ms. Pac-Man title and start prompt. |
| 68 | Ms. Pac-Man (1990).lnx | LNX | `84a525c1c76127503a93c76bea194acca543455e961b02e5a18e28c2ea78c9c2` | PASS | PASS | N/A — BIOS required | Ms. Pac-Man title and start prompt. |
| 69 | NFL Football (1990).lnx | LNX | `e8104cd0f46dd28b2b06de4c1eac3c0942dbdc64818d66735d70404dedc04abc` | PASS | PASS | N/A — BIOS required | NFL Football title (portrait). |
| 70 | Ninja Gaiden (1990).lnx | LNX | `ab88a92efe52377d0de7f697291b70247a8ff68d4ffedfd3e57d4f29b04186b1` | PASS | PASS | N/A — BIOS required | Ninja Gaiden title. |
| 71 | Ninja Gaiden III - The Ancient Ship of Doom (1993).lnx | LNX | `9ac4c2939a5facf6d0b70f97106496bf84cf3ba473c22983ab6aadbe1013d8ad` | PASS | PASS | N/A — BIOS required | Ninja Gaiden III title; animated story later. |
| 72 | Pac-Land (1991) [o1].lnx | LNX | `bb07d740d6fe4efa89c35e77292a4dbffb81f12aba12718b85f05f4ef17778e9` | PASS | PASS | N/A — BIOS required | Pac-Land title and player-selection prompt. |
| 73 | Pac-Land (1991).lnx | LNX | `4642cb54c6abe7d5c6fe6697cbc5cc592a424877d27e91f0272b3e45803394e1` | PASS | PASS | N/A — BIOS required | Pac-Land title and player-selection prompt. |
| 74 | Paperboy (1990) [o1].lnx | LNX | `02dbcf0a1ea655a7aee09fb3fdcc49df9dcb47fc3a552556bb6ef9c63881dacd` | PASS | PASS | N/A — BIOS required | Paperboy title and credits. |
| 75 | Paperboy (1990).lnx | LNX | `799fbf9f8adb87a286f93de59591235798bab4fa3eca9bcc89f150b8cb2f29ae` | PASS | PASS | N/A — BIOS required | Paperboy title and credits. |
| 76 | Pinball Jam (1992).lnx | LNX | `8b7f0ae45886bd00f77c4206990e845d1899330fd4624cf7c5a59f88e205aebb` | PASS | PASS | N/A — BIOS required | Pinball Jam table selection / start prompt. |
| 77 | Pit Fighter - The Ultimate Competition (1992).lnx | LNX | `4bef1d7c4f0db059bc36e4bb0c2c0fcc7a6a0a91e1fc23cf6318aa425556ad60` | PASS | PASS | N/A — BIOS required | Pit Fighter attract sequence. |
| 78 | Power Factor (1992).lnx | LNX | `5ed7609062453b17a3696aa68e1a5c75d9d695aed630e1eb69182f1127d10131` | PASS | PASS | N/A — BIOS required | Power Factor title. |
| 79 | Qix (1991) (Telegames) [o1].lnx | LNX | `87ecb6b73b1d60a2a8d462d80f5a44ae8ad9195617524d7099a8063fba6896cc` | PASS | PASS | N/A — BIOS required | Qix title. |
| 80 | Qix (1991) (Telegames).lnx | LNX | `2997be5183b3a04cc4021cd937847a6b4fb8150a459ec32a7e05ab15e9d3f45b` | PASS | PASS | N/A — BIOS required | Qix title. |
| 81 | Raiden (1997) (Telegames).lnx | LNX | `6014d2451219edfe4370c0c6335208df0ef19ac4e54bcd170aa697013956a746` | PASS | PASS | N/A — BIOS required | Raiden title (portrait). |
| 82 | Rampage (1991).lnx | LNX | `9ee733b8e1de1472cb1245e748931666c716b97dcd08c8ea5e669c83a7e6050f` | PASS | PASS | N/A — BIOS required | Rampage title. |
| 83 | Rampart (1991).lnx | LNX | `ff5332ba335073c873fdf1ecba8b33ebd80e32e268e9357e38ef81af3863fa24` | PASS | PASS | N/A — BIOS required | Rampart title; animated introduction later. |
| 84 | Road Riot 4WD (Beta) (1994).lnx | LNX | `2fba25c7b9037ab1b7d118003da0a84ab5b283c7f9ff8f9ecab624510db0c351` | PASS | PASS | N/A — BIOS required | Road Riot 4WD title. |
| 85 | RoadBlasters (1990).lnx | LNX | `31cbd02f2d44e2f9d2abdcfde19c05732c3dd6b84dd06109597e984420db276a` | PASS | PASS | N/A — BIOS required | RoadBlasters title and attract sequence. |
| 86 | Robo-Squash (1990) [o1].lnx | LNX | `2ca5075887947a80ac2b50f94bbb83f5da378cfc1802017ba1940b2682aa500d` | PASS | PASS | N/A — BIOS required | Robo-Squash title and continue prompt. |
| 87 | Robo-Squash (1990).lnx | LNX | `4e750d8be44e2eaed395f2e38cd63510f65dd85cbd87ac0391963cd69132ed4d` | PASS | PASS | N/A — BIOS required | Robo-Squash title and continue prompt. |
| 88 | Robotron 2084 (1991) (Williams).lnx | LNX | `014334399443e26fe18890574d240af44763de74cee77493e55d22943506b39b` | PASS | PASS | N/A — BIOS required | Robotron 2084 title. |
| 89 | Rygar - Legendary Warrior (1990).lnx | LNX | `d540cca40aa71d8406d208461c603dba9352934f8996e508fcb958dc391da5a4` | PASS | PASS | N/A — BIOS required | Rygar title. |
| 90 | S.T.U.N. Runner (1991).lnx | LNX | `1374b97586d965b9397beefc550df36c9d3a2eea9c3d5f75f4feebd591655c46` | PASS | PASS | N/A — BIOS required | S.T.U.N. Runner title; later story text. |
| 91 | Scrapyard Dog (1991).lnx | LNX | `a5659ef48f192f8b8f184ad54bd5ae76e0a0081c268d30d84b3f4273fd7b1ca6` | PASS | PASS | N/A — BIOS required | Scrapyard Dog title and credits. |
| 92 | Shadow of the Beast (1992).lnx | LNX | `5ccf6b917b074d5c37cb7e2b8914f0ac0f0474865f32bd5c275356a4b62b3f8b` | PASS | PASS | N/A — BIOS required | Shadow of the Beast title; publisher logo and title animation later. |
| 93 | Shanghai (1990) [o1].lnx | LNX | `9d07fc6e4afedf84df54f6b4415c43b2e56f1f4f48f09db58f531772b273738e` | PASS | PASS | N/A — BIOS required | Shanghai title. |
| 94 | Shanghai (1990).lnx | LNX | `12d9db57d05dbc186b870a561c5255a5577344e72b701959ca4a593950ffdc3f` | PASS | PASS | N/A — BIOS required | Shanghai title. |
| 95 | Steel Talons (1991).lnx | LNX | `3f6a8614ed779fa95530ca501602d992e8bf5777cabb68421e0288839a1b1ede` | PASS | PASS | N/A — BIOS required | Steel Talons mission-selection prompt. |
| 96 | Super Asteroids & Missile Command (1995) [o1].lnx | LNX | `08f0c222b934d2e4001fcd89ab4ab01f0e9d175378a951d6e0ebaef8a2311dbc` | PASS | PASS | N/A — BIOS required | Super Asteroids / Super Missile Command title. |
| 97 | Super Asteroids & Missile Command (1995).lnx | LNX | `1afc786f71d101c76747e108208a02f5ab27b22b5a5920f5a4106a6f9cc64631` | PASS | PASS | N/A — BIOS required | Super Asteroids / Super Missile Command title. |
| 98 | Super Off-Road (1996) (Telegames).lnx | LNX | `49702d0ca9d71ec43bff0a781ed4520c10d0500740bfc22c90db8bbeada1fdf2` | PASS | PASS | N/A — BIOS required | Super Off-Road title after slow intro; black at 20s. |
| 99 | Super Skweek (1991).lnx | LNX | `74580fa9fb62b34806aef22a2e30dc9282aca64b9b7ddf08ecb112ab7d4b705d` | PASS | PASS | N/A — BIOS required | Super Skweek title. |
| 100 | Switchblade II (1992).lnx | LNX | `62db49516a8a95e6da5137bcc5bc1fe83a953d82ef3e75e559984296cbad7902` | PASS | PASS | N/A — BIOS required | Switchblade II title. |
| 101 | T-Tris (1996) by Bastian Schick [a1].lnx | BS93 | `0f062abb8351ed2ac964f813b739d0d5588341ad71061e43f828093bcb83098e` | PASS | PASS | PASS | Archived screenshots support intentional rainbow credits and overlapping title; active falling-block gameplay with input in all BIOS modes. |
| 102 | T-Tris (1996) by Bastian Schick.lnx | BS93 | `0f615ab0d69c09d2b017aebf957c2e75ef230c52f21ad74aaf1a2437c2b42d59` | PASS | PASS | PASS | Fixed indefinite serial-timeout wait through isolated Timer 6 selector 7 direct clock; falling blocks, timer and score progress in all BIOS modes. Original intro matches archived screenshots. |
| 103 | Todd's Adventure in Slime World (1990) [o1].lnx | LNX | `3d617db3beedc2ef859daef0a462680efbdca849268b4b8472d294b0801c9970` | PASS | PASS | N/A — BIOS required | Slime World title. |
| 104 | Todd's Adventure in Slime World (1990).lnx | LNX | `5fb47d182c94c6d07fb802e812b187895293e2fe5c8769f4bc10ee4a2123e65f` | PASS | PASS | N/A — BIOS required | Slime World title. |
| 105 | Toki (1990).lnx | LNX | `45ad6bc2e6738236e0f0c4a831c2a1f5399c0dbb699360f5dfe76597843faea8` | PASS | PASS | N/A — BIOS required | Toki title/attract scene. |
| 106 | Tournament Cyberball 2072 (1991).lnx | LNX | `9294b6da8255c08b06b7c85f2ad4337e26bd3e717ddbab8bdb098922bfe18190` | PASS | PASS | N/A — BIOS required | Tournament Cyberball 2072 title. |
| 107 | Turbo Sub (1991) [a1].lnx | LNX | `71b61278aabedae9d6e49adc8841ecda7ae2f1e8649ce737d45b7f154c89720a` | PASS | PASS | N/A — BIOS required | Turbo Sub title and start prompt. |
| 108 | Turbo Sub (1991).lnx | LNX | `df1356e70979fb9b94c0d37de44292baadf788dfd72b4fb7774e2081d7908319` | PASS | PASS | N/A — BIOS required | Turbo Sub title and start prompt. |
| 109 | Viking Child (1991).lnx | LNX | `902906b6cedc8f83bdc172ea1a2382f211b8c64f0a567e4fee04e9d98ddb951c` | PASS | PASS | N/A — BIOS required | Viking Child main menu. |
| 110 | Warbirds (1990) [o1].lnx | LNX | `8e0e757586e18ca7df85ac8f3de669c53d14131cf47d267255a8b00260fb7262` | PASS | PASS | N/A — BIOS required | Warbirds title and later aircraft animation. |
| 111 | Warbirds (1990).lnx | LNX | `00ffa42fc53c9074f4dc36433612b59b350ba7376e6910b6c9d771b08c8de466` | PASS | PASS | N/A — BIOS required | Warbirds title and later aircraft animation. |
| 112 | World Class Soccer (1992).lnx | LNX | `5b4e29c60a4c3a1dadc0c5b5c2bbe2955976f6ca082de840bb0ead2bff923715` | PASS | PASS | N/A — BIOS required | Title and readable credits; black/white interval followed by further output; input selects teams and Automatic Setup reaches actual match and scoring screen. |
| 113 | Xenophobe (1990) [a1].lnx | LNX | `8291209e19cf1acba8e6205d5852fedbf862b7a691f2d8b98a73c3b587a9e596` | PASS | PASS | N/A — BIOS required | Xenophobe title and animated intro. |
| 114 | Xenophobe (1990) [a2].lnx | LNX | `93b3ef47557cd61931ac0e3200dc06debeacea647bc07fe5412450dc1f123d0b` | PASS | PASS | N/A — BIOS required | Xenophobe title and animated intro. |
| 115 | Xenophobe (1990) [a3].lnx | LNX | `e641de533f278db2c220b882f096ddc6c338a1263a672c1861211b027ad4d376` | PASS | PASS | N/A — BIOS required | Xenophobe title and animated intro. |
| 116 | Xenophobe (1990).lnx | LNX | `d32427b4bb91e35a05374afc40243303517e58618d1b3b37b196282313ebefa2` | PASS | PASS | N/A — BIOS required | Xenophobe title and animated intro. |
| 117 | Xybots (1991).lnx | LNX | `5b6e7f937d4f4049083827fce8ec9ea3ff71da9deef0b2b62d03fc7475fdc3f0` | PASS | PASS | N/A — BIOS required | Xybots title and start prompt. |
| 118 | Zarlor Mercenary (1990) [o1].lnx | LNX | `842b749d4ab1af42526ee4ea1d9108ba533522e6763895d20527fc4c47c725c1` | PASS | PASS | N/A — BIOS required | Zarlor Mercenary title. |
| 119 | Zarlor Mercenary (1990).lnx | LNX | `f007ac110632b1806b1394178eee84f35db9fc2b75ecfa0d359f7fda7a5920f4` | PASS | PASS | N/A — BIOS required | Zarlor Mercenary title. |

## Previously flagged images

- Dragnet: sample demonstration; recognizable introductory output and sustained nonzero PCM. Exact audio fidelity is unverified.
- Both T-Tris variants: original rainbow/overlapping title effects are intentional; the standard image’s Timer 6 timeout was corrected in CP51.
- Lynx Diagnostic Cart: diagnostic menu and local green Pass! screen; external ComLynx peer is not certified.
- World Class Soccer: title, credits and scripted match/goal screen. No full match or physical console comparison claimed.

No confirmed startup blocker remains. See [hardware implementation](HARDWARE.md) for remaining emulator work and [testing](TESTING.md) for reproduction.

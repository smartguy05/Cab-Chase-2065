# Voice casting

**The rule:** every character has their own distinct voice, and keeps it for the whole game. No two characters share one.

## How voices stay consistent

1. **One recipe for each character.** It records the tool and version, voice, speed, pitch, effects and a pronunciation list. Once approved, it is locked.
2. **Every line is made from the recipe,** never from settings typed in by hand.
3. **One reference clip for each character.** New lines are compared with it before they are accepted.
4. **Tool versions do not change mid-project.** If a tool must be updated, that character is recorded again from the start.
5. **Nothing is reused.** Voices for crowds and ordinary passengers come from a separate pool, so nobody in the street sounds like Nana.
6. **A distance check.** Play random pairs of characters without names. If you cannot tell two apart, one is recast. Characters who share scenes are checked first.

Emotion comes from the writing, pacing and small speed changes within a locked range of 5%. The voice itself never changes.

## Casting, first pass

Chosen from Kokoro's voice list by name and type, **without hearing them**. The audition decides. "Blend" means mixing two voices into a new one.

### Main cast

| Character | Voice | Speed | Effects |
|---|---|---|---|
| **Dell**, option 1 | `af_sarah` | 0.95 | Clean |
| **Dell**, option 2 | `am_michael` | 0.95 | Clean |
| **Nana Quill** | `af_kore` | 0.88 | Pitch down slightly. Old radio when calling |
| **Ozzie Fen** | `am_puck` | 1.12 | Clean |
| **Tick** | `bf_alice` | 1.05 | Small speaker, light robotic edge |
| **Inspector Varga** | `bf_emma` | 0.92 | Police radio |
| **Sergeant Tolliver** | `am_eric` | 1.05 | Police radio, louder |
| **The Foreman** | `bm_daniel` | 1.00 | Perfectly clean and even, which is what makes it unsettling |
| **Cassian Roe** | `bm_lewis` | 0.90 | Clean, close |

### Fares

| Character | Voice | Speed | Effects |
|---|---|---|---|
| **Benny Two-Coats** | `am_liam` | 1.15 | Pitch up slightly |
| **Madame Oriel** | `bf_isabella` | 0.92 | Clean |
| **Astrid Lindqvist** | `af_alloy` | 0.95 | Clean |
| **Anders Lindqvist** | `am_fenrir` | 1.08 | Louder |
| **Big Lull** | `am_onyx` | 0.85 | Pitch down. Singing needs the music tool |
| **Sixpence** | `af_sky` | 1.10 | Pitch up, toy speaker, small crackle |
| **Father Grin** | `bm_george` | 0.92 | Clean, warm |
| **Dr. Sorrel** | `af_nova` | 1.00 | Clean |
| **Old Marguerite** | `bf_lily` | 0.82 | Thinner, aged |
| **Wren Adair** | `af_jessica` | 1.12 | Headset |
| **Nobody** | Blend of `af_river` and `am_echo` | 1.00 | A deliberate exception: the mix changes with each face, but always between these two |
| **Councillor Pell** | `bm_fable` | 0.95 | Clean |
| **Tobias Hask** | `am_adam` | 0.88 | Rough, slightly hoarse |

### The help

No single voices are left, so each is its own blend. **Not heard yet.** None shares a scene with a voice it is blended from, as far as the missions are planned. If one sounds like somebody else in the distance check, recast it.

| Character | Voice | Speed | Effects |
|---|---|---|---|
| **Posy** | Blend of `af_river` and `bf_lily` | 1.08 | Low and close. Radio with a party behind when calling |
| **Hettie Lum** | Blend of `af_bella` and `bf_isabella` | 0.92 | Pitch down slightly |
| **Teddy Voss** | Blend of `am_onyx` and `bm_lewis` | 1.05 | Clean |
| **Colm Reddy** | Blend of `am_liam` and `bm_fable` | 0.95 | Clean |
| **Bram Tolle** | Blend of `am_echo` and `bm_george` | 0.93 | Soft |
| **Ada Finch** | Blend of `af_aoede` and `bf_emma` | 0.88 | Clean |

### Small parts

Each speaks once or twice in Act 4. **Not heard yet.** Each gets a Piper voice used nowhere else, not even in crowds. The list is in `content/fares.json` under `small_parts`.

| Character | Voice | Mission |
|---|---|---|
| **The old lady at the Refuge** | Piper, voice to choose. Elderly, brisk | 15 |
| **Pell's daughter** | Piper, voice to choose. A light adult voice, pitched up | 17 |
| **The cook in the shaft** | Piper, voice to choose. Cheerful, over frying | 18 |
| **The control room engineer** | Piper, voice to choose. A crackling line | 18 |
| **The neighbour at the memorial** | Piper, voice to choose. Quiet | 18 |

### Radio

| Voice | Source | Speed | Effects |
|---|---|---|---|
| **Halo Classical**, Perpetua Vale | `af_aoede` | 0.90 | Clean broadcast |
| **The Terrace**, host | `af_bella` | 1.00 | Close and gossipy |
| **Ledger FM**, newsreader | Blend of `am_eric` and `bf_alice` | 1.08 | Clean broadcast |
| **Noodle Heights 88**, Uncle Bao | `am_santa` | 1.10 | Cheap microphone, kitchen noise |
| **Tramline**, host | Blend of `af_kore` and `bm_fable` | 0.92 | Station loudspeaker |
| **Lantern Bass**, DJ Moth | `af_nicole` | 0.90 | Whisper, deep echo |
| **Radio Understory**, host | Blend of `am_onyx` and `af_jessica` | 1.00 | Pirate static |
| **Old World Radio**, automatic voice | eSpeak NG, its own variant | 0.90 | Damaged tape |
| **The Drip**, the hermit | Piper, voice to choose | 0.80 | Large empty room |
| **Adstream**, the station itself | Piper, voice to choose | 1.10 | Bright, clipped |
| **Adverts:** Ascendant Lift, Halo Heights, Gleam, Lather and Light, Soft Landing, Upward Academy | Piper, 6 voices to choose | Varies | One fixed voice for each advertiser |
| **Adverts:** Uncle Bao's, Last Call Cabs, the Constabulary | Uncle Bao, Nana and the Foreman, in their own voices | As above | Radio |

**The parrot in mission 12** repeats Cassian Roe, so she uses his recipe, `bm_lewis`, with a parrot effect on top. She and Nobody are the only two exceptions to one voice for each character.

### GPS

| Voice | Source | Speed |
|---|---|---|
| **Standard** | `af_heart` | 1.00 |
| **Executive** | Blend of `bf_isabella` and `bm_lewis` | 0.95 |
| **Night Shift** | Blend of `af_sarah` and `am_liam` | 0.90 |
| **Old Hand** | Blend of `bm_george` and `am_adam` | 0.92 |
| **Budget** | eSpeak NG, a different variant from Old World Radio | 1.00 |

The eight ordinary passengers each get their own Piper voice, used nowhere else. Crowds use another separate set.

## Audition

Done on your computer. This is not game code, so it can happen now.

1. **Round 1:** Dell (both), Nana, Tick and Varga, three lines each: one joke, one order and one sad line.
2. **Decide:** good enough, or look for a more expressive tool. Do this before casting anyone else.
3. **Round 2:** everyone else, one line each. Run the distance check.
4. **Lock:** save the recipes and reference clips.

**Round 1 lines**

| Character | Joke | Order | Sad |
|---|---|---|---|
| **Dell** | "Seatbelt's there. It mostly works." | "Hold on to something. Not me." | "I know all their names. I never wanted to." |
| **Nana** | "You're late, dear. I've started worrying about the money." | "Get in the lift, turn off your lights, and do not argue." | "I sold them the key. I never asked which door." |
| **Tick** | "I have added a surcharge for the wall." | "Please descend. Please descend now." | "Two hundred and twelve fares. None completed." |
| **Varga** | "I'd applaud, if you weren't under arrest." | "All units, close the shaft." | "I signed that report. I was proud of it." |

**Licences:** Kokoro is fine for a game you sell. Every Piper voice must be checked one by one.

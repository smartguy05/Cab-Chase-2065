# Radio, voice and sound

Audio is made on your own computer, using the AI tools installed there. Songs are the one exception. The cloud side of the project writes the scripts, lists and direction. See [who makes what, and where](../production/art-production-and-steam.md#who-makes-what-and-where).

## Radio stations

Ten stations, two based in each layer. Signals spill over into the layers above and below, so what you can hear changes as you climb and fall. Near the edge of its range a station crackles and another bleeds in.

| Station | Based in | Heard on floors | Music | Host and character |
|---|---|---|---|---|
| **Halo Classical** | Halo | 780–1,000 | Strings and piano | Perpetua Vale, who has never been below floor 800 and is proud of it |
| **The Terrace** | Halo | 700–1,000 | Lounge and soft jazz | High-society gossip, often about your passengers |
| **Ledger FM** | Glassline | 560–900 | Clean electronic | Market news read with rising panic |
| **Adstream** | Glassline | 500–850 | Techno made from jingles | No host. Every song turns out to be an advert |
| **Noodle Heights 88** | Middles | 300–680 | Funk and soul | Uncle Bao takes calls and argues with all of them |
| **Tramline** | Middles | 250–620 | Old favourites | Tram delays, dedications, and a minute's silence for Line 9 |
| **Lantern Bass** | Shade | 80–420 | Heavy club music | DJ Moth, who only whispers |
| **Radio Understory** | Shade | 60–450 | Dub and hip-hop | Coded messages for smugglers, which hint at side jobs |
| **Old World Radio** | Sump | 0–250 | Rock and roll, newly written | An automatic station still running from before lift |
| **The Drip** | Sump | 0–180 | Slow ambient | A hermit reading other people's lost post |

At least two stations can be heard at any height, and up to four where layers overlap. Finding a station's Pirate Booster makes it available everywhere.

**How the radio behaves:**

- Stations keep playing when you are not listening, so changing back does not restart the song.
- Hosts mention what you did: a chase, a crash, a mission just finished.
- Police announcements cut in from Heat level 3.
- Music dips when Tick, the GPS or a passenger is talking.
- The radio can be switched off. A separate chase score fades in during pursuits, and can be switched off too.

**Built so far, 31 December 2026:** a first radio with songs only. The developer asked for it before the rest of step 2.9. The numbers are `radio` in `content/tuning.json`.

- **A station is on the air once one of its songs is finished,** whatever `on_air_from` says, until the story decides it. Songs that belong to one part of the story wait.
- **D-pad left and right, or Z and X,** go through the stations that your height can hear, and "Radio off" has a place among them.
- **The last 30 floors of a range crackle.** Outside it there is no signal, and the station comes back by itself when you do. The top and the bottom of the city are no edges.
- **Each station plays its jingle** after every second song, since 1 January 2027. They keep their whole ending, so they last 6 to 9 seconds and not 5.
- **Every station begins somewhere else in its songs** each time the game starts, and goes on while you hear another one.
- **Two players share one radio.** Each can change it, and it is as clear as for the one who hears it best.
- **A Pirate Booster that somebody has found** makes its station clear at every height, since 31 December 2026.
- **It starts on,** with the station that is clearest where you are. Its volume is in the settings.
- **Licence:** the songs in `game/Music/`, 37, six jingles and three chase loops on 1 January 2027, were made with ACE-Step 1.5, which has the MIT licence. Selling the game is allowed.
- **To add songs:** run `game/tools/import_music.py`, then build. It evens out how loud they are.
- **Still missing:** hosts, news, adverts, another station that bleeds in, police announcements, and the dip while somebody speaks.

**The chase score plays** since 1 January 2027. First draft, heard by nobody yet. The numbers are `chase_music` in `content/tuning.json`.

- **It comes in with a chase,** in 2.5 seconds: the quiet loop at Heat 1 and 2, the middle one at 3, the wild one at 4 and 5. Another one takes over on a beat, within one bar.
- **Half as loud while they search,** and gone in 5 seconds while the cab hides and once it is over.
- **The radio steps back** to an eighth of its loudness meanwhile, and goes on.
- **Music** in the sound settings is its volume. At 0 there is none, and the radio stays as it is.
- **The loops are pieces of the songs,** cut on a beat where the music never stops, because each song fades out at its end. Where they begin and how long they are is in `import_music.py`.

### News, traffic and adverts

Every station breaks for short spoken pieces, like real radio. The writing and voices are made ahead of time with the voice tools on your computer, then chosen by the game to match what is happening. Nothing is generated while you play.

**News carries the story.** After each mission, stations report what happened, and they do not agree with each other. Ledger FM repeats Ascendant's version. Noodle Heights 88 has what callers saw. Radio Understory has the truth, in code. Players who change stations piece together more than Dell is told.

| Act | What the news says | What is really happening |
|---|---|---|
| **1: Off the Meter** | A bank robbery, a stolen necklace, a "minor lift flicker" in the Shade | The flickers are the first sign of the grid failing |
| **2: Regulars** | A mystery cabbie becomes a folk hero. Ascendant announces a "Lift Renewal Programme" | The programme is the Cut, with a friendly name |
| **3: Load-Shedding** | Leaked grid logs are "forgeries". The Shade blackout is blamed on residents overloading the system | It was a test. A Tramline host stops reading the script and says so |
| **4: All the Way Up** | Stations go silent one by one, or all read the same statement | Ascendant is taking them over. Pirate signals fill the gaps |
| **After the ending** | Every station covers it, differently for each ending | |

**Adverts tell the story from the side.** They start silly and turn sinister, and most are for things you can see in the city.

| Advertiser | Early | Later |
|---|---|---|
| **Ascendant Lift** | "Holding you up since 2078." | "Do you really need to live so low?" Then, in the third stage, relocation offers for the Shade, with very small print |
| **Halo Heights Homes** | Sunlight by the hour | Panic selling |
| **Uncle Bao's Noodles** | A jingle that never leaves you | Free meals for people from the blackout |
| **Last Call Cabs** | "We don't ask. Please don't tell." | Off the air after the raid in mission 14, then back again |
| **Plumb Airspace Constabulary** | "See something? Say something." | Your own cab, described badly, with a reward |

**Traffic reports are useful as well as funny.** They describe things that are really happening in the game, so listening gives you an edge:

- a roadblock, tram strike, closed lane or smog bank, by district
- the chase you just caused, reported a minute later
- jams on the official GPS route, which is a hint to take a shortcut

**How it behaves:**

- A break lasts 15 to 30 seconds, about every two or three songs. Chases and passenger conversations hold it back.
- News waits until a mission is finished, so it never spoils one.
- Nothing essential is *only* on the radio. A player who never turns it on still follows the story.
- Important bulletins can be replayed in the garage.

**First target.** The Act 1 part is [written](../story/act-1-script/README.md):

| Type | How many | How it is counted |
|---|---|---|
| News | 54 | Three versions for each of the 18 missions |
| Traffic | 52 | Four situations for each of the 13 districts |
| Adverts | 54 | Nine advertisers, three stages, two each |
| Endings | 10 | Five stations, two endings |

The second-stage [adverts for Act 2](../story/act-2-script.md#darker-adverts) are written too, with eight extra that wait for a mission. So are the [third-stage adverts](../story/act-3-script.md#the-radio-in-act-3), and a fourth stage for [after the ending](../story/act-4-script.md#the-radio-after-the-ending). The [Halo's two stations](../story/act-3-script.md#the-halos-two-stations) are written from mission 12 to the end.

That is 170 short pieces, before the extras. The first 66 average about 6 seconds, so a break plays three or four, and the whole set is under 20 minutes of speech.

### Making the music

**Decided:** songs may come from an online service, as long as they are all made ahead of time. Nothing is generated while the game runs, so there is no ongoing cost.

| Option | How it works | Rough cost for 60 songs | Can they go in a game you sell? |
|---|---|---|---|
| **Suno**, on its website | Made by hand. There is no public Suno API yet, only unofficial ones, which are best avoided | One month of Premier (60 downloads) or three of Pro (20 a month) | Yes, for songs downloaded on a paid plan. The rights last after you cancel |
| **Google Lyria**, by API | Claude can run it in batches on your computer | Reported at about $0.08 a try. Five tries for each song is about $24 | Probably. Read Google's terms first |
| **ElevenLabs Music**, by API | As above | Reported at $0.15 a minute. Five tries at three minutes each is about $135 | Careful. Reports say "studio games" need a special agreement. Ask before using it |
| **ACE-Step 1.5**, on your computer | As above | Free | MIT licence. Untested on your graphics card |
| **ACE Music V1 Flash**, on your computer | Its own app, by hand or in batches. Newer than ACE-Step | Free | Probably, but read [its licence](https://huggingface.co/ACE-Music/ACE-Music-V1-Flash/blob/main/LICENSE) first. See below |

**Plan:** make the same three songs with Suno, Lyria and ACE-Step, one each for Noodle Heights 88, Lantern Bass and Halo Classical. Pick the winner by ear. Different stations can use different tools, which would also help them sound different.

**ACE Music V1 Flash** came out in December 2026 and is not in the plan yet. It is a candidate for the same test.

- **Good for us:** length, speed, key and metre are settings, not hints. It can redo one bad part of a song and keep the rest.
- **Your graphics card is the doubt.** Its makers say 8 GB is enough, but measured that on NVIDIA. The smallest AMD cards they list are newer than yours and have 16 GB on Linux.
- **Licence, as reported and not yet read by us:** you own what you make, and selling is allowed. Above $500,000 a year you need a separate licence. A product that uses the model must link to ACE Music. Whether that covers a game that only contains finished songs is not clear, so a line in the credits is the safe choice.
- **Do not use its cover feature** for the game. It needs extra models that are for non-commercial use only.

**The prompts** are in `content/music.json`: 78 tracks, 51 for Act 1 and 27 for the four stations that open later, each with a style, speed, key, length and any words. The music prompt page in `review-site/music/` words them for each tool. They name no real artists or songs. First draft, not tried in any tool.

- **Every station has six songs.** Halo Classical's first is the one from the music test.
- **Some host lines belong beside one song,** such as "That was a piece for strings". They play only just before or after it. The pairs are `beside_songs` in `content/radio.json`.
- **Two songs are held back** (`song_times` in `content/radio.json`). Halo Classical's loud one, "All the Doors Shut", plays only between mission 14 and the ending. The Drip's "Something Goes Past" never plays in missions 15 and 18, because it could be mistaken for the Sweeper. If one is playing when its time ends, the station fades to another song.
- **Prompts never name an unwanted sound,** because some tools then add it. Suno has a box for sounds to leave out. The others do not, in the kind of request we use, so listen for them and throw the take away.
- **Old World Radio's songs never joke about the city.** They were recorded before it existed, and that is the joke. One of them names the place where [mission 18's door](../story/missions/act-4.md) is, and nobody mentions it.
- **The Drip has no electrical hum,** because a hum that stops is a warning in mission 13.
- **Singers are not characters.** If a singing voice sounds like somebody in the cast, make another. The one exception is Big Lull, who should sound like himself.
- **Tramline never plays a song about falling.** Its host says so.
- **No sirens or alarms in any song,** so nobody mistakes the radio for the police.
- **Chase music** is three loops at the same speed and key. The game fades between them as Heat rises.
- **The title screen and the garage have their own music.** In the garage, the radio takes over if the player turns it on.

**Names change quickly.** As of December 2026, Google's pages mention newer Lyria models than this doc was written for, and Suno still had no public API. Check each tool's current model, price and terms before paying.

Prices come from third-party reports, so check them before paying. Keep the receipt, date and prompt for every song.

**DJ chatter is made with the voice tools on your computer.** Hosts have to say exact lines about what the player just did, so they use the same voice tools as everyone else.

**First target for each station:** 6 songs, 10 host lines and a station jingle. News, traffic and adverts are counted separately above, and are shared between stations. That is 60 songs in total. Adstream has no host, so its 10 lines are extra adverts.

## Voices

Fully voiced, using AI voice tools on your computer.

| Tool | Use it for | Licence notes |
|---|---|---|
| **Kokoro** | Main cast, radio hosts and most GPS voices | Apache 2.0, fine for a game you sell |
| **Piper** | Extra voices for passengers and crowds | Each voice has its own terms. Some are non-commercial, so check every one |
| **eSpeak NG** | The Budget GPS voice, and old machines in the Sump | Its robotic sound is the joke |
| **VOICEVOX** | Japanese announcements and adverts, for background colour | Each voice has its own terms and usually needs a credit. Check before use |

**Limits to plan around:**

- Kokoro has 28 English voices: 20 American and 8 British. The cast, hosts and GPS need about 35. Blending voices, changing pitch and speed, and adding radio or robot effects covers the gap.
- These tools read clearly but do not *act* much. Comedy, fear and grief are the risk, and the story leans on all three. Big Lull's singing will need a music tool.
- **Audition first (decision D20).** Make the same three lines for Dell, Nana, Tick and Varga. If they do not land, look for a more expressive local tool before writing the full script.

| Character | Voice direction |
|---|---|
| **Dell**, two or more versions | Dry, tired, warm underneath. Never shouts unless falling |
| **Nana Quill** | Low, unhurried. Sounds like a hug and a threat |
| **Ozzie Fen** | Quick and bright, trips over words when excited |
| **Tick** | Precise and prim. Very slightly robotic. Best comic timing in the game |
| **GPS**, five voices | See the [GPS section](../gameplay/exploration-and-progress.md#gps) |
| **Benny Two-Coats** | Nervous and breathless, laughs at the wrong time |
| **Madame Oriel** | Grand accent that slips when she is frightened |
| **Astrid and Anders** | Hers is flat and controlled, his is loud and delighted |
| **Big Lull** | Very deep and gentle. Sings |
| **Sixpence** | Toy speaker, cheerful, a little broken |
| **Father Grin** | Smooth and kindly, always selling |
| **Dr. Sorrel** | Calm, clipped, exhausted |
| **Old Marguerite** | Thin, sweet, completely certain |
| **Wren Adair** | Fast and guarded, half laughing |
| **Nobody** | Several voices, changing with each face |
| **Councillor Pell** | Rich public voice, cracks in private |
| **Tobias Hask** | Rusty from years of not talking |
| **Inspector Varga** | Quiet and exact. The calmest person in every chase |
| **Sergeant Tolliver** | Sports-star confidence |
| **The Foreman** | Polite call-centre calm |
| **Cassian Roe** | Reasonable, patient, chilling |

Exact voices are assigned in the [casting doc](voice-casting.md).

**Rules for AI voices:**

1. Every character has a unique voice and always keeps it.
2. Use original voices. Never copy a real person's voice without their permission.
3. Check that each tool's licence allows its output in a game that is sold. Some free models do not.
4. Keep a record for each file: tool, version, voice, settings and script line. You need it to redo a line later and for Steam's AI disclosure.
5. All lines are recorded before release. Nothing is generated while the game runs.

## Script format

Each spoken line gets an ID, so text, audio and subtitles stay matched.

| Line ID | Who | When | Text | Direction |
|---|---|---|---|---|
| `M03_ASTRID_010` | Astrid | Bag of cash bursts | "That was the *rent*, Anders." | Flat |
| `GPS_NIGHT_004` | Night Shift GPS | Leaves the route | "Sure. That works too." | Tired, kind |
| `HEAT_TICK_011` | Tick | Leaves a lane in view of police | "That is not a lane. That is a laundry." | Prim |
| `NEWS_LFM_013` | Ledger FM | After mission 13 | "Ascendant has thanked Shade residents for their patience, and asked them to use less." | Smooth |
| `RAD_NH88_021` | Uncle Bao | After mission 3 | "If you're missing money over Tangle Market, no you're not." | Delighted |

The full scripts are in `content/script/`. The pages about them are listed in [the docs index](../README.md).

## Sound effects

Engine and thruster sounds for each cab, changing with speed, damage and lift strength. Wind, traffic, tower hum and crowd noise for each layer. Police sirens that tell you which unit is behind you. Damage sounds that match the [visible damage](../gameplay/gameplay-systems.md#visible-damage) stages.

**Stand-ins in the game,** built on 30 December 2026. The game makes them itself, so there is no licence to check. Step 2.E replaces them with recordings. The numbers are `sounds` in `content/tuning.json`.

- **Engines:** the Hackney is heavy, the Wasp thin and angry, the Brick deep. They rise with speed, pushing and boosting, and stop when you go dark. Then only the wind is left.
- **Damage:** a loose panel rattles below 50% health, a thruster coughs below 25%, and an alarm sounds below 10%.
- **Sirens:** the Wrench has two notes, the Snake slides up and down, and the Drip drips, quicker when it is close. Only units that chase you are heard, up to four at once and 320 m away. A Drip also drips while it searches.
- **A near miss** rushes past.
- **The city round you** changes with the height, over 40 m:
  - **Sump:** a deep drone, groaning steel and drips.
  - **Shade:** a rumble, drips with an echo, and now and then somebody's music through three walls.
  - **Middles:** traffic, people in the distance without words, and pans.
  - **Glassline:** a clean chord, and lifts that arrive.
  - **Halo:** wind and birds.
- **Places in the Shade:** the Heart beats every 4 seconds, together with its wheel, the Organ whistles in B flat, and a club plays through the Bass Bins. All three are heard within 260 metres. The Heart is also felt in the controller.
- **Whoever passes:** the five closest vehicles, up to 90 m away, and the closest trains, up to 220 m. Long ones sound deeper. All of them sound higher as they come and lower once they are past.
- **Crowds close by** since 1 January 2027: many people at once without words, within 90 m. They get louder, higher and quicker when they run from a cab.
- **Menus, money, doors and news** since 1 January 2027: a tick, two notes up for yes and down for back, coins, a till, a door that hisses open and falls shut, a call from the office, and a few notes when a job is done or lost. They have no place in the city. Their numbers are `sounds.chimes`.
- **What happens in the cab** since 2 January 2027, with the same volume as the menus:
  - **Going dark** sinks away, and comes back with a hum.
  - **The police:** a shutter when a camera begins to watch you, three notes as a gate reads your plate, two low blows when a chase begins, two bright notes when you got away, and a clunk when they have you.
  - **Accessories:** smoke hisses, others start up, and one that does not work now only clicks.
  - **The GPS** has a small sound for a new destination and one for arriving.
  - **The collision warning** ticks twice on the side of the danger, once when it begins. It stays quiet until 3 seconds without danger have passed, or dense traffic would never let it stop.
- **Landmarks close by** since 2 January 2027, within 170 m: the Ladle and the Tuna buzz and sometimes fail, the Big Scale and both wheels creak, the Ticker clicks with a small bell when a price changes, the Woman with the Soap has a tune of a few notes, and the Slant groans where it leans on its neighbour. The Great Dome is full of birds, the peacock calls from its stairs, airships hum at the Long Goodbye and three notes come before a call, the Needle pulses and stutters, the sideways chandelier tinkles in a draught, the Promise buzzes, and a waltz plays behind the door of ON AIR. Which one sounds how is `sounds.places`.
- **Hidden things close by** since 2 January 2027: after the small bell a dog nods, a cat purrs, a sign swings on its hooks and a booster crackles. So you hear what you are looking for.
- **Still missing:** the smaller landmarks, weather, and what passengers and screens say.

## Options

Separate volumes for voice, music, radio, effects and GPS. Subtitles on by default, with speaker names and adjustable size.

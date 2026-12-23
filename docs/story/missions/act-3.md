# Act 3 missions

Missions 10 to 14, step by step. First draft: worked out on paper and on the map, never flown. The game reads `content/missions/`, and this page explains the thinking. The lines are in the [Act 3 script](../act-3-script.md), and where they differ from this page, the script wins.

| # | Mission | Teaches | The feeling |
|---|---|---|---|
| 10 | Blind Spot | Slow, steady flying under pressure | "It has a job number" |
| 11 | Somebody Else | A destination that keeps changing | "I know where he is. I must not say so" |
| 12 | The Honourable Gentleman | The Halo, and a way out of it | "It is so beautiful. How could they" |
| 13 | Blackout | Rescue runs with failing lift | "Tonight nobody is chasing anybody" |
| 14 | Nana's Fare | Losing your base | "Not her" |

**The thread:** in Act 2 every passenger left a piece behind. In Act 3 each mission causes the next.

| Mission | What it causes |
|---|---|
| 10 | The leaked logs prove Line 9 was a test. Ascendant calls them forgeries, so only a person can prove it now |
| 11 | Ascendant looks for that person. Nobody finds the trail, and lets it go |
| 12 | Pell runs, and says what the Cut is, how high, and when. Nana hears it all on the radio |
| 13 | Ascendant rehearses the Cut, and it goes wrong. Nana runs the rescue on an open channel, so now the police know where she is |
| 14 | They come for her. She tells Dell what she did |

**Dell** learns in mission 10 that they did not drop Line 9, and in mission 14 that the person who gave them a job helped to do it. Between those two, Dell stops working for money. Missions 13 and 14 pay nothing.

**When:** missions 10 and 11 are in week 4, and 12 to 14 in week 5. Who knows what is in [calendar and clues](../calendar-and-clues.md). The new rules are in the [systems reference](../../gameplay/systems-reference.md#rules-added-for-act-3).

**To review it,** use the page kept in `review-site/missions/act-3/`. After changing this doc, run `python3 review-site/missions/build.py`.

## 10. Blind Spot

**Fare:** Wren Adair, who does not exist on any record. **When:** 20:10, clear. **Pay:** 1,300. **Target:** 6:00 from pickup.

| Beat | What happens | Purpose |
|---|---|---|
| **Pickup** | The Billboard ledge. Tick counts the passengers, and gets none. Wren has never had an identity. A gate cannot name her, but it can tell that the seat is not empty, and an empty seat with somebody in it is what worries it | Who she is, in one joke |
| **Practice** | On the way, Wren reads somebody's lunch orders. Hold it slow and steady for 8 seconds and a bar fills. Speed or a sharp turn pauses it | Learn it with nothing at stake |
| **Colm** | He is on the front of the Needle with a bucket. The four cameras there are thick with soap. The one on the roof is behind glass: "That one's yours, now" | Colm's good deed, and why Wren is still needed |
| **Plug in** | Hover 10 seconds at the server roof while she joins a cable. The roof camera is the only one left. She turns on Tramline. "You don't get this one up here. You do now." **Checkpoint** | The assist, or a cleverer way round |
| **The work, first half** | 30 seconds, anywhere within 500 m of the roof. One slow lap of the Needle does all of it. Two patrols go by | Being slow while you want to be fast |
| **Below** | Far beneath you the glow in the fog goes out. Six seconds. It comes back. Up here, the lamps never dipped | The flicker, seen from the side that does not feel it |
| **The work, second half** | 30 more seconds, and nobody talks | Your hands know what to do now, so you can look |
| **The minute** | Wren keeps Tramline on, very low. "It's fourteen minutes past eight. We'll take a minute now, for Line 9." The radio goes silent, and the dashboard clock says 20:14 | The silence belongs to the city, and then to Dell |
| **The log** | Wren reads it out in that silence. "Tramway Cross. Fourteen minutes past eight. Lift, off." Then the brakes. Four seconds *later*. "It isn't a fault. It's got a job number." | Dell did not drop Line 9. The biggest moment so far, and it is said quietly |
| **One more line** | They got into the tram controls with real codes. Somebody gave them the key. Nana, on the radio: "Does it say who?" It does not. It only gives the key's number: 73 | Nana now knows for certain. Players who noticed her silence in mission 8 will notice this |
| **Alarm** | The Foreman wishes everyone in the Plaza a pleasant evening, and closes it. Heat 60. **Checkpoint** | The chase, only after the scene is over |
| **Drop-off** | The Ledger Row service door. Teddy's friends take her down by the staff stairs. She is giving the logs to every pirate station tonight | Everyone will know. It will not be enough |
| **After** | Late that night. The cab is parked, engine off, and the logs are on the radio. Tick asks whether to start the meter. "No." Then Benny calls. "I heard it. Frankie would've..." He stops. Neither of them hangs up | Dell did not kill 212 people. Nothing else happens until that has been felt |

**Getting to the roof**

| Way | Good for | Catch |
|---|---|---|
| **Straight in, using the assist** | Simple. The roof camera goes blind for 20 seconds while you hold steady | Uses your assist |
| **Up the Cooling Fins** | You come up behind the camera, which looks south-west. You keep the assist | A chimney 5 metres wide |
| **Straight in, seen** | Quickest | 5 ID, and any offence there is witnessed |

**Ways out of the Plaza**

| Way | Good for | Catch |
|---|---|---|
| **Between the fins** | The nearest hiding place, and too warm for drones | Narrow, and the interceptor waits outside |
| **Inside the letter O** | Fits a cab exactly | You cross the front of the building |
| **Loading Bay** | The doors shut behind you on schedule | They shut in front of you too |
| **Past the scanner gate** | The quickest way home | 25 ID, unless you saved the assist |

- **Fails if:** caught, wrecked, or Wren bails out.
- **Bonus:** never pause the bar during the 60 seconds, +200.
- **Opens:** the fourth group of [Line 9 Records](../../gameplay/exploration-and-progress.md#line-9-records), **Slow Pass** and **Through the Glass**.
- **The log always plays,** and nothing may interrupt it. No radio, Tick, Foreman or GPS voice. If a patrol is chasing you, it waits.
- **The clock runs at real speed here,** and waits at 20:13 until the work is done. So the log is always read at 20:14, however you fly.
- **Benny's call always plays,** and no job is offered until it is over. It is about 40 seconds, and you do not have to fly.
- **Why the gates still cost ID:** scanners match a face and a seat. Wren gives them a seat with no face, which is worse than a bad one.
- **A paused bar never empties.** You lose time, and the bonus.

**On paper**

| | Quick | Slow |
|---|---|---|
| To the roof | 1:21 by the Skyline Cut, ID 0 | 1:36 by the lanes, three gates: up to 75 ID |
| The work | 60 seconds: one lap at 75 km/h | About 1:40, with pauses |
| Escape | Heat 60, a 40-second search, or 20 hidden | Seen again: Heat 70, 50 seconds |
| Time | About 5:20, and the call after it | About 7:30 |
| Pay | 1,300 + 325 + 195 + 130, a tip up to 260, and 200 bonus: **2,410** at best | About 1,450, less repairs |

**Check in play:** a minute of slow flying must feel tense, not dull. If it drags, add a third patrol before you shorten it.

## 11. Somebody Else

**Fare:** Nobody, a spy whose face changes. **When:** 16:30, fog. **Pay:** 1,400. **Target:** 8:00 from pickup.

| Beat | What happens | Purpose |
|---|---|---|
| **Pickup** | The Corner cafe, where Sixpence sold the papers. Dell half remembers this person. "You bought those drawings." "Did I? For them, I expect. A banker was keeping them, in case he ever needed a favour." | Ascendant wanted its own drawings back. The banker did too, which is why the news offered a reward |
| **Why Dell stays** | Dell learned last night what Ascendant did. "I should put you out right here." Nana, on the radio: "Keep them talking, dear. Find out what they want." | A reason to drive a spy to Ascendant's front door. From here Dell is the one doing the spying |
| **The lobby** | A banker gets out at Ascendant. A schoolteacher gets back in. Two drones look at your cab for as long as you wait | The trick, seen once before you need it |
| **First change** | You set off for the bank. 300 metres on it is somewhere else, and a different face. **Your ID drops to 0** | The new thing. Annoying, and then wonderful |
| **The job** | Ascendant has lost an engineer. He warned them about something, then he vanished, and now they would like him back. His name is Tobias Hask. His staff file says he won second prize for tomatoes | Dell knows a man with tomatoes. So does the player |
| **The florist** | The shop is shut. The florist has retired. So Nobody gets out as a little old lady he has met before, and the door opens at once. **Checkpoint** | The best joke in the act. The florist never says a word, only turns his order book round |
| **The trail** | Tomato feed and a lamp, every month, paid for by a doctor in the Shade. "Dr. Sorrel's clinic, please." | You are now driving a spy straight to him |
| **Called in** | The florist has rung the police about an old lady. Heat 60. **Checkpoint** | The chase, and nobody planned it |
| **The quiet** | Hidden, engine off. Nobody has forgotten which face was first. "What was I looking for?" Dell: "Nobody." A long silence. "Then that's who I found" | Dell lies to protect a stranger. Nobody lets them |
| **Second change** | "The noodle plaza. I think I like noodles." ID drops to 0 | The one who was looking got out at the florist's. This is somebody else |
| **Drop-off** | They tell Ascendant the trail is cold. Then they ask Dell which face they had when they got in | Funny, and very sad |
| **After** | Dell, alone: "Tick. The old man with the tomatoes. Don't write that down." Tick: "Write what down?" | Tick forgot a charge once, and blamed a fault. This time it means it |

**Why it is a lie, and why it works.** Nobody is good at this job and does not believe Dell for a moment. They choose to be a person who does. Dell has bought some time, no more: Ascendant can hire somebody else.

**What the changes cost**

| Change | If you follow the GPS | If you know the city |
|---|---|---|
| **Bank to florist** | Nothing. They are 21 seconds apart | Nothing |
| **Clinic to noodle plaza** | About 1:10 from the Middles | The same, unless you took a chute. From the Shade it is a long way back up |

So the second change never punishes a player who is hiding in the Middles, where the nearest places are.

- **Fails if:** caught, wrecked, or Nobody bails out.
- **Bonus:** never be Made, +200.
- **Opens:** **Three Addresses.**
- **Nobody has no assist.** Two clean slates are enough.
- **The quiet talk always plays,** once you are safe, and nothing interrupts it. The second change waits for it.
- **Dell never says where Hask is** while Nobody can hear. If the player asks Dr. Sorrel by taking one of her jobs, she says she has a great many old men.
- **Marguerite's face** is her own model with nothing new to make. The voice is Nobody's, which is why the florist is the only one fooled.

**On paper**

| | Quick | Slow |
|---|---|---|
| To the lobby | 2:06 by the Drop. ID 10, a gate and a camera: 40 | 2:51 by the ramp. ID 10 |
| At the lobby | The drones, then the gate again: about 80. Then 0 | The drones: about 25. Then 0 |
| To the florist | 1:40 by the Drop, two gates: 50 | 2:54 by the ramp, one gate: 25 |
| The chase | Heat 60, a 40-second search, or 20 hidden | Seen again: Heat 70, 50 seconds |
| Time | About 7:15 | About 10:00 |
| Pay | 1,400 + 350 + 210 + 140, a tip up to 280, and 200 bonus: **2,580** at best | About 1,550, less repairs |

**Check in play:** the first change must feel like a trick played *for* you. If players groan, make it come later, when their ID is worse.

## 12. The Honourable Gentleman

**Fare:** Councillor Auberon Pell, whom everybody recognises. **When:** 07:10, clear. **Pay:** 2,000. **Target:** 8:30 from pickup.

| Beat | What happens | Purpose |
|---|---|---|
| **Pickup** | The same door, the same borrowed hood. Tick: "Good morning again, sir." Pell needs to go home, pack, and never go home again | He is the man from mission 6, and now he has a name |
| **The pass** | He can sign one for the Halo. Dell mentions a lunch. He signs. "How do you spell Marrow?" "The way it was in the report" | The Halo opens, and Dell is not above a little pressure |
| **The first gate** | Everyone knows his face, so it costs double: 50 ID. Two cash haulers are going the same way | Hiding behind a truck, from mission 2, now that it matters |
| **Gate Nine** | A long ramp, and officers at the top. Bram is on the radio. He knows who is on duty, and that the officer's baby was up all night. "Ask after her. Then go quietly." The pass does the rest | Bram's good deed, and how to bluff Gate Nine |
| **Sunlight** | You come out above the clouds, into real sun. Dell says nothing for a while. Tick: "I am told that is normal" | The most beautiful place in the game. It has to be |
| **The house** | Pell goes in. Bram stands at the door with two sleepy children. "He's packed one case. There are three of them live here" | What kind of frightened he is |
| **The bins** | You wait round the back in the staff bay. A cleaner comes past with a bag. "Don't mind me, dear. Nobody does. I do Mr. Roe's bins" | Ada, for six seconds. She is the most important person in the story |
| **The Aviary** | Pell will not leave without his witness. It is a parrot. The council has its lunches here, and she has heard every one. **Checkpoint** | What "there was a lunch" meant |
| **"Everything below three-fifty"** | The parrot says it in another man's voice, calm and kind. "Everything below three-fifty. More wine?" | The first time you hear Cassian Roe. The height of the Cut, and the horror of it |
| **The birds stop** | All of them, at once. It was a recording, and somebody has switched it off. The Foreman: "Councillor Pell is unwell. Please bring him home." Heat 80 | The most frightening moment in the act, and it is silence |
| **Escape** | Through the dome, between the trees, with real birds going up in clouds. The only official road is blocked | The new place at full speed |
| **What he signed** | When it is quiet: the end of next week. Dell starts naming floors. The Paper Tiger, 245. The shelter, 235. The rehearsal hall, 230. The clinic, 215. Pell asks them to stop | Everybody you have driven, counted by floor. Nana is listening |
| **"What do they think they're standing on?"** | Dell asks it. Everything above floor 350 is built on what is below. Pell: "Nothing. That is the beauty of it. All of the lift, for the top. It won't need to stand on anything. It will be held." Dell: "That's what they told us" | Why the rich floors do not expect to fall, in Ascendant's own slogan |
| **Drop-off** | The Chapel of Calm. Grin takes the parrot, and then the man. "I'll hear the rest of it now, my son. Properly" | Grin meant to rob him once |

**Ways out of the Halo**

| Way | Time to the chapel | Catch |
|---|---|---|
| **Gate Nine, using the assist** | About 4:25 | Pell telephones, and the roadblock lifts. Two scanner gates at double ID: 100. You will be Made |
| **The linen chute** | About 0:45 | A hole 5 metres wide beside the Aviary. Interceptors will not follow. Bram mentions it if you have not found it after 15 seconds |

**The linen chute** is how the Halo's sheets go down to be washed, and it comes out in Billboard Gorge, because that is where the help live. It has no compactors. Nobody up there could bear a creased sheet.

- **Fails if:** caught, wrecked, or Pell bails out. He hates being chased twice as much as most people.
- **Bonus:** never be Made, +250.
- **Opens:** the Halo, the **Gate Nine** lesson, and **The Minister**.
- **The pass still works afterwards.** The person who cancels passes was Pell.
- **Ada's moment and the talk about the floors always play,** with nothing over them. If you have done jobs for the help, Ada's line is the same: she does not know you yet.
- **The parrot sits on Pell's knee** for the rest of the mission. During the chase she asks for more wine, twice.
- **Pell is not a proof.** The council says he is on holiday, and a parrot cannot swear an oath. Dell still needs Hask.
- **His children are safe.** They live at floor 940, and Bram stays with them. He leaves without telling them. **He must come back for them in Act 4,** or this is only cruel.

**On paper**

| | Quick | Slow |
|---|---|---|
| Up | 2:30 to the house. Behind the haulers, ID 0 | The same, with a scan: ID 50, and Flagged |
| Across | 1:24 to the dome | The same. There is no quicker way yet |
| Away | A few seconds to the chute, Heat 80. A 50-second search, or 25 hidden | Gate Nine: Made, and about 4:30 with a chase behind you |
| Time | About 7:20 | About 11:30 |
| Pay | 2,000 + 500 + 300 + 200, a tip of about 300, and 250 bonus: **3,550** at best | About 2,150, less repairs |

**Check in play:** the ride up is two and a half minutes of slow lanes. That is on purpose, because the sunlight needs a wait. If it is dull, move Pell's talk here.

## 13. Blackout

**Fare:** whoever is there. **When:** 21:40, clear. **Pay:** nothing. **Target:** 7:00 from pickup.

**There is no Heat, no ID and no fine in this mission.** Nobody is looking at you.

| Beat | What happens | Purpose |
|---|---|---|
| **Counting** | You are parked at the Refuge in the Slant, bringing blankets. An old woman is feeding coins to the sideways chandelier. The residents take turns to pay for it, and it is her week. The lamps dip. Everybody counts now, out of habit. "Five. Six. Seven." This week that is where it stops. "Eight." Nobody says nine | The whole calendar, in one breath |
| **Load** | The tower is leaning further. Ozzie, on the radio: "There's enough to hold a car still. Not enough to move one. Unless you've got Gerald." As many as will fit. The old woman puts in her last coin first | Why it has to be you |
| **Nana** | She gives up on codes and calls every cab hanging in the Shade, on the open channel. None of them can move, but all of them can see. They tell her where people are, and she has one cab that flies. A voice answers that is not a cab. "This is Varga. My cars are down. I have forty officers on foot. Where do you want them?" A pause. "The stairs, dear" | The two sides join up, in one line |
| **First run** | The Slant to the shelter, in the dark, by headlight. Stalled cars hang in the lanes. The hum drops, and two seconds later so do you, and so do all of them | The new flying |
| **The shelter** | It is the only building not creaking. It has a lift regulator, because you and Big Lull stole one in mission 4. Dr. Sorrel has beds. Varga is carrying water. **Checkpoint** | The first crime that mattered is saving everybody. And it is the first time you and Varga have been in the same room |
| **The Paper Tiger** | The dance floor is sinking at one end. Tolliver is holding the other. His interceptor was moving when it began, so it fell, and it is lying on the bar. He has four children, a grandmother and a cello. "No cameras tonight, cabbie. Take them" | He is a good man, when nobody is watching |
| **Second run** | Full, and heavy | |
| **The rehearsal hall** | The last lanterns have gone. You cannot see it. But the Choir is singing, so you fly to the sound | The best moment in the mission. Steer by ear |
| **Big Lull** | He is holding up the roof, and carrying the tune. The apprentices go first. When they are out he will put it down, and walk | He never stops singing |
| **Third run** | As you land, the singing across the Shade stops. Then the hum comes back, and the lights, from the top of the city down. And then the singing | The longest four seconds in the game |
| **Wren** | On the radio: "It's got a job number, Dell. It was booked. Sixty seconds, turned halfway down. They couldn't get it back up" | It was a rehearsal, and the grid nearly died of it |
| **Varga** | She walks up to your window. "I was told to keep my people above three-fifty tonight. I was told at lunchtime." She looks at the cab for a while. "Go home, Marrow. Before I remember who you are" | She has worked it out, and she let you go |
| **After** | In the empty Refuge, the sideways chandelier comes back on, before any other light in the Slant. Her coins are still in the meter | A small thing people paid for themselves |
| **Three hours later** | The screen fades, and the clock says 00:40. Everybody is out. Nana has talked all night on an open channel, and is hoarse. "Come home, dear" | Ozzie says anybody could have traced her. She knows |

**How the blackout flies**

| | |
|---|---|
| **Lift** | Turned down, not off. A car that is standing still stays up. A car that was moving fell |
| **Climbing** | 40% slower, in the Shade only |
| **The sag** | Every 40 seconds the hum drops. 2 seconds later your lift falls to a fifth for 2 seconds, and you lose about 16 m. Everything hanging near you drops too, and stops again |
| **Light** | Yours, and candles. Every lamp, sign and lane edge in the Shade is off |
| **Traffic** | Nothing moves. Cars hang where they stopped |
| **Full cab** | As heavy as Big Lull: slower climbing and wider turns |

**Nobody dies because you were slow.** Each place can hold for a time. After that somebody else gets there first, and tells you on the radio. People do die in the blackout, in places you were never sent. Radio Understory reads the number afterwards, once, with no joke after it. It is the same number for every player: **1,908**, about nine times Line 9. Nobody makes that comparison aloud, because listeners will.

| Place | Can hold for | Quick | By the lanes | If you are late |
|---|---|---|---|---|
| **The Paper Tiger** | 3:00 | 1:49 | 2:42 | The Choir carries them down the stairs. You carry the band |
| **The rehearsal hall** | 5:30 | 3:49 | 5:52 | Varga's officers bring them down the stairs. You carry the instruments |

- **Fails if:** wrecked. Nothing else can go wrong for you.
- **Bonus:** reach both in time, +5 reputation with everyone you helped.
- **Pays:** 15 reputation each with the Understory, the Brass Choir and the Lowtide, and 5 with the Velvet Table, who sent blankets.
- **Opens:** **Taking the Rubbish Out.**
- **Always play, with nothing over them:** the counting, the lights coming back, and Varga.
- **Police and thieves are in every scene.** An officer holds a rope with a smuggler. Father Grin takes a collection, and gives it away in front of witnesses.
- **The Foreman** tries to record a hundred and forty offences. Varga: "Foreman, go and sit down."

**On paper:** about 5:40 if you know the streets, and 8:15 by the lanes.

**Check in play:** the flight to the singing. If players get lost, let a match flare at the door. Do not add a marker.

## 14. Nana's Fare

**Fare:** Nana Quill. **When:** 04:50, rain, the morning after. **Pay:** nothing. **Target:** 7:00 from pickup.

| Beat | What happens | Purpose |
|---|---|---|
| **Fifteen minutes** | Story pictures. The telephone rings at Last Call. A voice says "You have fifteen minutes", and hangs up. Ozzie loads every part and every cab he can move. Nana leaves the wall of keys and takes one | Somebody warned you. She gave you fifteen seconds once |
| **Pickup** | Nana gets in the back. She has sent out cabs for years, and has never been a passenger in one of hers. Tick asks where to. She does not know what to say | She is small, suddenly |
| **Last call** | She picks up the radio one more time. "This is Last Call Cabs. That was the last call." Then the channel is only hiss | The end of home |
| **The raid** | Lights on every side. The Foreman reads the warrant beautifully. Heat 80. **Checkpoint** | |
| **Eleven cabs** | From every alley at once: eleven cabs painted to look like yours. Radio Understory did say so. For 20 seconds only one police car is sure which one to follow | The city pays Dell back |
| **The Back Stairs** | Nana leans forward. "Left. Up. Mind the washing." She has talked cabs through these streets for forty years, and now she can see them. Every hiding place she names is marked at once | She is the best navigator in the game |
| **The memorial** | She asks for it. Hover. No music, no meter. **Checkpoint** | You have been here before |
| **"I sold them the key"** | A polite man asked for a key by its number, 73, with the codes on its tag. For an inspection, he said. She collects keys. It is what she does. The morning after Line 9 fell, there was a picture of the tram controls in the paper. Her key was still in the door. "I sold them the key. I never asked which door" | The truth, in the words she has been avoiding since mission 8 |
| **Dell** | "Is that why you hired me?" "Yes." Nothing, for a long time. Then: "Seatbelt, Nana" | No forgiveness, and no speech. Dell still drives her |
| **The way down** | The Drop, and the black water. Nobody talks. There is no radio to turn on | The player has to fly her there |
| **Drop-off** | The Lowtide dock. Ozzie has hung up one lamp. Dell: "You'll say it again. Out loud. Not to me." Then they look at the key in her hand. "He wanted two. I only sold him one." "Why?" "He offered too much for the second one. When they offer too much, you keep it." "What does it open?" "I never asked. I'm asking now" | What she has to do in Act 4, and what she can put right |
| **After** | Story pictures: boots in the noodle shop. The roof sign, LAST ALL, on the back of Ozzie's van. Nana by the water with one key in her hand. The wall of keys, with two empty hooks | The end of Act 3. One hook has been empty since the first picture in the game |

**What losing the base means**

| | |
|---|---|
| **You keep** | Every cab, part, colour and mark. Ozzie moved them all |
| **You lose** | The garage in Noodle Heights, until the ending. Police stand outside it, and its hidden door is sealed |
| **You gain** | The dock in the Sump: the same garage, the same screens, much worse light |
| **Free flight** | Starts from the dock |
| **Job offers** | Still come from Nana, on a radio Ozzie made from a lamp. Her channel's adverts stop until Act 4 |
| **Nana** | Speaks carefully, and never says "dear". See [Nana after mission 14](../act-3-script.md#nana-after-mission-14) |

- **Fails if:** caught or wrecked. Nana will not bail out.
- **Bonus:** no crashes, +5 reputation with the Lowtide. She has never been in one of her cabs. Do not dent it.
- **Pays:** 15 reputation with the Lowtide, who are taking you in.
- **Opens:** the garage at the dock, and the last group of Line 9 Records.
- **The memorial and the way down are protected.** From the end of the escape to the dock, only this mission's own lines play. "Evening, Rosie" is off for the whole mission.
- **The key opens the [service spine](../../world/city-map.md#shortcuts-between-layers),** from the Sump to the Halo. Nobody says so in this act. Hask recognises it in Act 4, and he has the code. So the woman who sold the wrong key hands over the right one.
- **Subtitles call the voice on the telephone "Caller".** The game does not say who it was until mission 16.
- **The Drop is Nana's choice,** and the only quick way. Fly it as gently as you like. Nothing is chasing you.

**On paper**

| | Quick | Slow |
|---|---|---|
| The escape | 20 seconds of cover, then Heat 80: 50 seconds, or 25 hidden | Seen again: Heat 90, 60 seconds |
| To the memorial | About 1:05 | About 1:15 |
| The memorial | About 1:10 | The same |
| Down | 1:34 | 2:30, gently |
| Time | About 6:00 | About 8:00 |

**Check in play:** the way down after the confession. A minute and a half of silence is a lot. It should feel like too much.

## What the act adds up to

| | Missions 10 to 14 |
|---|---|
| **Base pay** | 4,700 |
| **At best** | 8,540 |
| **Reputation** | 65 from missions 13 and 14, and 25 in bonuses |
| **Flying and talking** | About 32 minutes if all goes well, and 45 if not |
| **New places** | The Halo, and the garage at the dock |
| **New faces** | Wren, Nobody, Pell, Colm, Bram and Ada. Heard but not seen: Cassian Roe, by parrot |

## Changed after your review

- **The key is number 73.** Forty-one was already Benny's watches.
- **It rains in mission 14,** as it did at the memorial in mission 8.
- **Three hours pass** before the trip home in mission 13, with a fade.
- **Pell's children** had gone back to breakfast when he left.
- **Nana has new everyday lines** after mission 14.
- **The radio goes quiet** between missions 13 and 14.
- **Dell has a reason to drive the spy.** In mission 11 Nana says: "Keep them talking, dear. Find out what they want."
- **The key was asked for by its number, 73.** Nana only learned which door it was from the newspaper, the morning after Line 9 fell.
- **The number is planted early.** Wren reads it out in mission 10, and it is on the torn invoice in the Records.
- **Nothing in the Shade flies except you.** The Choir carries people down the stairs, and Big Lull walks out. Nana asks the cabs hanging there what they can see.
- **Wren brings in Tramline,** which cannot normally be heard that high.
- **Why Nana sold only one key:** he offered too much for the second.
- **1,908 people die in the blackout.** Radio Understory says the number and nothing else about it.
- **Pell learns who is driving,** because he has to write Dell's name on the pass.
- **The blackout is a brownout.** The lamps go out, but some lift is left: "There's enough to hold a car still. Not enough to move one." That is also why Dell's cab, with Gerald under it, still flies.
- **Why the top would not fall** is answered in mission 12. Dell asks what they think they are standing on.
- **Dell gets a quiet scene after the log.** The cab is parked, the logs are on the radio, and Benny calls about Frankie.
- **Wren's empty seat explains the ID.** The gates cannot name her, and an empty seat with somebody in it is what worries them.
- **A banker owned the vault** in mission 5. Nobody says so in mission 11.
- **The log is read at 20:14,** after Tramline begins its minute of silence.
- **The shelter holds** because of the lift regulator you and Big Lull stole in mission 4.
- **The chandelier is explained.** An old woman pays for it before she will leave, and it is the first light to come back.
- **Nana's keys are set up in the opening pictures.** The wall and its empty hook were already planned there. Now the hook is clearly an old one.
- **The key in Nana's hand** opens the service spine. She was asked for two keys, and sold one.
- **Pell comes back for his children** in Act 4.
- **The garage comes back in the ending,** with the C on the sign.

## Agreed ideas

- **The log says it quietly.** Dell learns the truth while hovering, before the alarm, with nothing else playing.
- **The flicker is seen from above** in mission 10. The rich half of the city never notices it.
- **Nobody borrows Marguerite's face** to frighten the florist.
- **Dell lies to protect Hask,** and Nobody lets the lie work.
- **Tick keeps a secret on purpose,** at the end of mission 11.
- **The parrot.** She repeats the council's lunches in Cassian Roe's voice. It is his recipe, so she needs no new one. It is a second exception to one voice for each character.
- **The birdsong is a recording,** and it stops when Ascendant notices you.
- **The linen chute,** a quick way from the Halo to Billboard Gorge. I added it to the map, with three hiding places and the staff bay.
- **Dell counts friends by floor.** All four floors match the map.
- **You fly to the singing** in the blackout, because you cannot see the hall.
- **Varga was told at lunchtime** to stay above floor 350. That is what turns her.
- **Nana's open channel** in mission 13 is why the police find her in mission 14.
- **Eleven painted cabs** come to help. Radio Understory mentions them after mission 9.
- **Dell does not forgive Nana** in mission 14, and does not leave her either.

## Still to write

- **District sheets for the Halo.** Mission 12 has only what it needs: one chute, three hiding places and the staff bay. The rules for private airspace need those sheets too.
- **Two sets of story pictures,** both in mission 14.
- **What the act needs made.** The [asset list](../../production/milestone-1-assets.md) covers Act 1 only.

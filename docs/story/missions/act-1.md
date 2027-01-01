# Act 1 missions

Missions 1 to 4, step by step. The script was approved by the developer on 1 January 2027. Numbers and times are still a first draft. The game reads `content/missions/` and `content/script/`, and this page explains the thinking.

| # | Mission | Teaches | The feeling |
|---|---|---|---|
| 1 | First Fare | Flying, lanes, Heat, hiding | "I can do this" |
| 2 | Smooth Ride | ID, scanner gates, cover | "I got away with it" |
| 3 | The Withdrawal | A full chase, falling, going dark | "I'm good at this" |
| 4 | Heavy Load | Alleys, weight, the assist | "This matters" |

**The thread:** Dell starts out numb and dry. By mission 3 they are enjoying themself, and the Twins notice. Mission 4 takes that away: the lift flickers for four seconds, just as it did on Line 9, and then Varga recognises the voice.

**Hints wait.** Every mission lets you work it out first, and marks a hiding place only after 15 or 20 seconds.

## 1. First Fare

**Fare:** Benny Two-Coats, with forty-one stolen watches. **When:** 18:00, clear. **Pay:** 400. **Target:** 4:00 from pickup.

| Beat | What happens | Purpose |
|---|---|---|
| **Hired** | Story pictures: Nana, a noodle shop, a very quiet interview | Who Dell is, why they still have a cab licence, and why they took the job, in thirty seconds |
| **Empty cab** | Fly from Last Call to Tramway Cross with nobody aboard | Learn to fly with nothing at stake |
| **Pickup** | West platform. Benny is ticking | First laugh |
| **To market** | A patrol shares the lane. Leave the lane and Heat rises. Fly nicely and it falls | Heat, and how to lose it |
| **The stall** | Hover for 6 seconds while Benny sells a watch | A breath |
| **Trouble** | The stallholder recognises his own watch. Heat 40, one patrol. **Checkpoint** | First chase, with one slow opponent |
| **Hide** | Break sight, then hide. The market cab rank is the joke answer: you look like a cab | First escape |
| **Home** | Benny's flat, floor 480. He mentions Line 9 without knowing | The first shadow |

- **Bonus:** Benny's mood at 80 or more, +100. Hard drops cost him triple.
- **ID is switched off,** so there is only one meter to learn.
- **Opens:** free flight, side jobs, ordinary passengers and the first group of Line 9 Records.

**On paper**

| | Careful | Careless |
|---|---|---|
| To market | Heat 0 | Leaves a lane twice and clips a van: Heat 20, Watched. Lawful flying clears it in a second or two |
| Trouble | Heat 40, a pursuit | Heat 40 |
| Hide | Search is 30 seconds, or 15 hidden | Spotted once: Heat 50 by then, the same search again |
| Pay | 400 + 100 + 60 + 40, a tip up to 80, and 100 bonus: **780** at best | About 500, less repairs |

<details>
<summary>Full script</summary>

| Step | When | Who | Line | How |
|---|---|---|---|---|
| stills | start | Nana | You're Dell Marrow. You used to fly trams. | Not unkind |
| stills | start | Dell | I used to do a lot of things. | Dry |
| stills | start | Nana | They took your tram licence. Nobody thought to take the one for cabs. | Practical |
| stills | start | Dell | Nobody else has rung. | Dry, and true |
| stills | start | Nana | I don't ask what my drivers did. I don't ask what my passengers did. You'll find it a very quiet office. | Warm, final |
| to_benny | start | Nana | First fare's at Tramway Cross, west platform. Follow the nice voice and stay in your lane. | On the radio |
| to_benny | start | Tick | Meter running. I am obliged to itemise all charges, including criminal ones. | Prim |
| to_benny | after s:20 | Ozzie | How's she handling? I named the left thruster Margaret. Don't tell the right one. | Cheerful, on the radio |
| to_benny | leaves lane | Tick | That was not a lane. Nobody saw. I saw. | Prim |
| pickup | start | Benny | You the cab? Course you're the cab, it says cab. Go, go, go. Normally! Go normally! | Out of breath |
| pickup | end | Dell | Two coats? | Flat |
| pickup | end | Benny | I get cold. | Ticking faintly |
| to_market | start | Benny | Tangle Market, then home. Floor four-eighty. And no drops, yeah? I've got a thing about heights. | Nervous |
| to_market | after s:8 | Dell | You live four hundred and eighty floors up. | Dry |
| to_market | after s:8 | Benny | I don't look down, do I? | Offended |
| to_market | police near | Tick | Patrol ahead. Remain in lane, at lane speed, and look bored. | Quiet |
| to_market | heat level:1 | Nana | You've picked up a friend, dear. Fly nicely and he'll get tired of you. | Calm |
| to_market | heat clear | Tick | Heat has fallen. I shall mark that as good behaviour. There is no discount. | Prim |
| stall | start | Benny | Two minutes. One minute. Keep the engine on. | Whisper |
| trouble | start | Benny | He's recognised his own watch! Who recognises a watch? | Panic |
| trouble | start | Tick | Heat has increased. Reason: watches, forty-one, stolen. | Reading a list |
| trouble | start | Nana | He can only chase what he can see. Get something big between you, then find somewhere to be ordinary. | Calm |
| hide | start | Ozzie | There's a cab rank under the big scale. Know what looks like a cab? A cab. | Delighted with himself |
| hide | after s:25 | Dell | Sit still, Benny. | Low |
| hide | after s:25 | Benny | I am sitting still. It's the watches. | Whisper, ticking |
| hide | end | Tick | Search abandoned. I have charged him for waiting. | Satisfied |
| to_flat | start | Benny | You're good. You're really good. Where'd they find you? | Impressed |
| to_flat | start | Dell | Bottom of a list. | Dry |
| to_flat | after s:30 | Benny | My cousin used to ride Line 9. Before. | Making conversation |
| to_flat | after s:30 | Dell | Your stop's coming up. | Too quick |
| to_flat | hard drop | Benny | NO DROPS! WE SAID NO DROPS! | Screaming all the way down |
| dropoff | end | Benny | Here. Keep the change. Keep a watch. Keep two. | Fond |
| dropoff | end | Nana | He asked for you again. They don't usually ask for anyone again. | Quietly pleased |
| fail | busted | Nana | Everyone gets one of those. That was yours. | Kind |
| fail | wrecked | Ozzie | Margaret! Oh, Margaret. | Genuinely upset |

</details>

## 2. Smooth Ride

**Fare:** Madame Oriel Vance, wearing the Duchess's necklace. **When:** 21:00, clear. **Pay:** 600. **Target:** 4:30 from pickup.

There is no forced chase. The tension is one gate, one patrol and one very expensive passenger.

| Beat | What happens | Purpose |
|---|---|---|
| **Uptown** | Nana lends Dell a licence in the name of Philip, who has gone away by mission 3. First climb into the Glassline | The view. Give it a quiet minute |
| **A quiet word** | Posy, who carries the trays, comes to the window. She gives Dell the truck times and warns them about the fare. Oriel comes out when she has finished | The first of [the help](../characters-and-story.md#the-help). Shows that they hear everything |
| **Pickup** | A party terrace. Oriel gets in as if leaving the opera. **Checkpoint** | |
| **The lesson** | Tick explains ID. Oriel's jewels double it at gates | The second meter |
| **The gate** | One scanner gate on the way home. Trucks pass through every 12 seconds | Three answers, below |
| **The alarm** | Posy rings first, then the police hear. They open the box. A patrol comes alongside to look | Distance, not speed |
| **The Middles** | Down the ramp. Oriel's accent slips, once | She trusts Dell |
| **Drop-off** | An old lady's flat. This is Marguerite, not named until mission 8. Posy rings, and wants a lift home one night | Two threads to pull later |

- **Bonus:** no crashes at all, +150.
- **Opens:** respray booths, and side jobs for the Velvet Table.

- **Posy gives a fact, not an instruction.** She says when the trucks pass, and the player works out why it matters. Her talk comes before the clock starts, so it costs no time.
- **Check in play:** from the terrace to the gate is only about 600 m, and there is a lot to say on the way. If the talk is still going at the gate, shorten it.

**Three ways past the gate**

| Way | ID | Catch |
|---|---|---|
| **Under a truck** | 0 | Wait for one, and match its speed |
| **Straight through** | +50, so Flagged | A police check: 8 seconds and +30, or run for +20 Heat and a chase |
| **Round it** | 0 | Leaving the lane, +5 Heat if anyone is looking |

**On paper**

| | Careful | Follows the GPS and does as told |
|---|---|---|
| Gate | 0 ID | 50, Flagged |
| Police check | None | 80 |
| Patrol alongside | 2 seconds, 10 ID | 3 seconds, 95 ID. One more camera and she is Made |
| Pay | 600 + 150 + 90 + 60, a tip up to 120, and 150 bonus: **1,170** at best | Much the same if they stay under 100, but it was close |

Doing everything the GPS says nearly loses it. That is the lesson, and nobody has to say it aloud.

<details>
<summary>Full script</summary>

| Step | When | Who | Line | How |
|---|---|---|---|---|
| to_oriel | start | Nana | Uptown job. Your licence stops at floor six hundred, so I've borrowed you a better one. Tonight you're called Philip. | Brisk |
| to_oriel | start | Dell | Who's Philip? | Dry |
| to_oriel | start | Nana | He won't be needing it before Thursday. | Warm |
| to_oriel | start | Nana | Somebody will wave you in at the terrace. Listen to them. Nobody else up there does. | Serious for once |
| to_oriel | enters:glassline | Ozzie | Feel that? Proper lift. It's like flying through butter. Expensive butter. | Wistful |
| to_oriel | after s:60 | Tick | This layer is monitored by scanner gates. They are not interested in you. They are interested in who is behind you. | Prim |
| to_oriel | end | Posy | Evening, Philip. I'm Posy, I do the trays. Nana said you'd look surprised. | Low and quick, at the cab window |
| to_oriel | end | Posy | There's haulers through Sunset gate all night, one every twelve seconds. You didn't hear it from the trays. | Low, eyes on the party |
| to_oriel | end | Posy | That's your lady now. She's thanked every one of us. They only do that when they've taken something. | Fond, stepping back |
| pickup | start | Oriel | Good evening. Do drive as though nothing whatever has happened, and as though it happened to somebody else. | Silk |
| pickup | end | Dell | Has something happened? | Dry |
| pickup | end | Oriel | Not until they open the box, my dear, and they are still making speeches at it. | Pleased |
| brief | start | Tick | There are four hundred and six diamonds in this vehicle. Scanners will find them twice as interesting. | Alarmed, trying not to be |
| brief | start | Oriel | There is a gate on Sunset Lane. Most people simply fly through it, but then most people are not wearing the Duchess's necklace. | Teaching |
| cover | start | Oriel | You see that large, ugly, perfectly wonderful truck? I should like us to admire it from underneath. | Amused |
| cover | gate blocked | Tick | Gate passed. Scanner reports one truck. Well. | Impressed |
| cover | gate seen | Tick | Gate passed. Scanner reports a cab, a woman, and a very large amount of sparkle. | Wincing |
| cover | flagged | Oriel | They only want to look at us. So pull over and be dull, or do not, and be interesting, which I find is always more expensive. | Calm |
| cover | check ok | Foreman | Thank you, driver. Philip. Have a level evening. | Perfectly even |
| alarm | start | Posy | Posy here. Speeches are done, and the Duchess has gone a very funny colour. | Low, on the radio, with a party behind |
| alarm | start | Foreman | All units. An item has been removed from a party on the Glassline. Please look at everyone. | Perfectly even |
| alarm | start | Oriel | Ah. They have opened the box. | Pleased |
| tail | start | Nana | Patrol coming alongside for a look. Don't run, dear. Just don't be next to him. | Calm |
| tail | alongside | Tick | He is reading us. Increase the distance, or decrease the diamonds. | Tight |
| tail | end | Dell | You're enjoying this. | Noticing |
| tail | end | Oriel | My dear, so are you. | Kind |
| any | crash | Oriel | That was a bump. I tip for smoothness. | Cool |
| to_marguerite | start | Dell | This is the Middles. Who buys diamonds in the Middles? | Curious |
| to_marguerite | start | Oriel | Nobody does. But an old lady of eighty-four looks after things for me, and one does not ask what she did before she took up baking. | Lower |
| to_marguerite | after s:15 | Oriel | I was born under all this, you know. Down where it drips. | Accent slipping |
| to_marguerite | after s:15 | Dell | Didn't ask. | Gentle |
| to_marguerite | after s:15 | Oriel | No. That is why I am telling you. | Accent back |
| dropoff | end | Oriel | If anyone should enquire, I was at the opera all evening, and I cried at the end. | Silk |
| dropoff | end | Posy | They've searched the guests, and they've searched the ice swan. Nobody asked us a thing. | On the radio, dry |
| dropoff | end | Dell | What do I owe you? | Meaning it |
| dropoff | end | Posy | A lift home, some night. I live ninety floors straight down, and the lifts don't stop for us. | Light, but tired |
| dropoff | clean | Tick | Never identified. I find I am proud. Please do not itemise that. | Small voice |
| dropoff | end | Dell | It's just driving. | To themself, not convinced |
| fail | busted | Nana | She'll be out by Friday. She always is. You owe me a Philip. | Dry |

</details>

## 3. The Withdrawal

**Fare:** The Lindqvist Twins, five bags and an alarm bell. **When:** 17:30, clear. **Pay:** 800. **Target:** 5:30 from pickup.

| Beat | What happens | Purpose |
|---|---|---|
| **Pickup** | Outside the bank, alarm ringing. Heat starts at 35 | Tension at rest |
| **Quiet stretch** | A patrol follows. 8 seconds of lawful flying loses it | Tempt the player to stay calm |
| **The bag** | It bursts over the traffic, and the alarm bell goes with it, so hiding later can be silent. Heat 60. **Checkpoint** | The chase always happens |
| **Chase** | Tangle Market. Two patrols and one interceptor | Route choice |
| **The chute** | Into the Shade. The compactor opens for 5 seconds and shuts for 3 | Signature moment |
| **Hide** | Pipeworks: steam at the Condenser stack, the dry pipe mouth, or the pump workers' crowd | Going dark, and choosing |
| **Drop-off** | The Paper Tiger, Lantern Row. The Twins count the haul, minus what Anders gave the public. It does not touch your fare | Joke and reward |

**Ways through the market**

| Way | Good for | Catch |
|---|---|---|
| **Rope Walk** | Three corners the interceptor cannot take. Ends at chute 7 | You have to drift |
| **Under the Counter** | The interceptor will not follow at all | Too narrow for the Brick and the Niner |
| **Fishmonger's Fork** | Quickest, to chute 6 | The wrong lamp is a dead end |
| **Over the top** | Wide open and easy to fly | They can all see you |

- **Fails if:** caught, wrecked, the Twins bail out, or you miss the chute three times.
- **Bonus:** catch 10 falling banknotes, +150. They fall where the chase begins, so it costs time.
- **Opens:** the Shade, the rubbish chutes lesson, and side jobs for the Understory.

**On paper**

| | Quick | Slow |
|---|---|---|
| Quiet stretch | Heat 35 to under 20 in 8 seconds | The same |
| Chase | 25 seconds to the chute, Heat 60 | 50 seconds. Pressure +10, Anders +10: Heat 80 |
| Hide | 40-second search, or 20 hidden | 50, or 25 hidden |
| Pay | 800 + 200 + 120 + 80, a tip up to 160, and 150 bonus: **1,510** at best | About 1,000, less repairs |

Even at Heat 80 there are never more than two patrols and one interceptor. Roadblocks are saved for later.

**Check in play:** hide with everything off, as Astrid asks. Tick must not mention the lights.

<details>
<summary>Full script</summary>

| Step | When | Who | Line | How |
|---|---|---|---|---|
| pickup | start | Nana | It's the Twins today. And keep that licence, dear. Philip's gone away. | On the radio, brisk |
| pickup | start | Astrid | Good afternoon. Tangle Market, then down. We are not in a hurry. | Calm, over an alarm bell |
| pickup | start | Anders | WE ARE IN A HURRY. | Shouting, falling in |
| pickup | start | Astrid | We are not in a hurry, because people in a hurry are looked at. | Flat |
| quiet | start | Tick | The meter shows two passengers, five bags and one alarm bell. The bell appears to be in a bag. | Prim |
| quiet | start | Dell | You brought the alarm with you? | Disbelief |
| quiet | start | Anders | It was loud. | Proud. Stress “loud” |
| quiet | heat clear | Astrid | You see, Anders? Boring. It is a kind of armour. | Approving |
| quiet | after s:15 | Anders | This one's not shut properly. | Curious |
| bag | start | Astrid | That was the rent, Anders. | Flat |
| bag | start | Anders | It's still the rent. It's just also outside. | Small |
| bag | start | Tick | The alarm bell has also left us. I can hear it leaving. | Relieved |
| bag | start | Foreman | All units. Please follow the money. | Perfectly even |
| chase | start | Nana | Two patrols and a fast one. The fast one can't turn, so make it turn. | Focused |
| chase | start | Astrid | Under the market there is a rubbish chute. Number seven. It leads to the Shade. | Precise |
| chase | start | Dell | My licence doesn't go below three fifty. | Tense |
| chase | start | Astrid | Your licence belongs to Philip. | Flat |
| chase | after s:20 | Anders | I'm helping! | Over a bang |
| chase | after s:20 | Tick | He is not helping. I have added a surcharge for the help. | Prim |
| chase | missed chute | Astrid | That was the chute. Behind us. Now. | Flat |
| chute | start | Ozzie | Compactor's on a timer! Open for five, shut for three! Don't be there for the three! | Shouting over static |
| chute | start | Anders | I've changed my mind about the chute. | High |
| chute | end | Tick | Altitude limiter exceeded. Altitude limiter broken. Altitude limiter is gone. | Three stages of grief |
| hide | start | Astrid | Now turn everything off. The lights, the engine, my brother. | Whisper |
| hide | after s:12 | Anders | How long do we | Whisper, cut off |
| hide | after s:12 | Astrid | Shh. | Barely a sound |
| hide | crowd | Dell | Two hundred people just looked at us and went back to their sandwiches. | Whisper |
| hide | end | Dell | They went right past. | Breathless, nearly laughing |
| hide | end | Astrid | You are smiling. I can see it in the mirror. | Observing |
| to_club | start | Anders | You ever do this before? | Friendly |
| to_club | start | Dell | I flew trams. | After a pause |
| to_club | start | Anders | Must've been boring. | Friendly |
| to_club | start | Dell | It was the best job in the world. | Quiet |
| dropoff | end | Astrid | Fifty-five thousand, less the nine thousand my brother gave to the public. Your fare is not affected. | Counting |
| dropoff | end | Anders | They looked so happy, though. | Sincere |
| dropoff | end | Astrid | You may call us again. I do not say that. Write it down. | Flat, warm underneath |
| bonus | collect | Tick | Recovered: one banknote. Damp. | Prim |
| fail | busted | Astrid | We were never here. You have never met us. Anders, stop waving. | Flat |
| fail | chute missed | Nana | Three times past a hole that size. Come home and have some soup. | Kind |

</details>

## 4. Heavy Load

**Fare:** Big Lull. **Cargo:** a lift regulator from Ascendant's cupboard. **When:** 23:00. **Pay:** 800. **Target:** 4:30 from pickup.

A shelter in the Shade has begun to sag. Big Lull is fixing it the only way he knows.

| Beat | What happens | Purpose |
|---|---|---|
| **Pickup** | The Paper Tiger. The cab sinks when he sits down | Feel the weight before it matters |
| **To rehearsal** | Fly smoothly for 20 seconds and he sings without noticing | Who he really is |
| **Loading** | 8 seconds at the rehearsal hall, while the machine goes in | |
| **The flicker** | 250 metres on, lift falls to a fifth for 4 seconds. The cab drops. It cannot hurt you | The whole story, in four seconds |
| **The voice** | The machine has a tracker. Varga calls on the radio, and Dell answers. Nana orders the radio off, so from here Varga uses a patrol's loudhailer. At 15 seconds into the chase a patrol is sent close, and at 25 Varga speaks from it. **This line and Dell's reply always play,** because nothing else in the script says how many people died. If you have shaken every patrol, it echoes through the alleys from the nearest one, and the chase does not end until both lines are done. **Checkpoint** | "I know that voice" |
| **Chase** | 25 seconds, heavy, in alleys. Two patrols, one interceptor. Lull can shove one away | Corners and the assist |
| **Hide** | Lull sits on the tracker, and it stops. Then the crowd outside the rehearsal, the Organ, or steam | Why hiding can work at all |
| **Drop-off** | The shelter stops creaking | A good deed, badly done |

- **Bonus:** 45 seconds of smooth flying in a row, so he finishes his song, +150.
- **Opens:** the second group of Line 9 Records, and side jobs for the Brass Choir.
- **Searchlights.** It is night in the Shade, so the patrols have their [searchlights](../../gameplay/traffic-police-and-gps.md#searchlights) on. This is the first time the player meets them, and Big Lull explains the one thing worth knowing: you see the beam before it sees you.
- **Check in play:** lose every patrol before 25 seconds. Varga's line must still be heard, and must not talk over Lull.
- **The flicker is linked to Line 9 here, not on the radio.** Dell says that four seconds is all it took last time, and tells Lull what the report says. Nobody says yet that the lift was to blame.
- **Lull's secret is his solo.** The Choir knows he sings with them. It does not know he can carry a tune alone.

**On paper**

| | Quick | Slow |
|---|---|---|
| Tracker | Heat 60 | Heat 60 |
| Chase | About 32 seconds with Varga's line, Heat 60 or 70 | 40 seconds, Heat 70 |
| Hide | 40-second search, or 20 hidden | The same |
| Pay | 800 + 200 + 120 + 80, a tip up to 160, and 150 bonus: **1,510** at best | About 1,000, less repairs |

<details>
<summary>Full script</summary>

| Step | When | Who | Line | How |
|---|---|---|---|---|
| pickup | start | Big Lull | You are the one the twins like. | Deep, slow |
| pickup | start | Dell | I'm the one they paid. | Dry |
| pickup | end | Tick | Please inform the passenger that the suspension is a shared resource. | Strained |
| to_hall | start | Big Lull | We collect a machine from my rehearsal. We take it to the shelter. Nobody is hurt. It is a good day. | Content |
| to_hall | smooth:20 | Big Lull | Low, slow, over the city, only the lamps know me. | Singing softly, unaware of it |
| to_hall | smooth:20 | Dell | That's a good voice. | Surprised |
| to_hall | smooth:20 | Big Lull | You will tell nobody. The Choir believes I only hum. | Instantly serious |
| load | start | Dell | That's a lift regulator. That holds up a building. | Alarmed |
| load | start | Big Lull | Ascendant keeps twenty in a cupboard. The shelter has none, and it has begun to sag. | Reasonable |
| load | end | Tick | Cargo weight recorded as considerable. Origin recorded as a cupboard. | Prim |
| flicker | start | Dell | Lift's gone. Lift's gone. Hold on. | Not joking, suddenly very fast |
| flicker | end | Dell | Four seconds. | Very quiet |
| flicker | end | Big Lull | It does this now. Every week, a little longer. | Low |
| flicker | end | Dell | Four seconds. That's all it took, last time. | To themself |
| tracker | start | Tick | The machine is transmitting. I believe it is telling on us. | Whisper |
| tracker | start | Varga | Cab on the Shade line, this is Inspector Varga. You are carrying stolen lift equipment. Put it down gently. | Calm, tired |
| tracker | start | Dell | It's for a shelter. | Before they can stop themself |
| tracker | start | Varga | I know that voice. Marrow. | A long pause in the middle |
| tracker | start | Nana | Radio off, Dell. Radio off now. | Sharp for the first time |
| chase | start | Big Lull | They have their lamps on. Good. You will see the light before it sees you. | Reassuring |
| chase | start | Big Lull | Bring one beside us. I will move him. | Helpful |
| chase | assist | Big Lull | Excuse me. | Polite, then a crunch |
| chase | after s:25 | Varga | Two hundred and twelve people, Marrow, and you are flying again. | Over a patrol’s loudhailer. Cold |
| chase | after s:25 | Dell | Somebody has to. | Through their teeth. Nobody hears but Lull |
| hide | start | Tick | The transmitter has stopped. It has been sat on. | Relieved |
| hide | start | Big Lull | Now, the crowd. They came to hear the Choir. They will not tell. | Soft |
| hide | end | Tick | Search abandoned. The suspension would like it noted that it helped. | Strained |
| to_shelter | start | Big Lull | The Inspector knows you. | Careful |
| to_shelter | start | Dell | She wrote the report on Line 9. It says I dropped it. | Flat |
| to_shelter | start | Big Lull | Was it true? | Gentle |
| to_shelter | start | Dell | I used to be sure it was. | Quiet |
| dropoff | end | Big Lull | Listen. It has stopped creaking. | Moved |
| dropoff | end | Tick | I appear to have recorded no charge for the cargo. A fault, I expect. | Embarrassed |
| dropoff | end | Nana | Come home. I'll put the kettle on. We'll not talk about it. | Careful |
| bonus | song done | Big Lull | Now you have heard all of it. Four people have heard all of it. | Shy |
| fail | busted | Varga | Go home, Marrow. Next time I won't be the one who comes. | Tired |
| fail | wrecked | Big Lull | I can walk. I will carry it. | Patient |

</details>

## Still to decide by playing

- **Mission 1's second journey** may be long for a first lesson. If so, move Benny's pickup nearer.
- **The truck gap in mission 2** is 12 seconds. Too long is boring, too short makes the choice for you.
- **The flicker** should frighten people once, not make them put the controller down.

## The rest of the script

Radio news after each mission, GPS lines, Tick's everyday remarks, police radio and the shot list for mission 1's story pictures are in the [Act 1 script](../act-1-script/README.md).

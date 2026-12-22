# 22 Act 1 script: radio and everyday lines

Everything said in Act 1 outside the missions and side jobs. Second draft: 554 lines, in `content/script/`. Nothing has been read aloud yet, and that is the test: [step 1.5](17-build-guide.md#phase-1-story-and-world) is finished when you laugh in the right places.

**To review it,** use the script review page, kept in `review-site/script/`. After changing any line, run `python3 review-site/script/build.py` and publish the page again. Notes stay with their lines.

| File | What is in it | Lines |
|---|---|---|
| `radio.csv` | Six stations: hosts, news, traffic and adverts | 122 |
| `common.csv` | Tick, the Foreman, Nana, Ozzie, Dell, and Act 1 fares and Posy in side jobs | 190 |
| `passengers.csv` | The eight ordinary passengers | 40 |
| `gps.csv` | Five GPS voices, 19 lines each | 95 |
| `gps_numbers.csv` | Floors and distances, said by every GPS voice | 107, recorded five times |

`step` is the part of the game the line belongs to, and `trigger` is what sets it off. Stations, advertisers and how breaks work are in `content/radio.json`.

## Who may speak, and when

First draft, not tested. The numbers are in `content/tuning.json` under `dialogue`.

- **One voice at a time.** From most to least important: story lines, GPS directions, police orders, the passenger, Tick, Dell to themself, the radio. A more important line waits for the current one to finish, and pushes back the rest. A remark that has waited 3 seconds is dropped.
- **Tick** speaks at most every 6 seconds, and at most every 20 seconds about the same thing. The meter still shows every offence.
- **Passengers** remark at most every 12 seconds, and the Foreman at most every 15.
- **Tick never mentions the lights while you are hiding:** in a hiding place, gone dark, or while police are searching. The offence still counts as in the [rules](13-systems-reference.md#headlights).
- **Lines for a split-second moment,** such as a crash, drop or near miss, are kept to about 8 words for Madame Oriel, so they end before the moment has passed.
- **Nothing repeats** until every other line for that moment has been heard.
- **To settle with two players:** whose lines are heard when both cabs have something to say. That waits for milestone 2.

## Running jokes and clues

| Thread | Where it turns up |
|---|---|
| **"Under four seconds"** | Ledger FM calls the flicker minor. Uncle Bao stops joking about it. Radio Understory says it was three seconds last week. It matches the four seconds in the [Line 9 Records](07-exploration-and-progress.md#line-9-records) |
| **Line 9** | Tramline goes quiet at fourteen minutes past eight each evening, the minute the clock at Tramway Cross stopped, and never plays the song about falling |
| **Rosie** | New: Line 9's tram had a name. The Tramline host says it, and Dell says it at the memorial. Nobody connects the two aloud |
| **Ascendant is nervous** | The Needle blinks, and all the staff leave early at once |
| **Mrs. Okafor's soup** | Uncle Bao fears her too |
| **Searchlights** | Radio Understory, the Foreman and Ozzie each explain them in their own way |

**The searchlight lines work only when the lights are on:** in fog, rain, or at night in the Shade. The [rules are here](14-traffic-police-and-gps.md#searchlights).

## How they talk

Several characters are dry and formal, so each has their own habits. Keep to these when writing more.

| Character | Sentences | Habit |
|---|---|---|
| **Tick** | Short, like items on a bill | Counts, records and charges for things |
| **Astrid** | Short and exact | Corrects people. Never jokes on purpose |
| **Madame Oriel** | Long and winding in conversation, with a sting at the end. Short when something happens | "My dear", manners, and other people's jewellery |
| **Big Lull** | Very short and simple | States kind things as facts |
| **Posy** | Quick and plain, two or three facts at a time | Judges people by how they treat the staff |
| **The Foreman** | Polite announcements | Thanks people for things they have not done |

**No asterisks or other marks in lines,** because they would show in subtitles and be read out by voice tools. Emphasis goes in the direction, as in: Stress “other”.

## Radio

A break plays three or four of the 66 short pieces of news, traffic and adverts, and lasts 15 to 30 seconds. They average 16 words, which is about 6 seconds each. The three bulletins about the flicker can be replayed in the garage.

- **Traffic** is read by Ledger FM in the Glassline, Tramline in the Middles and Radio Understory in the Shade.
- **Adstream only plays adverts,** so its station name is the only line it needs.
- **The minute's silence** plays at 20:14 game time if Tramline is on, once an evening. It waits for a chase or conversation to end, and is skipped if that takes more than a minute. Then 10 seconds of silence before the music returns.
- **The old lady with the biscuit tin** is Marguerite. She is not named until mission 8, and her side job after it mentions her baking.
- **Radio Understory has no adverts.** It is a pirate station.
- **Adverts are all first stage.** They turn darker from Act 2.

<details>
<summary>Station idents and hosts, 56 lines</summary>

| Who | When | Line | How |
|---|---|---|---|
| Ledger News | always | Ledger FM. If it moves, we price it. | Smooth |
| Ledger News | any | Lift futures are up. Everything else is held up by them. | Smooth, rising panic |
| Ledger News | any | Shares in umbrellas have fallen, slowly, and then all at once. | Smooth |
| Ledger News | any | A correction. The market is not falling. The market is descending in an orderly way. | Too quick |
| Ledger News | any | Glass is up nine points. Look outside and you can see it. | Pleased with that |
| Ledger News | night | Overnight trading is calm. I repeat, calm. Who said that? | Whisper, then smooth |
| Ledger News | any | Our analyst says do not panic. Our analyst has left the building. | Smooth |
| Ledger News | morning | Good morning. Coffee is up. So, briefly, are you. | Bright |
| Ledger News | after chase | A police pursuit has delayed four thousand workers. The cost is being passed to them. | Smooth |
| Ledger News | any | The gap between rich and poor is now three hundred and ten floors. That is up four. | Reading a number |
| Ledger News | any | This hour is brought to you by the next hour, which has already been sold. | Smooth |
| Adstream | always | Adstream. You were listening to an advert. This is another one. | Bright, clipped |
| Uncle Bao | always | Noodle Heights 88! You're listening! Good! Don't stop! | Shouting happily |
| Uncle Bao | any | Caller says my sauce is too salty. Caller, your life is not salty enough. | Outraged. Stress “life” |
| Uncle Bao | any | This next song is for my wife, who is standing right here, telling me what song it is. | Lowering his voice |
| Uncle Bao | any | You're on the air! No? You're breathing on the air. Next! | Fast |
| Uncle Bao | any | Somebody left a tram seat outside my shop. I am not angry. I am sitting in it. | Content |
| Uncle Bao | any | A man rang to complain about the last man who rang to complain. I have put them through to each other. | Delighted |
| Uncle Bao | morning | Good morning, Middles! That bright thing is the sun. You have six minutes. Go! | Urgent |
| Uncle Bao | night | If you're up this late, you're working, or you're in trouble. Either way, eat something. | Kind |
| Uncle Bao | rain | It's raining grey again. Bring in your washing. It's not washing any more. | Sympathetic |
| Uncle Bao | after chase | Did you see that cab? My customers saw it! It went through somebody's lunch! | Thrilled. Stress “lunch” |
| Uncle Bao | after chase | Whoever is driving that cab, you owe Mrs. Okafor a window. She's not angry. She's worse. | Warning a friend |
| Tramline Host | always | This is Tramline. Please stand clear of the music. | Kind, station loudspeaker |
| Tramline Host | any | The next song is running four minutes late. We apologise to anyone waiting to dance. | Kind |
| Tramline Host | any | Line 6 is on time. I've been told to say it again, because nobody believed me. Line 6 is on time. | Quiet wonder |
| Tramline Host | any | A dedication, from platform two to platform three. She says you dropped a glove. She says it wasn't an accident. | Smiling |
| Tramline Host | any | If you see an umbrella, it is lost. If you see a man looking for one, be gentle. | Kind |
| Tramline Host | any | We don't play that song about falling. People ask. We just don't. | Softly |
| Tramline Host | morning | Good morning. Mind the gap. It's bigger than it was, but so are you. | Kind |
| Tramline Host | night | The last tram has gone. If you missed it, stay with me. I'm not going anywhere either. | Close to the microphone |
| Tramline Host | clock: 20: 14 | It's fourteen minutes past eight. We'll take a minute now, for Line 9. | Simply. Then silence |
| Tramline Host | after chase | A cab has crossed Line 4 without a ticket. Line 4 has forgiven it. | Dry |
| Tramline Host | any | Every tram has a number and a name. The names are only for the drivers. Line 9 was called Rosie. | Not to anyone in particular |
| Dj Moth | always | Lantern Bass. Shh. | Whisper |
| Dj Moth | any | Close your eyes. Not you, driver. | Whisper |
| Dj Moth | any | This one has no words. Neither do I, really. | Whisper |
| Dj Moth | any | If your walls are shaking, that's me. If they're leaning, that's not me. Leave. | Whisper |
| Dj Moth | any | Somebody asked for something slower. I gave them something lower. | Whisper |
| Dj Moth | any | You can't see the ceiling in here. There isn't one. It's just other people's floors. | Whisper |
| Dj Moth | night | It's always night down here. I like to think it's the same one. | Whisper |
| Dj Moth | rain | Listen. That's not the track. That's the rain. I left it in. | Whisper |
| Dj Moth | fog | Nobody can see you tonight. Dance like it. | Whisper |
| Dj Moth | after chase | I heard sirens in that last one. They were in key. | Whisper, pleased |
| Dj Moth | any | I used to shout. Nobody heard me. Then I stopped. | Whisper |
| Understory Host | always | Radio Understory. This broadcast is not happening. | Low, amused, through static |
| Understory Host | any | Auntie says the soup is on at the usual place. Auntie has never made soup in her life. | Meaningful |
| Understory Host | any | To the gentleman with the blue crate. Left. No, your other left. | Patient. Stress “other” |
| Understory Host | any | The cat is out, the kettle is warm, and Tuesday is cancelled. You know who you are. | Meaningful |
| Understory Host | any | If you hear knocking on the pipes, that's either family or plumbing. Knock back twice. Plumbing won't. | Dry |
| Understory Host | any | Somebody's selling lift parts by the clinic. They're good parts. Don't ask what's stopped working. | Lower |
| Understory Host | fog | Thick down there tonight. Lovely weather for a walk nobody took. | Pleased |
| Understory Host | night | Patrols have their lamps on. You can see them from here. Isn't that thoughtful? | Amused |
| Understory Host | after chase | To the cab that just came through in such a hurry. Welcome. Wipe your feet. | Warm |
| Understory Host | any | This one's for my uncle, who isn't in prison. He asked me to be very clear about that. | Careful |
| Understory Host | any | People ask why we live down here. We ask who they think is holding them up. | Not joking |

</details>

<details>
<summary>News after missions 1 to 4, 12 lines</summary>

| Who | When | Line | How |
|---|---|---|---|
| Ledger News | after: M01 | Forty-one watches were stolen in the Middles this evening. Punctuality stocks fell sharply. | Smooth |
| Ledger News | after: M02 | A necklace worth nine million was borrowed without permission from a party on the Glassline. Insurers have asked everyone to look sad. | Smooth |
| Ledger News | after: M03 | Armed robbers took five bags of cash from Middles Mutual today, and gave one to the public. Economists have called the second part worrying. | Shocked by the second part |
| Ledger News | after: M04 | Ascendant Lift reports a minor flicker in the Shade lasting under four seconds. No customers were affected. A maintenance part was also stolen, by customers. | Reading a statement |
| Uncle Bao | after: M01 | A man in two coats ran through Tangle Market, and he was ticking! If you've lost a watch, check a man in two coats! | Laughing |
| Uncle Bao | after: M02 | Rich lady's lost her necklace. Everyone's looking uptown. Funny how nobody looks at the nice old ladies downtown, eh? | Knowing something |
| Uncle Bao | after: M03 | It rained money on Tangle Market today! Real money! I've had forty calls and nobody, nobody, caught any. You're all liars and I love you. | Delighted. Stress “nobody” |
| Uncle Bao | after: M04 | My cousin in the Shade says the lights went, and the floor went, and then it all came back. Four seconds. Four seconds is not a flicker. Ask anyone who was on a tram. | The joke leaving his voice |
| Understory Host | after: M01 | A man with two coats has got home safely. Forty-one friends of his are for sale. Ask the time and somebody will tell you the price. | Meaningful |
| Understory Host | after: M02 | The lady went to the opera, the opera was lovely, and an old lady has put it in a biscuit tin. Not the old lady with the cabs. A quieter one. No more on that. | Amused |
| Understory Host | after: M03 | Two of the family came down the chute today with a new driver. The driver is good. The driver used to fly something bigger. Be kind about it. | Lower, sincere |
| Understory Host | after: M04 | The shelter has stopped creaking. The Choir says it was nobody. Count your flickers, family. Write them down. Four seconds this week. It was three last week. | No jokes at all |

</details>

<details>
<summary>Traffic, 36 lines</summary>

| Who | When | Line | How |
|---|---|---|---|
| Ledger News | roadblock: ledger row | Police have closed the lanes at Ledger Row. If you are the reason, please move along. | Brisk |
| Ledger News | jam: ledger row | Ledger Row is slow in both directions. The cash hauler is in no hurry. It never is. | Brisk |
| Ledger News | fog: ledger row | Low cloud at Ledger Row. You cannot see the bottom. You rarely can. | Dry |
| Ledger News | your chase: ledger row | A cab was chased through Ledger Row a moment ago. Witnesses priced the damage at six thousand. | Brisk |
| Ledger News | roadblock: billboard gorge | A roadblock at Billboard Gorge. It is the one that is not an advert. | Brisk |
| Ledger News | jam: billboard gorge | Long delays at Billboard Gorge, where drivers are stopping to finish the story. | Brisk |
| Ledger News | fog: billboard gorge | Mist at the Gorge. The adverts are glowing through it, and are said to look honest. | Dry |
| Ledger News | your chase: billboard gorge | A taxi has flown through a toothpaste advert at speed. The advert is unharmed. | Brisk |
| Ledger News | roadblock: ascendant plaza | Ascendant Plaza is closed to traffic. Ascendant thanks you for turning round. | Careful |
| Ledger News | jam: ascendant plaza | Queues at Ascendant Plaza. Staff are leaving early. All of them, at once. No reason was given. | Slowing down as it sinks in |
| Ledger News | fog: ascendant plaza | Fog at Ascendant Plaza. Only the light on the Needle is showing. It does seem to be blinking. | Uneasy |
| Ledger News | your chase: ascendant plaza | Police pursued a cab past Ascendant Plaza. Security have asked us not to say how close it got. | Brisk |
| Tramline Host | roadblock: noodle heights | Police have closed the lanes by the Ladle. Soup is unaffected. | Kind |
| Tramline Host | jam: noodle heights | Noodle Heights is slow this evening. It's dinner. Everyone's there, so it can't be bad. | Kind |
| Tramline Host | fog: noodle heights | Steam across Noodle Heights. That's not weather. That's dumplings. | Kind |
| Tramline Host | your chase: noodle heights | A cab and a patrol have gone through somebody's laundry at Noodle Heights. Both now have sheets. | Dry |
| Tramline Host | roadblock: tangle market | Tangle Market is closed by police. The shopkeepers are selling to the police. | Dry |
| Tramline Host | jam: tangle market | A melon hauler has shed its load at Tangle Market. Please drive around the melons. Please don't race for them. | Kind |
| Tramline Host | fog: tangle market | Fog at Tangle Market. Follow the lamps. If the lamps move, that's a fishmonger. | Kind |
| Tramline Host | your chase: tangle market | We've had a report of a cab going under Tangle Market. There is no under. We've checked. | Puzzled. Stress “under” |
| Tramline Host | roadblock: tramway cross | There's a roadblock at Tramway Cross. Trams are running. Trams always run. | Firm, gentle |
| Tramline Host | jam: tramway cross | Five lines are on time at Tramway Cross, and one is being discussed. | Dry |
| Tramline Host | fog: tramway cross | Mist at Tramway Cross. You'll hear the trams first. Give them room. | Kind |
| Tramline Host | your chase: tramway cross | A cab has flown between two trams at Tramway Cross. Our drivers would like to say, well flown. And never again. | Admiring despite themself |
| Understory Host | roadblock: pipeworks | The plumbers are at the Pipeworks. The other plumbers. Go round by the drain. | Dry |
| Understory Host | jam: pipeworks | Shift change at the Pipeworks. Two hundred people and one door. Wave to them. | Warm |
| Understory Host | fog: pipeworks | The Heart's blowing steam. Can't see a hand in front of your face, or who it belongs to. | Pleased |
| Understory Host | your chase: pipeworks | Somebody's just raced the law through the Big Pipe. The Big Pipe won. | Admiring |
| Understory Host | roadblock: lantern row | Uniforms on Lantern Row. If you're in the club, stay in the club. | Lower |
| Understory Host | jam: lantern row | Lantern Row's packed. Moth's on. You can hear it. You can't hear Moth. | Dry |
| Understory Host | fog: lantern row | Fog on Lantern Row. All the lamps have gone soft. Follow the tiger's tail. | Warm |
| Understory Host | your chase: lantern row | A cab went under the tiger, and the law went into the tiger. The tiger is fine. | Delighted |
| Understory Host | roadblock: slant | They've blocked the way to the Slant. Nobody's told them it moves. | Dry |
| Understory Host | jam: slant | Slow by the Slant tonight. They're measuring it again. Down another hand's width. | Quiet |
| Understory Host | fog: slant | Can't see the Slant from here. You can hear it, though. Give it some room. | Quiet |
| Understory Host | your chase: slant | Somebody flew through the ballroom. On a Thursday. There was a waltz on. | Scandalised. Stress “Thursday” |

</details>

<details>
<summary>Adverts, 18 lines</summary>

| Who | When | Line | How |
|---|---|---|---|
| Advert: Ascendant | stage: 1 | Ascendant Lift. Holding you up since 2078. Go on. Look down. That's us. | Warm, corporate |
| Advert: Ascendant | stage: 1 | What's keeping you in the air right now? Trust. And Ascendant. Mostly Ascendant. | Warm, corporate |
| Advert: Halo Heights | stage: 1 | Sunlight. Remember it? Now by the hour, at Halo Heights Homes. Shade extra. | Breathless, luxurious |
| Advert: Halo Heights | stage: 1 | Halo Heights. Wake to birdsong. The birds are recorded. The feeling is real. | Breathless, luxurious |
| Advert: Gleam | stage: 1 | Gleam toothpaste. Three smiles, thirty floors high. One of them is a wall. Drive carefully. | Dazzling, then very fast |
| Advert: Gleam | stage: 1 | Nine in ten dentists use Gleam. We are looking for the tenth. | Dazzling, slightly threatening |
| Advert: Lather Light | stage: 1 | Lather and Light. The soap that watches over you. Not literally. It is only a loop. | Soft, then defensive |
| Advert: Lather Light | stage: 1 | Feeling grey? That's the rain. Lather and Light. | Soft |
| Advert: Soft Landing | stage: 1 | Soft Landing Insurance. Because it's a long way down, and we've done the maths. | Gentle |
| Advert: Soft Landing | stage: 1 | Did you fall, or were you pushed? Soft Landing pays for one of those. | Gentle |
| Advert: Upward Academy | stage: 1 | Upward Academy. Learn to speak, dress and breathe like someone from floor nine hundred. | Crisp |
| Advert: Upward Academy | stage: 1 | Our graduates have risen an average of eleven floors. Some by lift. | Crisp |
| Uncle Bao | stage: 1 | Uncle Bao's Noodles! Hot! Wet! Mostly noodles! | Shouting, in love with it |
| Uncle Bao | stage: 1 | Hungry? Uncle Bao's. Not hungry? Uncle Bao's. You will be. | A promise |
| Nana | stage: 1 | Last Call Cabs. We don't ask. Please don't tell. | Warm |
| Nana | stage: 1 | Last Call Cabs. Any hour, any floor, any reason. Cash. | Warm, final |
| Foreman | stage: 1 | This is the Plumb Airspace Constabulary. See something? Say something. See nothing? Say that too. | Perfectly even |
| Foreman | stage: 1 | The Constabulary reminds you that lanes are there for your safety, and ours, and the lanes'. | Perfectly even |

</details>

## Tick, Dell and the office

<details>
<summary>Tick on Heat and ID, 51 lines</summary>

| Who | When | Line | How |
|---|---|---|---|
| Tick | leave lane | You have left the lane. The lane noticed. | Prim |
| Tick | leave lane | That was somebody's view. | Flat |
| Tick | leave lane | Departure from designated lane. Witnessed. How embarrassing. | Prim |
| Tick | leave lane | I have written "scenic route". Nobody will believe it. | Prim |
| Tick | leave lane | The lane was over there. It was very easy to see. | Hurt |
| Tick | speeding | You are exceeding the limit. So is my anxiety. | Tight |
| Tick | speeding | Speeding is charged by the second. I am counting quickly. | Quick |
| Tick | speeding | There is a number on that sign. It was a suggestion to other people, evidently. | Dry |
| Tick | against traffic | Everyone is going the other way. I believe it is us. | Alarmed |
| Tick | against traffic | You are now the wrong way round. Please be the right way round. | Alarmed |
| Tick | against traffic | I should like to be switched off for this part. | Small voice |
| Tick | hit vehicle | Contact with another vehicle. They have photographs. I have regrets. | Prim |
| Tick | hit vehicle | That was one vehicle. It is now two smaller ones. | Flat |
| Tick | hit vehicle | I shall list that as "parking". | Dry |
| Tick | hit vehicle | He is waving. No. That is not a wave. | Observing |
| Tick | hit vehicle | Collision recorded. Dignity not found. | Prim |
| Tick | hit property | You have damaged a building. The building was there first. | Prim |
| Tick | hit property | One building, slightly less of it. | Itemising |
| Tick | hit property | That wall has stood for eighty years. Until recently. | Mournful |
| Tick | restricted airspace | This is private air. Apparently one can own it. | Disapproving |
| Tick | restricted airspace | We are trespassing. Upwards. | Prim |
| Tick | restricted airspace | A sign said no. I read it aloud. Nobody asked. | Hurt |
| Tick | ignore stop | He asked us to stop. I would have stopped. | Prim |
| Tick | ignore stop | Failure to stop. Followed by continued failure to stop. | Itemising |
| Tick | ignore stop | That was an order. I do love an order. | Wistful |
| Tick | hit police | That was a police vehicle. I am going to lie down. | Faint |
| Tick | hit police | Assault on a patrol. There is no box for that. I am drawing a box. | Shaken |
| Tick | hit police | He started it. I will say he started it. | Loyal, for the first time |
| Tick | no lights | Your lights are off. I mention it because I cannot see either. | Tight |
| Tick | no lights | Flying without lights. I have written it down. In the dark. | Prim |
| Tick | gate | Scanner gate passed. It has seen who is in the back. | Quiet |
| Tick | gate | The gate took a picture. Not your passenger's best side. | Prim |
| Tick | gate | One gate, no cover. Behind a truck, nobody would have known. | Pained |
| Tick | drone | The small one is reading us. Do go behind something. | Tight |
| Tick | drone | Drone overhead. It is making notes. I know the look. | Suspicious |
| Tick | drone | It can see warm things. We are a warm thing. | Whisper |
| Tick | camera | Street camera. I smiled. You did not. | Prim |
| Tick | camera | We are on somebody's screen. | Uneasy |
| Tick | camera | A camera. I should have combed something. | Prim |
| Tick | police alongside | He is beside us and he is looking in. | Whisper |
| Tick | police alongside | Distance, please. Any amount of distance. | Tight |
| Tick | police alongside | He is comparing her with a poster. Or him. Move. | Tight |
| Tick | tip off | A bystander has made a telephone call. They pointed at us during it. | Prim |
| Tick | tip off | Somebody recognised our passenger. They seemed thrilled. | Dry |
| Tick | tip off | That was a messy pickup. People do talk. | Disapproving |
| Tick | flagged | They would like us to pull over. Eight seconds of being dull, or many minutes of being interesting. | Offering a menu |
| Tick | flagged | A police check. I have our documents. Some of them are ours. | Nervous |
| Tick | flagged | We are being asked to stop. It is phrased politely. That is how you know. | Low |
| Tick | made | They know who it is. Everyone knows who it is. I suggest speed. | Alarmed |
| Tick | made | The poster is finished. It is a very good likeness. | Dread |
| Tick | made | Identification complete. I have turned the meter to its brave setting. | Trembling |

</details>

<details>
<summary>Tick and Dell in the cab, 27 lines</summary>

| Who | When | Line | How |
|---|---|---|---|
| Tick | health: 75 | Scratched. I am calling it character. | Prim |
| Tick | health: 50 | Something has fallen off. I do not think it was important. I hope it was not important. | Listening |
| Tick | health: 25 | There is a draught where the door was. | Flat |
| Tick | health: 10 | We are on fire. I am told this is itemised separately. | Very calm |
| Tick | near miss | That was close. I have charged it as entertainment. | Breathless |
| Tick | near miss | I saw his face. | Faint. Stress “face” |
| Tick | near miss | A hand's width. I measured. | Shaken |
| Tick | hard drop | Altitude: less. Altitude: less. Altitude: | Rising |
| Tick | hard drop | I have never liked this button. | Falling |
| Tick | paid | Payment received. I have deducted nothing. I am unwell. | Suspicious of himself |
| Tick | paid | Fare complete. Crimes: several. Tip: acceptable. | Prim |
| Tick | paid | That is a good fare. I may frame the receipt. | Pleased |
| Tick | clean ride | Never identified. Never scratched. Who are you? | Awed. Stress “are” |
| Tick | burned | This cab is known to the police now. Paint would help. Paint always helps. | Gentle |
| Tick | light off | Roof light off. No fare, no charge. I shall simply watch. | At peace |
| Tick | light on | Roof light on. Open for business, and for whatever this is. | Prim |
| Dell | free flight | Nobody in the back. Nobody to ask about it. | To themself |
| Dell | free flight | Used to do this with four hundred people and a timetable. | To themself |
| Dell | near miss | Fine. That was fine. | Not entirely fine |
| Dell | hard drop | Come on. Come on. Catch. | Through their teeth |
| Dell | health: 25 | Hold together. I'll buy you something nice. | To the cab |
| Dell | escaped | Still got it. | Surprised to have said it aloud |
| Dell | memorial | I know. I know. I'm only passing. | Very quiet |
| Dell | memorial | Evening, Rosie. | Very quiet |
| Dell | high view | Can't see the bottom from up here. Suppose that's the idea. | Dry |
| Dell | shade first | It's not dark, exactly. It's just that nobody's paid for the light. | Dry |
| Dell | fog | If I can't see them, they can't see me. That's how it works. I'm fairly sure. | Dry |

</details>

<details>
<summary>The Foreman, 18 lines</summary>

| Who | When | Line | How |
|---|---|---|---|
| Foreman | heat level: 2 | Driver, please bring your vehicle to a stop. Thank you for stopping. You have not stopped. | Perfectly even |
| Foreman | heat level: 2 | A patrol would like a word with you. It is a short word. | Perfectly even |
| Foreman | heat level: 3 | Additional units have been sent, for your convenience. | Perfectly even |
| Foreman | heat level: 3 | We are now looking for you from several directions. Please choose one. | Perfectly even |
| Foreman | heat level: 4 | Nearby routes have been closed. You are welcome to wait at any of them. | Perfectly even |
| Foreman | heat level: 4 | You are very good at this. We are making a note of how. | Perfectly even |
| Foreman | heat level: 5 | All units. All of them. Yes, you as well. | Perfectly even |
| Foreman | heat level: 5 | Driver, this has stopped being efficient. | Perfectly even, a little slower |
| Foreman | search | We have lost sight of the vehicle. The vehicle has not lost sight of us. Please check the usual places. | Perfectly even |
| Foreman | search | Searching. If you are hiding, you are doing it nicely. | Perfectly even |
| Foreman | search lights | Visibility is poor. Lamps on, please. Slowly, from side to side. | Perfectly even |
| Foreman | same hiding kind | Try the same sort of place again. They liked it there. | Perfectly even |
| Foreman | same hiding kind | They have hidden this way before. People do. | Perfectly even |
| Foreman | search end | Search ended. Thank you, everyone. We will know them next time. | Perfectly even |
| Foreman | roadblock | A barrier has been placed ahead. There is no need to test it. | Perfectly even |
| Foreman | check order | Good evening. A routine check. Please hold still and be ordinary. | Perfectly even |
| Foreman | check ok | Thank you. You may go. Drive levelly. | Perfectly even |
| Foreman | caught | There. That was not so difficult. Please remain in the vehicle. | Perfectly even |

</details>

<details>
<summary>Nana and Ozzie, 40 lines</summary>

| Who | When | Line | How |
|---|---|---|---|
| Nana | light on | There you are. I'll see who needs collecting. | On the radio, warm |
| Nana | light on | Back to work? Good. I was running out of excuses for you. | Dry |
| Nana | light off | Take your time, dear. The city will still be there. Most of it. | Warm |
| Nana | ordinary done | A real passenger? With a real address? Well, I never. | Teasing |
| Nana | caught | I've paid the fine. You'll notice it's gone from your money, not mine. | Dry |
| Nana | wrecked | You're in one piece. We'll see about the cab. | Hiding relief |
| Nana | offer waiting | I've left a job on the board. It'll keep. | Easy |
| Nana | offer waiting | Somebody's asking for you. I said you'd think about it. | Easy |
| Nana | board open | Take your pick. None of them are nice, but some of them pay. | Dry |
| Nana | low money | Ozzie's patched it for nothing. Don't tell him I know. | Gentle |
| Nana | rank up | They're starting to ask for you by name. That's good. That's mostly good. | Thoughtful |
| Nana | bad streak | Come in. Sit down. There's soup, and I'm not asking. | Very gentle |
| Ozzie | greet | There she is! And you. Hello to you too. | Cheerful |
| Ozzie | greet | Before you say anything, I've already forgiven you for the bumper. | Cheerful |
| Ozzie | greet | Mind the bucket. The bucket's structural. | Quick |
| Ozzie | repair light | That? That'll buff out. I love buffing. | Happy |
| Ozzie | repair heavy | What did you do? No, don't tell me. No, tell me. | Horrified, thrilled |
| Ozzie | repair heavy | She was round when you left. | Quietly devastated. Stress “round” |
| Ozzie | repair free | It's not a repair, it's a favour. It only looks like tape. | Kind |
| Ozzie | upgrade | Ooh, you're going to feel that. Mostly in your neck. | Proud |
| Ozzie | paint | Good colour. Police'll be looking for the other colour. | Approving |
| Ozzie | new cab | Take her out gently. Then take her out properly. | Reverent |
| Ozzie | buy: kickstart coil | Kickstart coil. Goes like a slapped cat. Tops out a bit sooner, mind. | Quick |
| Ozzie | buy: long burn tank | Bigger tank. Longer boost, longer wait. Bit like my sister. | Quick |
| Ozzie | buy: quick charge cell | Fills up in six seconds. Doesn't hold as much. Little and often. | Quick |
| Ozzie | buy: grip fins | Fins. You'll go round corners like you owe them money. Costs you a bit up top. | Quick |
| Ozzie | buy: shock cradle | Shock cradle. Passengers feel nothing. You'll feel the steering's gone polite. | Quick |
| Ozzie | buy: scanner lead | Lead lining. Gates get a blurry photo. She's heavier off the line, though. | Quick |
| Ozzie | buy: police radio | Police radio! You hear them. Thing is, their drones sort of hear you hearing. | Conspiratorial |
| Ozzie | buy: lift stabiliser | Stabiliser. Dead zones'll hardly touch you. Shaves a bit off your boost. | Serious |
| Ozzie | buy: plate flipper | Plate flipper. New name, same cab. Only works if nobody's watching. | Delighted |
| Ozzie | buy: smoke pot | Two pots of smoke. If they see you do it, they do take it personally. | Quick |
| Ozzie | buy: decoy sign | Fires your roof light off and they chase that. You won't look like a cab after. Obviously. | Delighted. Stress “that” |
| Ozzie | buy: grapple line | Grapple! Aim it at something. Something attached to something. | Barely contained. Stress “attached” |
| Ozzie | buy: pulse horn | One honk, everything stops. Everything. So does the nice family next to them. | Guilty |
| Ozzie | buy: ejector cushion | Boxed in? Bang. You're out. So's some of your bodywork. | Proud |
| Ozzie | tip: wrench | Wrenches don't like corners. Nobody trained them on corners. I asked. | Confiding |
| Ozzie | tip: snake | Snakes can't turn. I serviced one for a year. It's basically a drawer. | Confiding |
| Ozzie | tip: drip | Drips see heat. Engine off, count to five, think cold thoughts. | Confiding |
| Ozzie | tip: searchlight | If you can see a searchlight, you're fine. It's when it goes bright you want to worry. | Confiding. Stress “bright” |

</details>

## Passengers

<details>
<summary>Act 1 fares and Posy, in side jobs, 54 lines</summary>

| Who | When | Line | How |
|---|---|---|---|
| Benny | greet | My favourite cab! My only cab! | Relieved |
| Benny | chase | I'm not here. I'm a coat. I'm two coats. | From under the coats |
| Benny | hard drop | NOT THE DROP! NOT THE | Cut off by a scream |
| Benny | crash | That was my good elbow! | Yelp |
| Benny | near miss | I saw my whole life! I was in this coat for most of it! | High. Stress “this coat” |
| Benny | escaped | We lost them? We lost them! I never doubted. I doubted a lot. | Shaking laugh |
| Benny | mood low | I could walk. I could take up walking. | Queasy |
| Benny | mood high | You know what? This is nice. This is what cabs are meant to be. | Amazed |
| Benny | arrived | Same time tomorrow? Joke. Maybe not a joke. | Hopeful |
| Oriel | greet | Ah, the discreet one. I asked for you by name, and then of course I denied it. | Pleased |
| Oriel | chase | They seem upset. Do lose them, would you, before somebody becomes emotional and spoils the evening. | Silk |
| Oriel | hard drop | One does not plummet, darling! | Plummeting. Stress “plummet” |
| Oriel | crash | I felt that in a tooth. | Cold |
| Oriel | near miss | Oh, very good. Never again. | Thrilled, hiding it |
| Oriel | escaped | There. Now that nobody is shouting, we may go back to being charming. | Composed |
| Oriel | mood low | I once left a duke for driving like this, and he had a much nicer car. | Icy |
| Oriel | mood high | Do you know, I could be carrying a bowl of soup. I am not, but it is lovely to feel that I could. | Content |
| Oriel | arrived | I was never here, you never saw me, and it was all perfectly delightful. | Silk |
| Astrid | greet | You again. Good. Anders likes you, and I do not mind you. | Flat |
| Astrid | chase | Two behind. Turn where they cannot. | Precise |
| Astrid | hard drop | This is acceptable. | Entirely calm, falling |
| Astrid | crash | You have hit something. I mention it in case it was on purpose. | Flat |
| Astrid | near miss | Efficient. | Flat |
| Astrid | escaped | We may breathe. Anders, quietly. | Low |
| Astrid | mood low | I am rewriting the plan. The new plan has no cab in it. | Flat |
| Astrid | mood high | I find I have nothing to correct. It is strange. | Uneasy |
| Astrid | arrived | On time. I shall tell no one, and they will all know. | Flat, warm underneath |
| Anders | greet | It's you! Astrid, it's them! | Delighted |
| Anders | chase | There's loads of them! This is brilliant! | Joyful |
| Anders | hard drop | WAAAHEEEEY! | Pure joy |
| Anders | crash | Again! | Delighted |
| Anders | near miss | He waved! | Delighted. Stress “waved” |
| Anders | escaped | Aw. Is it over? | Let down |
| Anders | mood low | I think I've been sick in the bag. Not that bag. The money bag. | Small |
| Anders | mood high | Best one yet! | Joyful |
| Anders | arrived | Bye, cab! | Sincere |
| Big Lull | greet | Good evening. I have brought a cushion, for the springs. | Considerate |
| Big Lull | chase | Do not worry. If they stop us, I will stand up. | Calm |
| Big Lull | hard drop | I am helping us fall. | Thoughtful |
| Big Lull | crash | That was me. I leaned. | Apologetic |
| Big Lull | near miss | I breathed in. | Relieved |
| Big Lull | escaped | Now it is quiet. Quiet is the best part of any song. | Soft |
| Big Lull | mood low | My throat. The bumps are bad for my throat. | Sad |
| Big Lull | mood high | Hmm, hm, hmmm. | Humming, unaware of it |
| Big Lull | arrived | Thank you. I will get out slowly. Hold on to something. | Considerate |
| Posy | greet | Hello, Philip. Budge up, I smell of prawns. | Friendly, tired |
| Posy | chase | They've never once looked at me. Trust them to start tonight. | Dry, holding on |
| Posy | hard drop | Trays! Mind the trays! | By instinct |
| Posy | crash | I've dropped trays quieter than that. | Wincing |
| Posy | near miss | He spilled his drink. Good. | Pleased |
| Posy | escaped | There. They've gone back to not seeing us. | Satisfied |
| Posy | mood low | I've had fourteen hours of people being careless near me. Not you as well. | Flat |
| Posy | mood high | I might shut my eyes. That's a compliment. | Drowsy |
| Posy | arrived | This is me. Mind the washing. | Fond |

</details>

<details>
<summary>Ordinary passengers, 40 lines</summary>

| Who | When | Line | How |
|---|---|---|---|
| Commuter | hail | Floor, please? Oh, you don't have a list. Tramway, then. By the correct lanes. | Brisk |
| Commuter | crash | I shall have to put that on a form. | Appalled |
| Commuter | chase | I'm going to be late because of a crime? | Appalled. Stress “crime” |
| Commuter | quirk | The approved route is left. It's on the poster. It's a very clear poster. | Helpful, unhelpfully |
| Commuter | arrived | Two minutes early. I don't know what to do with two minutes. | Lost |
| Tourist | hail | Hello! Drive slowly! We have come eleven floors for this! | Beaming |
| Tourist | crash | Is that part of the tour? | Hopeful |
| Tourist | chase | Real police! Get the sign in! Get the sign in! | Ecstatic. Stress “sign” |
| Tourist | quirk | Smile! That one's going to my sister. She works for the police. | Cheerful |
| Tourist | arrived | You are the most authentic thing we have seen. | Sincere |
| Newlyweds | hail | We're married! Since this morning! Don't bump us! | Giddy |
| Newlyweds | crash | The cake! | Heartbroken. Stress “cake” |
| Newlyweds | chase | Is this going to be a story? I don't want it to be this story. | Tearful |
| Newlyweds | quirk | You're driving so gently. He's gone to sleep on my flowers. | Whisper |
| Newlyweds | arrived | You were the smoothest part of the whole day. | Fond |
| Shopper | hail | Can you open the back? And the front? And is the roof doing anything? | Muffled by bags |
| Shopper | crash | Eggs. I had eggs. I have a sort of egg. | Resigned |
| Shopper | chase | If they stop us, the lamp was on offer. | Firm. Stress “on offer” |
| Shopper | quirk | Is it me, or are we low? | Muffled |
| Shopper | arrived | Could you help me up nine flights? No. No, fair enough. | Hopeful, then not |
| Student | hail | How far can I get for thirty marks and an apple? | Exhausted |
| Student | crash | I'm awake! It's osmosis! | Bolt upright |
| Student | chase | Is this the exam? | Half asleep |
| Student | quirk | No, wait. I don't live there. I live at the other one. | Slowly waking. Stress “other” |
| Student | arrived | You've got a really calm car. | Half asleep |
| Nervous Flyer | hail | Is it safe? Don't tell me. Is it? | Trembling |
| Nervous Flyer | crash | I knew it. I knew it. I said to my husband, I said, I know it. | Vindicated. Stress “knew” |
| Nervous Flyer | chase | I'm calling the police. Oh. They're here. They're here! | Spiralling. Stress “here” |
| Nervous Flyer | quirk | I have rung them. I'm sorry. I had to ring someone. | Apologetic |
| Nervous Flyer | arrived | Ground! Well. Balcony. | Weeping with relief |
| Off Duty Officer | hail | Evening. Home, please. I've had enough law for one day. | Weary |
| Off Duty Officer | crash | I'm off duty. I'm off duty. I'm off duty. | Through gritted teeth |
| Off Duty Officer | chase | I know that patrol. He'll be unbearable about this. | Weary |
| Off Duty Officer | quirk | I saw that. I'd rather I hadn't. | Weary |
| Off Duty Officer | arrived | I was asleep the whole way. That's what I'm going to say. | Kind |
| Chatterbox | hail | Oh good, a talker. You look like a talker. I'll start. | Already started |
| Chatterbox | crash | Anyway, as I was saying. | Not pausing |
| Chatterbox | chase | My brother-in-law was chased once. By geese. It's a longer story than you'd think. | Happily |
| Chatterbox | quirk | I'll tell you something, since you're a lovely driver. I saw something shiny near here. Tucked away. You have a look. | Confiding |
| Chatterbox | arrived | And that's only the first wedding. Same time next week? | Hopeful. Stress “first” |

</details>

## GPS

A direction is built from pieces: "In two hundred metres," + "turn left." or "Climb to" + "floor four hundred and ten". Off route picks one of six.

<details>
<summary>All five voices</summary>

| Direction | Standard | Executive | Night Shift | Old Hand | Budget |
|---|---|---|---|---|---|
| turn left | Turn left. | Left, if you would. | Left here. | Left, here. | Tur. Nuh. Left. |
| turn right | Turn right. | Right, if you would. | Right here. | Right, here. | Tur. Nuh. Rig. Hut. |
| continue | Continue. | Carry on. | Just keep going. | Straight on, straight on. | Con. Tin. Yoo. |
| climb to | Climb to | Ascend to | Up to | Up you go, to | Clim. Bee. To. |
| descend to | Descend to | Descend, regrettably, to | Down to | Down you go, to | Dess. Kend. To. |
| slow down | Slow down. | A little less haste. | Bit slower. | Easy now. | Sul. Low. Dow. Nuh. |
| arriving | You are arriving. | Your destination approaches. | Nearly there now. | Coming up on it. | Arry. Ving. |
| arrived | You have arrived. | We have arrived. Naturally. | Here we are. Well done, us. | There. Knew you'd find it. | You. Have. Arry. Ved. Please. Rate. Me. |
| new route | Finding a new route. | As you wish. | Okay. New way. | I'll have to say a new route. New route. | Re. Cal. Cue. Late. Ing. |
| u turn | When it is safe, turn round. | One might consider turning round. | You might want to go back. No rush. | Officially, turn round. | Yoo. Tur. Nuh. |
| no road data | No road data. | I am not familiar with this area. I am glad of it. | No idea where this is. Sorry. | Officially, there's nothing here. | Row. Add. Not. Fow. Und. |
| no coverage | No coverage here. | There is no service here. In any sense. | Lost the signal. I might rest my eyes. | No signal. We managed without, in my day. | No. Cove. Rage. Good. Bye. |
| coverage restored | Coverage restored. | Ah. Civilisation. | Oh, hello. Back again. | Signal's back. Act natural. | Hell. Oh. |
| off route | You have left the route.<br>That is not on the route.<br>Please return to the route.<br>This is not a road.<br>The route is behind you.<br>I will wait. | As you wish.<br>How adventurous.<br>I shall adjust my expectations.<br>The route was chosen with care.<br>I see we are improvising.<br>No, no. Do go on. | Sure. That works too.<br>Yeah, I wouldn't have gone that way either.<br>We'll get there.<br>Fine by me. I'm here till six.<br>That's a wall. No, you're right, there's a gap.<br>You're the driver. | I didn't see that.<br>I'm not allowed to say that was a good idea.<br>There's a rule about this. I forget it.<br>Funny. I used to go this way.<br>Officially, that's wrong.<br>Mind the washing. | Re. Cal. Cue. Late. Ing.<br>Wrong. Wrong. Wrong.<br>That. Is. Not. A. Row. Add.<br>Up. Grade. To. Pre. Mee. Um.<br>Eh. Ror. Nine.<br>Why. |

</details>

## Story pictures for mission 1

`S01_hired`: four pictures, about 30 seconds. Made in Blender on your computer. **Dell's face is never shown,** because the player chooses it.

| # | Picture | Camera | Line |
|---|---|---|---|
| 1 | A tram licence on a desk, stamped CANCELLED. The photo is hidden by Nana's thumb | Slow push in | "You're Dell Marrow. You used to fly trams." |
| 2 | Dell from behind in the office chair, hat in hand. Made once for each look. The window is full of lights fading down into fog, with no ground to be seen | Slow drift to the window | "I used to do a lot of things." Then Nana: "They took your tram licence. Nobody thought to take the one for cabs." |
| 3 | Nana across the desk, filling in the wrong name on a form. Behind her, a wall of keys and one empty hook | Slow pull back | "Nobody else has rung." Then Nana: "I don't ask what my drivers did..." |
| 4 | The key dropping into Dell's open, gloved hand. Beyond it, the Hackney, with Ozzie's boots sticking out from under it | Still. Only the key swings | No line. Tick switches on with a small, unhappy chime |

# 21 Side jobs

27 templates, 18 of them for Act 1. The game fills each one with places, so one template gives many journeys. First draft, in `content/jobs.json` and `content/script/jobs.csv`.

The map checker traces every journey and works out its pay. Errands are the exception: they have thousands of combinations of stops, so it checks one set of stops for each start and finish, and their distances and pay below are a sample.

## The six types

| Type | How it goes | Fails if | On paper |
|---|---|---|---|
| **Getaway** | Pickup is hot. Lose the police, then deliver | Caught, wrecked, bailed out | Heat 40: search 30 seconds, or 15 hidden. Heat 60: 40, or 20 hidden |
| **Quiet ride** | Deliver without the passenger being identified | Also if Made | Two gates in the open is 50 ID and a police check, which makes 80. A third fails it |
| **Errands** | Three stops in any order, 3 seconds each | Caught, wrecked, bailed out | Choosing the order is the skill. The game does not suggest one |
| **Package** | Cargo instead of a passenger | Also if the cargo is lost | Below |
| **Decoy** | Get chased on purpose, keep it up, then vanish | Caught, wrecked | The clock runs only at Heat 40 or more with police in sight. A 60-second chase adds 20 Heat, so expect to end at level 3 |
| **Rush** | Beat a limit the GPS cannot meet | Also if too late | The checker makes sure the quickest route leaves at least 15% to spare |

**Rush limits** are a share of the official time: 90% inside the Middles, 65% from the Glassline, 45% into the Shade. Shortcuts save far more when they change layer.

## Cargo

Cargo has a **condition** meter in place of mood. It starts at 100, falls with crashes and hard drops, and sets the tip in the same way. At 0 the cargo is lost.

| Kind | What it does |
|---|---|
| **Fragile** | Crashes count triple, hard drops double |
| **Heavy** | Climbs 15% slower and turns 10% wider |
| **Trackable** | Every 20 seconds it shows the police where you are, for 2 seconds. The battery lasts 90 seconds. Keep moving until it dies, then hide |

## Pay that does not apply

- **Decoys** have no passenger and no destination, so they earn base pay and the unscratched bonus only. ID is not tracked.
- **Rush jobs** always earn the quick bonus, because finishing at all means you were quick.
- **Better jobs** need 20 reputation with that faction, and pay 25% more.

## What gets offered

- Journeys are between 1 and 10 km.
- The board has at most two jobs of one type, and at most two for one fare.
- A template does not come back until four others have been offered.
- With the roof light on and no job, Nana calls every 90 to 180 seconds.
- Each line picks the version you have not heard for longest.

## Act 1

| Job | Type | Fare | For | Journeys | Distance | Base pay |
|---|---|---|---|---|---|---|
| J01 **Wrong Customer** | Getaway | Benny Two-Coats | Anyone | 17 | 1.2–2.4 km | 680–840 |
| J02 **House Calls** | Errands | Benny Two-Coats | Anyone | 7,436 | 4.2–7.1 km | 1,150–1,550 |
| J03 **Mrs. Okafor's Soup** | Package | Cargo: fragile | Anyone | 9 | 1.7–2.2 km | 680–740 |
| J04 **Before They Close** | Rush | Benny Two-Coats | Anyone | 6 | 1.6–2.4 km | 670–760 |
| J05 **Look at Me** | Decoy | Empty cab | Anyone | 13 | 4.0–4.0 km | 880–880 |
| J06 **The Alibi** | Quiet ride | Benny Two-Coats | Anyone | 33 | 3.9–6.8 km | 990–1,280 |
| J07 **The Opera** | Quiet ride | Madame Oriel Vance | Velvet Table | 11 | 1.8–5.7 km | 780–1,170 |
| J08 **An Early Night** | Getaway | Madame Oriel Vance | Velvet Table | 9 | 4.4–5.8 km | 1,350–1,530 |
| J09 **The Vase** | Package | Cargo: fragile | Velvet Table | 9 | 1.6–2.4 km | 920–1,010 |
| J10 **Curtain Up** | Rush | Madame Oriel Vance | Velvet Table, reputation 20 | 7 | 5.5–5.9 km | 1,730–1,780 |
| J11 **A Small Distraction** | Decoy | Empty cab | Velvet Table, reputation 20 | 11 | 4.0–4.0 km | 1,380–1,380 |
| J12 **Another Withdrawal** | Getaway | The Lindqvist Twins | Understory | 12 | 5.2–9.7 km | 1,200–2,040 |
| J13 **Probably Fine** | Package | Cargo: trackable | Understory | 12 | 4.8–6.5 km | 1,060–1,250 |
| J14 **The Rent Round** | Errands | The Lindqvist Twins | Understory | 168 | 3.5–6.0 km | 1,050–1,400 |
| J15 **Anders Forgot Something** | Rush | The Lindqvist Twins | Understory, reputation 20 | 7 | 4.0–6.4 km | 1,190–1,560 |
| J16 **Subscriptions** | Errands | Big Lull | Brass Choir | 168 | 3.4–5.5 km | 1,030–1,330 |
| J17 **Rehearsal** | Quiet ride | Big Lull | Brass Choir | 4 | 1.4–2.3 km | 540–630 |
| J18 **The Piano** | Package | Cargo: heavy | Brass Choir, reputation 20 | 4 | 5.3–8.7 km | 1,400–2,200 |

- **After mission 1** there are five jobs, all in the Middles and none about ID.
- **The Alibi, House Calls and Mrs. Okafor's Soup** are the best ones to build first. Two of these are enough for step 2.6.
- **House Calls** has a surprise: half the time, the last customer is a policeman, and Heat jumps to 40.

<details>
<summary>Lines</summary>

| Job | When | Who | Line | How |
|---|---|---|---|---|
| J01 | offer, start | Nana | Benny's sold somebody their own hat. He'd like to leave. | Weary |
| J01 | offer, start | Nana | Benny again. He says it wasn't his fault, so it was. | Weary, fond |
| J01 | pickup, start | Benny | Don't look back! I looked back. Don't look back! | Panting |
| J01 | dropoff, end | Benny | You want a hat? I've got a hat. | Hopeful |
| J02 | offer, start | Nana | Benny's doing house calls. Three customers. Keep the engine warm. | Brisk |
| J02 | offer, start | Nana | Three stops for Benny. He calls it a round. The police call it a list. | Dry |
| J02 | stops, each | Benny | Lovely people. Very trusting. | Pleased |
| J02 | stops, last | Benny | That one might've been a policeman. In his dressing gown. | Thinking about it |
| J03 | offer, start | Nana | Mrs. Okafor's soup needs delivering. Do not spill it. I mean that more than usual. | Serious |
| J03 | offer, start | Nana | Soup run. People have been cut off for a dented lid. | Serious |
| J03 | load, end | Tick | Cargo: soup, hot, one. I am told it is also a bribe. | Prim |
| J03 | drive, cargo low | Tick | There is now soup in the vents. | Mournful |
| J03 | deliver, cargo perfect | Nana | Not a drop. She's put you on the good list. | Impressed |
| J04 | offer, start | Nana | Benny's pawnbroker shuts in a minute and a bit. Go the short way. | Urgent |
| J04 | offer, start | Nana | Benny's late for the pawnbroker. The nice voice will not get him there in time. | Urgent |
| J04 | pickup, start | Benny | The sign says six. He shuts at six. He's a monster. | Frantic |
| J04 | drive, half time | Benny | Is this the quick way? Is there a quicker quick way? | Frantic |
| J04 | fail, too late | Benny | Shut. He waved at me through the glass. | Broken |
| J05 | offer, start | Nana | I need the police looking the other way for a minute. You're the other way. | Casual |
| J05 | offer, start | Nana | Go and be a nuisance, dear. One minute of nuisance, then vanish. | Casual |
| J05 | be seen, start | Tick | For the record, you are doing this on purpose. | Resigned |
| J05 | be seen, half time | Nana | Lovely. They've sent somebody. Keep his attention. | Busy with something else |
| J05 | escape, end | Nana | All done here. You can stop being awful. | Warm |
| J06 | offer, start | Nana | Benny was at home all evening. He needs to get there. | Dry |
| J06 | offer, start | Nana | Benny has an alibi. He just isn't in it yet. | Dry |
| J06 | pickup, start | Benny | If anyone asks, I'm already asleep. | Whisper |
| J06 | dropoff, end | Benny | I slept great. Tell people. | Pleased |
| J07 | offer, start | Nana | Madame Oriel, going home from the opera. There was no opera. | Amused |
| J07 | offer, start | Nana | Oriel would like to be driven as if she were a cake. | Amused |
| J07 | pickup, start | Oriel | Smoothly, please. I am carrying something that belongs to a duke. | Silk |
| J07 | drive, smooth:30 | Oriel | You see? Crime need not be bumpy. | Content |
| J07 | dropoff, end | Oriel | The opera was dreadful. Do remember that. | Silk |
| J08 | offer, start | Nana | Oriel's leaving a party early. Through a window. | Brisk |
| J08 | offer, start | Nana | Oriel has been recognised. She's furious about it. | Brisk |
| J08 | pickup, start | Oriel | They have put my face on a list. It is not even a good list. | Offended |
| J08 | escape, end | Oriel | Better. I dislike being followed by people in boots. | Composed |
| J09 | offer, start | Nana | A vase for the Velvet Table. Older than the city. Please don't sneeze. | Careful |
| J09 | offer, start | Nana | One vase. It's worth more than you, me and the noodle shop. | Careful |
| J09 | load, end | Tick | Declared value: do not ask. | Faint |
| J09 | drive, crash | Tick | That sound was the vase, or it was me. | Faint |
| J09 | deliver, cargo perfect | Nana | They've checked it with a little torch. Perfect. | Relieved |
| J10 | offer, start | Nana | Oriel must be in two places at once. You're the bit in between. | Quick |
| J10 | offer, start | Nana | Oriel's alibi starts in two minutes, and it's a long way down. | Quick |
| J10 | pickup, start | Oriel | I shall close my eyes. Do whatever you must. | Brave |
| J10 | dropoff, end | Oriel | I have aged. But I am on time. | Shaken, elegant |
| J10 | fail, too late | Oriel | The curtain has gone up without me. How very small I feel. | Cold |
| J11 | offer, start | Nana | The Velvet Table would like a scene made, tastefully, uptown. | Dry |
| J11 | offer, start | Nana | Somebody's borrowing a painting. Be louder than a painting. | Dry |
| J11 | be seen, start | Tick | Offences are more expensive on this layer. I thought you should know. | Prim |
| J11 | escape, end | Nana | The painting's out. It's uglier than they said. | Satisfied |
| J12 | offer, start | Nana | The Twins are at a bank. Not to put anything in. | Dry |
| J12 | offer, start | Nana | Astrid has a plan. Anders has a bag. Hurry. | Dry |
| J12 | pickup, start | Astrid | Three minutes ago this was a quiet robbery. | Flat |
| J12 | pickup, start | Anders | I said hello to the guard! You should say hello! | Hurt |
| J12 | dropoff, end | Astrid | All bags shut. I am almost proud. | Flat, almost proud |
| J13 | offer, start | Nana | A crate for the Understory. It might be ticking. It's probably fine. | Light |
| J13 | offer, start | Nana | Crate from the family. If it beeps, keep moving. | Light |
| J13 | drive, ping | Tick | It has just told somebody where we are. | Tense |
| J13 | drive, battery dead | Tick | The crate has stopped talking. I have rarely liked a crate more. | Relieved |
| J14 | offer, start | Nana | The Twins are collecting rent. Anders isn't allowed to hold it. | Dry |
| J14 | offer, start | Nana | Rent round in the Shade. Three doors, one sensible twin. | Dry |
| J14 | stops, each | Astrid | Paid. Anders, do not touch it. | Counting |
| J14 | stops, each | Anders | I gave that lady hers back. She has a cat. | Unashamed |
| J14 | stops, last | Astrid | We have collected less than we began with. | Flat |
| J15 | offer, start | Nana | Anders has left something ticking somewhere. They'd like to go back for it. | Alarmingly calm |
| J15 | offer, start | Nana | The Twins need the Shade, quickly. I didn't ask why. Don't you either. | Alarmingly calm |
| J15 | pickup, start | Astrid | Down. Quickly. By the wrong way. | Precise |
| J15 | pickup, start | Anders | It's not a *big* one. | Small |
| J15 | dropoff, end | Anders | Oh, it was in my pocket. | Delighted |
| J15 | fail, too late | Astrid | Listen. That was our kitchen. | After a distant thud |
| J16 | offer, start | Nana | Big Lull is collecting for the Choir. He asks once. People pay. | Dry |
| J16 | offer, start | Nana | Subscriptions are due. Take Lull round, and mind the suspension. | Dry |
| J16 | stops, each | Big Lull | They were very generous when I stood up. | Content |
| J16 | stops, last | Big Lull | New trousers for the tenors. It is a good day. | Content |
| J17 | offer, start | Nana | Lull has rehearsal. Nobody is to know, and you're to be gentle. | Kind |
| J17 | offer, start | Nana | Choir night. Lull's throat is delicate. Close the windows. | Kind |
| J17 | pickup, start | Big Lull | No bumps. I am resting my voice. | Whisper, still very deep |
| J17 | dropoff, end | Big Lull | You may listen from outside. Outside is best, for size. | Shy |
| J18 | offer, start | Nana | The Choir has found a piano. Its owner hasn't noticed yet. | Amused |
| J18 | offer, start | Nana | One piano, going down. Try to make it go down slowly. | Amused |
| J18 | load, end | Tick | The suspension has asked me to pass on a message. | Strained |
| J18 | drive, crash | Tick | B flat. | After a crash and a chord |
| J18 | deliver, cargo perfect | Nana | Still in tune. They're crying, the big soft things. | Touched |

</details>

## Later acts

| Job | Type | Fare | For | Journeys | Distance | Base pay |
|---|---|---|---|---|---|---|
| J19 **Tight Fit** | Getaway | Sixpence | Lowtide | 8 | 1.5–9.0 km | 720–1,950 |
| J20 **House Visits** | Quiet ride | Father Grin | Anyone | 8 | 5.5–8.9 km | 1,150–1,490 |
| J21 **Night Delivery** | Package | Dr. Ines Sorrel | Understory | 4 | 2.1–5.8 km | 730–1,180 |
| J22 **Found It** | Package | Cargo: heavy | Lowtide | 8 | 2.0–3.5 km | 960–1,140 |
| J23 **Old Friends** | Errands | Old Marguerite | Anyone | 286 | 5.6–5.6 km | 1,350–1,350 |
| J24 **Follow That Famous Cab** | Decoy | Empty cab | Understory | 22 | 5.0–5.0 km | 990–990 |
| J25 **Slow Pass** | Quiet ride | Wren Adair | Lowtide | 6 | 2.1–2.7 km | 810–870 |
| J26 **Three Addresses** | Rush | Nobody | Velvet Table | 4 | 5.3–6.3 km | 1,350–1,480 |
| J27 **The Other Duchess** | Quiet ride | Madame Oriel Vance | Velvet Table, reputation 20 | 9 | 4.5–9.1 km | 1,690–2,260 |

- **Three Addresses** changes destination halfway. The new one comes from the same list, and the limit is worked out again from where you are.
- **Night Delivery** carries Dr. Sorrel, so it uses her shake meter and not cargo condition.

<details>
<summary>Lines</summary>

| Job | When | Who | Line | How |
|---|---|---|---|---|
| J19 | offer, start | Nana | Sixpence has opened something. Now it won't shut. | Brisk |
| J19 | pickup, start | Sixpence | Hello! I have been a good robot, mostly! | Bright, crackling |
| J19 | escape, end | Sixpence | There is a spoon on our roof. May I keep it? | Hopeful |
| J20 | offer, start | Nana | Father Grin is visiting the sick. He's not a priest and they're not sick. | Dry |
| J20 | pickup, start | Father Grin | Bless you, my child. Is that a police car? | Rich, warm |
| J20 | dropoff, end | Father Grin | I came to rob her and I fixed her sink. I worry about myself. | Puzzled |
| J21 | offer, start | Nana | Medicine for the doctor. It dislikes corners. And drops. And you. | Careful |
| J21 | load, end | Dr Sorrel | If it turns blue, open a window. If it turns green, do not bother. | Brisk |
| J21 | deliver, end | Dr Sorrel | Eleven people will sleep tonight. Thank you. | Tired, sincere |
| J22 | offer, start | Nana | The Lowtide have found something heavy. They won't say what it was. | Curious |
| J22 | load, end | Tick | It is dripping. It may be a fridge. It may be a boat. | Prim |
| J22 | deliver, end | Nana | It was a fridge *and* a boat. | Pleased to know |
| J23 | offer, start | Nana | Marguerite is calling on old friends. They won't be pleased. | Respectful |
| J23 | stops, each | Marguerite | He'd kept my knife all these years. How sweet. | Fond |
| J23 | stops, last | Marguerite | I only wanted to say hello. You should have seen his face. | Delighted |
| J24 | offer, start | Nana | They all know your cab now. The family would like to rent that. | Amused |
| J24 | be seen, start | Tick | You are on two radio stations. I have asked for a fee. | Vain |
| J24 | escape, end | Nana | They had the whole street to themselves. You're a star. | Warm |
| J25 | offer, start | Nana | Wren wants a slow drive past some very fast computers. | Dry |
| J25 | drive, start | Wren | Hold it steady. Steadier. I'm in somebody's lunch orders. | Fast, focused |
| J25 | dropoff, end | Wren | Got it. Also they owe the canteen a fortune. | Grinning |
| J26 | offer, start | Nana | Your next fare is Nobody. No, that's the name. | Patient |
| J26 | drive, half time | Nobody | Not there. Somewhere else. I was somebody else when I said that. | Changing voice mid-sentence |
| J26 | dropoff, end | Nobody | Did I pay you? Which one of me? | Vague |
| J27 | offer, start | Nana | Oriel's in the Halo, dressed as a duchess. The real one's just arrived. | Delighted |
| J27 | pickup, start | Oriel | We met on the stairs. She complimented my necklace. It is hers. | Thrilled |
| J27 | dropoff, end | Oriel | I believe we shall be great friends. | Sincere |

</details>

## Problem to settle: the pay is too high

The [economy plan](13-systems-reference.md#money) expects about 60,000 marks from the story and 40 side jobs. With real distances, the agreed formula gives about **95,000**. The average base is nearly 1,200, where the plan needs about 600.

| | Now | Suggested |
|---|---|---|
| Base | 400 | 200 |
| For each km | 100 | 60 |
| Layer bonus | 200 or 500 | 100 or 250 |
| Average side job base | about 1,190 | about 650 |
| Story and 40 jobs, with typical bonuses | about 95,000 | about 65,000 |

This is **not changed yet**. Repairs and fines come off these totals.

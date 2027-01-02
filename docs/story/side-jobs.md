# Side jobs

40 templates, 21 of them for Act 1 and four for after the ending. The game fills each one with places, so one template gives many journeys. First draft, in `content/jobs.json` and `content/script/jobs.csv`.

The map checker traces every journey and works out its pay. Errands are the exception: they have thousands of combinations of stops, so it checks one set of stops for each start and finish, and their distances and pay below are a sample.

## The seven types

| Type | How it goes | Fails if | On paper |
|---|---|---|---|
| **Getaway** | Pickup is hot. Lose the police, then deliver | Caught, wrecked, bailed out | Heat 40: search 30 seconds, or 15 hidden. Heat 60: 40, or 20 hidden |
| **Quiet ride** | Deliver without the passenger being identified | Also if Made | Two gates in the open is 50 ID and a police check, which makes 80. A third fails it |
| **Straight ride** | Deliver while looking like an ordinary cab | Caught, wrecked, bailed out | Stay on the road and under the limit, or your [cover](../gameplay/systems-reference.md#cover) runs out and a chase starts |
| **Errands** | Three stops in any order, 3 seconds each | Caught, wrecked, bailed out | Choosing the order is the skill. The game does not suggest one |
| **Package** | Cargo instead of a passenger | Also if the cargo is lost | Below |
| **Decoy** | Get chased on purpose, keep it up, then vanish | Caught, wrecked | The clock runs only at Heat 40 or more with police in sight. A 60-second chase adds 20 Heat, so expect to end at level 3. [If nobody notices you](../gameplay/systems-reference.md#job-rules), Nana helps |
| **Rush** | Beat a limit the GPS cannot meet | Also if too late | The checker makes sure the quickest route leaves at least 15% to spare |

**Rush limits** are a share of the official time: 90% inside the Middles, 77 to 88% to and from the Glassline, 66% into the Shade. Shortcuts save far more when they change layer.

## Cargo

Cargo has a **condition** meter in place of mood. It starts at 100, falls with crashes and hard drops, and sets the tip in the same way. At 0 the cargo is lost.

| Kind | What it does |
|---|---|
| **Fragile** | Crashes count triple, hard drops double |
| **Heavy** | Climbs 15% slower and turns 10% wider |
| **Trackable** | Every 20 seconds it shows the police where you are, for 2 seconds. The battery lasts 90 seconds. Keep moving until it dies, then hide |

**Built since 31 December 2026,** as a first draft: each beep sends a patrol that starts 130 m behind you, at the Heat of the job, if nobody is after you. At Heat 20 it only follows, and it needs a reason to chase. During a search, everybody who looks for you flies to where the crate beeped. The display counts the battery down.

## Pay that does not apply

- **Decoys** have no passenger and no destination, so they earn base pay and the unscratched bonus only. ID is not tracked.
- **Rush jobs** always earn the quick bonus, because finishing at all means you were quick.
- **Better jobs** need 20 reputation with that faction, and pay 25% more.

- **The help** pay half the base fare, shown above. Bonuses are worked out on the full fare, experience is unchanged, and you earn a [favour](../gameplay/systems-reference.md#favours-from-the-help). Nana always says the pay is low before you accept.

## What gets offered

- **Leftovers** is the first job offered after mission 2, so Posy gets her lift home. After that it comes round like any other. **Taking the Rubbish Out** is the first offered after mission 13, so that Ada's [favour](../gameplay/systems-reference.md#favours-from-the-help) can be used before the Halo shuts.
- Journeys are between 1 and 10 km.
- The board has at most two jobs of one type, and at most two for one fare.
- A template does not come back until four others have been offered.
- With the roof light on and no job, Nana calls every 90 to 180 seconds.
- **After mission 14** Nana's lines on this page stop. She uses a [short, careful set](act-3-script.md#nana-after-mission-14) instead, until the ending in a broadcast, or three jobs after it in a quiet deal, and the board shows who the job is for, where it goes and what it pays.
- Each line picks the version you have not heard for longest.

## Act 1

| Job | Type | Fare | For | Journeys | Distance | Base pay |
|---|---|---|---|---|---|---|
| J01 **Wrong Customer** | Getaway | Benny Two-Coats | Anyone | 17 | 1.2–2.4 km | 350–450 |
| J02 **House Calls** | Errands | Benny Two-Coats | Anyone | 7,436 | 4.2–7.1 km | 640–880 |
| J03 **Mrs. Okafor's Soup** | Package | Cargo: fragile | Anyone | 9 | 1.7–2.2 km | 360–400 |
| J04 **Before They Close** | Rush | Benny Two-Coats | Anyone | 6 | 1.6–2.4 km | 350–410 |
| J05 **Look at Me** | Decoy | Empty cab | Anyone | 13 | 4.0–4.0 km | 480–480 |
| J06 **The Alibi** | Straight ride | Benny Two-Coats | Anyone | 48 | 2.2–5.5 km | 540–790 |
| J07 **The Opera** | Straight ride | Madame Oriel Vance | Velvet Table | 11 | 1.8–4.4 km | 510–700 |
| J08 **An Early Night** | Getaway | Madame Oriel Vance | Velvet Table | 9 | 4.4–5.8 km | 730–840 |
| J09 **The Vase** | Package | Cargo: fragile | Velvet Table | 9 | 1.6–2.4 km | 480–530 |
| J10 **Curtain Up** | Rush | Madame Oriel Vance | Velvet Table, reputation 20 | 7 | 5.5–5.9 km | 950–980 |
| J11 **A Small Distraction** | Decoy | Empty cab | Velvet Table, reputation 20 | 11 | 4.0–4.0 km | 740–740 |
| J12 **Another Withdrawal** | Getaway | The Lindqvist Twins | Understory | 12 | 5.2–9.7 km | 670–1,150 |
| J13 **Probably Fine** | Package | Cargo: trackable | Understory | 12 | 4.8–6.5 km | 590–700 |
| J14 **The Rent Round** | Errands | The Lindqvist Twins | Understory | 168 | 3.5–6.0 km | 570–790 |
| J15 **Anders Forgot Something** | Rush | The Lindqvist Twins | Understory, reputation 20 | 7 | 4.0–6.4 km | 660–870 |
| J16 **Subscriptions** | Errands | Big Lull | Brass Choir | 168 | 3.4–5.5 km | 560–740 |
| J17 **Rehearsal** | Quiet ride | Big Lull | Brass Choir | 4 | 1.4–2.3 km | 280–340 |
| J18 **The Piano** | Package | Cargo: heavy | Brass Choir, reputation 20 | 4 | 5.3–8.7 km | 780–1,230 |
| J38 **Dinner at Six** | Straight ride | The Lindqvist Twins | Understory | 44 | 2.7–5.0 km | 450–620 |
| J39 **The Good Son** | Straight ride | Big Lull | Brass Choir | 8 | 3.6–5.7 km | 520–680 |
| J28 **Leftovers** | Errands | Posy | The help | 165 | 5.6–5.6 km | 450–450 |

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
| J04 | pickup, start | Benny | He shuts on the dot. Not after the dot. He's a monster. | Frantic |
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
| J07 | pickup, start | Oriel | Smoothly, if you would. I am carrying something that belongs to a duke, and he is so terribly attached to it. | Silk |
| J07 | drive, smooth:30 | Oriel | You see? People will insist that crime has to be bumpy, and it simply is not so. | Content |
| J07 | dropoff, end | Oriel | The opera was dreadful, the tenor was worse, and I should like you to remember both. | Silk |
| J08 | offer, start | Nana | Oriel's leaving a party early. Through a window. | Brisk |
| J08 | offer, start | Nana | Oriel has been recognised. She's furious about it. | Brisk |
| J08 | pickup, start | Oriel | They have put my face on a list, if you can believe it, and it is not even a good list. | Offended |
| J08 | escape, end | Oriel | Better. I have never minded being followed, but I do mind being followed by people in boots. | Composed |
| J09 | offer, start | Nana | A vase for the Velvet Table. Older than the city. Please don't sneeze. | Careful |
| J09 | offer, start | Nana | One vase. It's worth more than you, me and the noodle shop. | Careful |
| J09 | load, end | Tick | Declared value: do not ask. | Faint |
| J09 | drive, crash | Tick | That sound was the vase, or it was me. | Faint |
| J09 | deliver, cargo perfect | Nana | They've checked it with a little torch. Perfect. | Relieved |
| J10 | offer, start | Nana | Oriel must be in two places at once. You're the bit in between. | Quick |
| J10 | offer, start | Nana | Oriel's alibi starts in two minutes, and it's a long way down. | Quick |
| J10 | pickup, start | Oriel | I am going to close my eyes and think of the applause, and you are going to do whatever it is you do. | Brave |
| J10 | dropoff, end | Oriel | I have aged a good ten years, but I have aged them punctually, and I thank you for it. | Shaken, elegant |
| J10 | fail, too late | Oriel | The curtain has gone up without me, and nobody has even noticed. How very small one feels. | Cold |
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
| J14 | offer, start | Nana | The Twins are behind on their rent, so they're working it off by collecting everybody else's. Anders isn't allowed to hold it. | Dry |
| J14 | offer, start | Nana | Rent round in the Shade. The Twins are paying theirs off in legwork. | Dry |
| J14 | stops, each | Astrid | Paid. Anders, do not touch it. | Counting |
| J14 | stops, each | Anders | I gave that lady hers back. She has a cat. | Unashamed |
| J14 | stops, last | Astrid | We have collected less than we began with. | Flat |
| J15 | offer, start | Nana | Anders has left something ticking somewhere. They'd like to go back for it. | Alarmingly calm |
| J15 | offer, start | Nana | The Twins need the Shade, quickly. I didn't ask why. Don't you either. | Alarmingly calm |
| J15 | pickup, start | Astrid | Down. Quickly. By the wrong way. | Precise |
| J15 | pickup, start | Anders | It's not a big one. | Small. Stress “big” |
| J15 | dropoff, end | Anders | Oh, it was in my pocket. | Delighted |
| J15 | fail, too late | Astrid | Listen. That was our kitchen. | After a distant thud |
| J16 | offer, start | Nana | Big Lull is collecting for the Choir. He asks once. People pay. | Dry |
| J16 | offer, start | Nana | Subscriptions are due. Take Lull round, and mind the suspension. | Dry |
| J16 | stops, each | Big Lull | They were very generous when I stood up. | Content |
| J16 | stops, last | Big Lull | New trousers for the tenors. It is a good day. | Content |
| J17 | offer, start | Nana | Lull has a solo to practise. Nobody is to know, and you're to be gentle. | Kind |
| J17 | offer, start | Nana | Choir night. Lull's throat is delicate. Close the windows. | Kind |
| J17 | pickup, start | Big Lull | No bumps. I am resting my voice. | Whisper, still very deep |
| J17 | dropoff, end | Big Lull | You may listen from outside. Outside is best, for size. | Shy |
| J18 | offer, start | Nana | The Choir has found a piano. Its owner hasn't noticed yet. | Amused |
| J18 | offer, start | Nana | One piano, going down. Try to make it go down slowly. | Amused |
| J18 | load, end | Tick | The suspension has asked me to pass on a message. | Strained |
| J18 | drive, crash | Tick | B flat. | After a crash and a chord |
| J18 | deliver, cargo perfect | Nana | Still in tune. They're crying, the big soft things. | Touched |
| J38 | offer, start | Nana | The Twins are expected for dinner, and every gate has their picture. Fly as if you'd never met them. | Dry |
| J38 | offer, start | Nana | Dinner at six. Stay on the road, and don't let Anders bring his own cutlery. | Dry |
| J38 | pickup, start | Astrid | Tonight we are accountants. Anders, what do we do all day? | Flat |
| J38 | pickup, start | Anders | We count things! Then we run! | Proud |
| J38 | dropoff, end | Astrid | We were overtaken by a bread van. It was horrible. Well done. | Flat, almost warm |
| J39 | offer, start | Nana | Lull is visiting his mother. She thinks he sings for a living. Keep it that way. | Kind |
| J39 | offer, start | Nana | Lull's taking his mother a plant. Use the road, like somebody with nothing to hide. | Kind |
| J39 | pickup, start | Big Lull | She must not hear a siren. She worries, and then she cooks. | Low, serious |
| J39 | dropoff, end | Big Lull | The plant looked bigger in the shop. Everything does. | Shy |
| J28 | offer, start | Nana | Posy wants a lift home. Ninety floors, straight down. It won't be straight. She can't pay much, but she'll see you right. | Fond |
| J28 | offer, start | Nana | Posy's off shift, and she's bringing the leftovers. You did promise. She'll pay what she can, and she'll remember it. | Fond |
| J28 | pickup, start | Posy | Straight down, only there's people on nights who haven't eaten. Three stops. Little ones. | Low and quick, arms full of boxes |
| J28 | pickup, end | Tick | Cargo: small pastries, sixty. Declared value: they were going in the bin. | Prim, then less so |
| J28 | stops, each | Posy | It's salmon. Somebody paid a week's wages for that, then talked over it. | Handing a box through the window |
| J28 | stops, each | Posy | Eat it now, Colm. You can't put salmon in a bucket. | Calling across to a window crew |
| J28 | stops, each | Posy | Hettie made those. Tell her they were gone by nine. | Handing a box over |
| J28 | stops, last | Posy | That's everybody. Now it really is just down. | Lighter |
| J28 | dropoff, end | Posy | That's an hour I'd have been on the stairs. I don't know what to do with it. | Surprised |
| J28 | dropoff, end | Dell | Sleep. | Gentle |
| J28 | dropoff, end | Posy | I'll mark you the good trucks for next time. Night, Philip. | Smiling, going in |

</details>

## Later acts

| Job | Type | Fare | For | Journeys | Distance | Base pay |
|---|---|---|---|---|---|---|
| J19 **Tight Fit** | Getaway | Sixpence | Lowtide | 8 | 1.5–9.0 km | 380–1,090 |
| J20 **House Visits** | Quiet ride | Father Grin | Anyone | 8 | 5.5–8.9 km | 630–840 |
| J21 **Night Delivery** | Package | Dr. Sorrel | Understory | 4 | 2.1–5.8 km | 390–660 |
| J22 **Found It** | Package | Cargo: heavy | Lowtide | 8 | 2.0–3.5 km | 500–610 |
| J23 **Old Friends** | Errands | Marguerite | Anyone | 286 | 5.6–5.6 km | 750–750 |
| J24 **Follow That Famous Cab** | Decoy | Empty cab | Understory | 22 | 5.0–5.0 km | 550–550 |
| J25 **Slow Pass** | Quiet ride | Wren Adair | Lowtide | 6 | 2.1–2.7 km | 420–460 |
| J26 **Three Addresses** | Rush | Nobody | Velvet Table | 4 | 5.3–6.3 km | 740–810 |
| J27 **The Other Duchess** | Quiet ride | Madame Oriel Vance | Velvet Table, reputation 20 | 9 | 4.5–9.1 km | 900–1,250 |
| J40 **Inspection Day** | Straight ride | Sixpence | Lowtide | 9 | 2.9–6.6 km | 590–870 |
| J29 **The Good Cake** | Package | Hettie Lum | The help | 12 | 1.6–2.4 km | 240–270 |
| J30 **Never Late** | Rush | Teddy Voss | The help | 5 | 5.8–6.2 km | 390–400 |
| J31 **Through the Glass** | Quiet ride | Colm Reddy | The help | 9 | 1.7–5.3 km | 200–310 |
| J32 **The Minister** | Errands | Bram Tolle | The help | 10 | 4.2–4.2 km | 490–490 |
| J33 **Taking the Rubbish Out** | Getaway | Ada Finch | The help | 12 | 6.2–9.5 km | 530–660 |

- **Old Friends** is a round trip: it begins and ends at Marguerite's flat. The game chooses stops that are near enough for all errands.
- **The Minister** is a toy bear. He is always at the last stop, whatever order you choose.
- **The Other Duchess** wears the necklace from mission 2. Marguerite was only looking after it, so Oriel has collected it from the biscuit tin.
- **Three Addresses** changes destination halfway. The new one comes from the same list, and the limit is worked out again from where you are. In the game since 1 January 2027: a place closer than half of the shortest job is left out if there is another, the pay stays the same, and starting the job again begins with the first address.
- **Night Delivery** carries Dr. Sorrel, so it uses her shake meter and not cargo condition.

<details>
<summary>Lines</summary>

| Job | When | Who | Line | How |
|---|---|---|---|---|
| J19 | offer, start | Nana | Sixpence has opened something. Now it won't shut. | Brisk |
| J19 | pickup, start | Sixpence | Hello! I have been a good robot, mostly! | Bright, crackling |
| J19 | escape, end | Sixpence | There is a spoon on our roof. May I keep it? | Hopeful |
| J40 | offer, start | Nana | Sixpence has an inspection today. Sixpence isn't meant to exist, so drive nicely. | Brisk |
| J40 | offer, start | Nana | One robot to be inspected. It's been practising being a toaster. Don't draw attention. | Brisk |
| J40 | pickup, start | Sixpence | I have practised being a toaster! Ding! | Bright, crackling |
| J40 | dropoff, end | Sixpence | They will say I am a very good toaster! I have brought my own bread! | Hopeful |
| J20 | offer, start | Nana | Father Grin is visiting the sick. He's not a priest and they're not sick. | Dry |
| J20 | pickup, start | Father Grin | Bless you, my child. Is that a police car? | Rich, warm |
| J20 | drive, start, once, if you kept the plate | Father Grin | That plate, my child. Still in the boot, is it? I do understand. It is a very nice plate. | Gentle. No blame at all, which is worse |
| J20 | drive, start, once, if you posted the plate | Father Grin | I hear somebody posted a whole collection plate through a door in the Gorge. The fool. | Trying not to look pleased |
| J20 | dropoff, end | Father Grin | I came to rob her and I fixed her sink. I worry about myself. | Puzzled |
| J21 | offer, start | Nana | Medicine for the doctor. It dislikes corners. And drops. And you. | Careful |
| J21 | load, end | Dr Sorrel | If it turns blue, open a window. If it turns green, do not bother. | Brisk |
| J21 | deliver, end | Dr Sorrel | Sixteen people will sleep tonight. Thank you. | Tired, sincere |
| J22 | offer, start | Nana | The Lowtide have found something heavy. They won't say what it was. | Curious |
| J22 | load, end | Tick | It is dripping. It may be a fridge. It may be a boat. | Prim |
| J22 | deliver, end | Nana | It was a fridge and a boat. | Pleased to know. Stress “and” |
| J23 | offer, start | Nana | Marguerite's been baking, and she's calling on old friends. They won't be pleased. | Respectful |
| J23 | stops, each | Marguerite | He'd kept my knife all these years. How sweet. | Fond |
| J23 | stops, last | Marguerite | I only wanted to give him a tin of biscuits. You should have seen his face. | Delighted |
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
| J27 | pickup, start | Oriel | I only fetched it back from the biscuit tin this morning, and there she was on the stairs, admiring it. Her own necklace! | Thrilled |
| J27 | dropoff, end | Oriel | She has asked me to lunch, you know. I believe we shall be great friends, and I shall have to be so careful with the spoons. | Sincere |
| J29 | offer, start | Nana | Hettie's made a cake the size of a door, and the good lifts are for guests. The money's poor. You want Hettie on your side, though. | Dry |
| J29 | load, end | Hettie | Four tiers. Nine hours. If it leans, you lean. | Stern |
| J29 | drive, crash | Hettie | That was the third tier. I know her voice. | Cold |
| J29 | deliver, cargo perfect | Hettie | Not a crumb. Sit. Eat something. Nobody that thin should be driving. | Stern, which is how she is kind |
| J29 | deliver, end | Hettie | There's a freight lift that opens when I tell it to. Say Hettie sent you. | Gruff |
| J30 | offer, start | Nana | Teddy drives a banker. Teddy's car has broken down, and the banker doesn't know yet. It's half fare, but Teddy never forgets a kindness. | Quick |
| J30 | pickup, start | Teddy | Twelve years, and he's never asked my name. He'd notice one minute, though. | Polite, sweating |
| J30 | drive, half time | Teddy | Quickly, please, but calmly. He can smell hurry on a person. | Tight |
| J30 | dropoff, end | Teddy | To the second. Now, they're checking licences tonight, and I know where. | Breathing out |
| J30 | fail, too late | Teddy | He's got into somebody else's car. He hasn't noticed. | Quiet |
| J31 | offer, start | Nana | Colm cleans Ascendant's windows. Today he did one very slowly. There's not much money in it, but he does notice things. | Interested |
| J31 | pickup, start | Colm | You'd not believe what they leave on a desk. They think glass only works one way. | Easy, amused |
| J31 | drive, smooth:30 | Colm | Isn't that nice, now. I'm not used to being on the inside. | Content |
| J31 | dropoff, end | Colm | I do the cameras tomorrow. I might go heavy on the soap. | Innocent |
| J32 | offer, start | Nana | Bram's a nanny up in the Halo. A bear is missing, and nobody's sleeping. He's got half a fare and a very good heart. | Serious |
| J32 | pickup, start | Bram | Brown, one ear, answers to Minister. We definitely had him at lunch. | Very tired, very kind |
| J32 | stops, each | Bram | Not here, but the cleaner's seen him. The cleaner's always seen him. | Hopeful |
| J32 | stops, last | Bram | Good evening, Minister. You are in a great deal of trouble. | To a bear |
| J32 | dropoff, end | Bram | Asleep, both of them. Take my emergency bag. Biscuits, a blanket. It works on grown-ups too. | Whisper |
| J33 | offer, start | Nana | Ada cleans for Cassian Roe. She's just left by the back, with his bins. She can only pay half. I'd have done it for nothing. | Careful |
| J33 | pickup, start | Ada | Thirty years I've emptied that man's bins. Tonight he told me to put one back. | Steady, out of breath |
| J33 | escape, end | Ada | All this for paper. He shreds it in strips. Nobody's told him that's only a jigsaw. | Calm again |
| J33 | dropoff, end | Ada | I'll want a big table and some quiet nights. Take my pass, dear. They never look at the photograph. | Thoughtful |

</details>

## After the ending

**The Other Duchess**, **The Minister** and **Taking the Rubbish Out** need the old Halo, so they stop when mission 18 ends. These replace them.

| Job | Type | Fare | For | Journeys | Distance | Base pay |
|---|---|---|---|---|---|---|
| J34 **Wrong Direction** | Errands | Madame Oriel Vance | Velvet Table | 3 | 9.6–9.8 km | 1,440–1,450 |
| J35 **The Minister Stayed Behind** | Errands | Bram Tolle | The help | 4 | 6.7–6.8 km | 600–600 |
| J36 **Lesson One** | Quiet ride | Ada Finch | The help | 4 | 5.0–6.1 km | 300–330 |
| J37 **Light Reading** | Quiet ride | Ada Finch | The help | 8 | 4.7–6.1 km | 290–330 |

- **The first two happen once,** in either ending. A necklace can only be put back once.
- **Lesson One** needs the broadcast ending, and **Light Reading** needs the quiet one. They come round like any other job.
- **Upward Academy** has its door at the Wheel garden stop. It needs a sign, and no new building.
- **The Duchess** has rooms beside the Aviary.
- **Nana gives the reason after a broadcast,** and leaves it out after a quiet deal.

<details>
<summary>Lines</summary>

| Job | When | Who | Line | How |
|---|---|---|---|---|
| J34 | offer, start, if you broadcast it | Nana | Oriel Vance. She'd like to put a necklace back. I asked her twice, in case I'd misheard. | Enjoying it |
| J34 | offer, start, if you trade quietly | Nana | Oriel's asking for you. Up to the Halo, and down again. | Plain. She does not say why, or that she wondered |
| J34 | pickup, start | Oriel | We are breaking into a house to put something back. I have never done it in this direction. One feels quite ill. | Grand, and actually nervous |
| J34 | stops, last | Oriel | Every door was wide open. I picked a lock anyway. One has standards. | Getting back in, a little out of breath |
| J34 | dropoff, end | Oriel | On her pillow, in the pitch dark. My finest work, and nobody will ever know. It is unbearable. Good night, darling. | Desolate, and very proud |
| J35 | offer, start, if you broadcast it | Nana | Bram Tolle. The children are safe downstairs, and their bear isn't. It's half fare. I'd go. | Serious. It is a serious matter |
| J35 | offer, start, if you trade quietly | Nana | Bram needs a lift, there and back. It's only half fare. | Plain |
| J35 | pickup, start | Bram | We counted the children four times. Nobody counted the bear. It's all right, I've brought the night-light. It's a duck. | Very tired, very kind |
| J35 | stops, last | Bram | In the window, Minister, all by yourself. You were very brave. I'd have cried. I did, a bit, on the stairs. | To a bear, by the light of a duck |
| J35 | dropoff, end | Bram | I'll tell them he stayed behind to turn the lights out. Somebody had to. | Whisper, going in |
| J36 | offer, start | Nana | Ada Finch has a class to teach, at Upward Academy. It's half fare. She's bringing her own dustpan. | Proud of her |
| J36 | pickup, start | Ada | They've given me a room and forty chairs. I said, and who puts those away? | In her best coat. Not at all nervous |
| J36 | dropoff, end | Ada | Lesson one, dear. Find out the name of whoever does your bins. We may not get any further. | Getting out, with the dustpan |
| J37 | offer, start | Nana | Ada's finished work, and she'd like to go home. It's half fare. | Plain. She stops there |
| J37 | pickup, start | Ada | I used to empty that man's bins. Now I read them first. | Steady. A full bag on her knees |
| J37 | dropoff, end | Ada | Curtains, and a wine bill. Nothing yet. But he's never once looked up, dear, and I've got all year. | Folding the last page away |

</details>

## Pay

**Settled:** side job pay was roughly halved, because real distances made the first formula pay about 95,000 marks across the story and 40 side jobs, against a plan of 60,000. The average base is now about 650, and the total is about 65,000 with typical bonuses, before repairs and fines. The formula is in the [systems reference](../gameplay/systems-reference.md#money).

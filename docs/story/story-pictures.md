# Story pictures

Rules for the still pictures that tell the big moments between flying. Agreed for Acts 3 and 4. No pictures made yet.

**What each picture shows is in `content/stills.json`,** with how the camera moves and which lines play over it. To review it, use the page kept in `review-site/stills/`. After changing a picture, run `python3 review-site/stills/build.py` and publish the page again.

They are made in Blender on your computer, in the [game's own style](../production/art-production-and-steam.md#visual-style).

## Rules for every picture

- **Dell's face is never shown,** because the player chooses it. Use hands, a sleeve, or a hat and turned-up collar far away.
- **The back of Dell's head is used once,** in the first set. It has to be made again for each look.
- **The player's cab is never shown whole,** because players own different ones. An open door or a dashboard is enough. Where a whole cab must be seen, it is the Hackney.
- **One small movement each.** The camera drifts, pushes in or pulls back. People do not move, except for one small thing where the list says so.
- **Every one or two lines get a picture.** A longer talk may stay on one if nobody moves.
- **A picture with no line needs a reason to be there,** and stays for 6 seconds at most.
- **Words in a picture are a separate layer,** so they can be translated. They are listed under `words`. Everything else is too small or too turned away to read.
- **Never point out a link** between two scenes. If two pictures match, players may notice or not.

## Fields

| Field | Meaning |
|---|---|
| `lines` | The script lines that play over it, in order |
| `hold_s` | Seconds it stays with no line, or after its last one |
| `carries_on` | The line from the picture before is still playing |
| `dell` | How Dell appears: `hidden`, `hands`, `far` or `back` |
| `each_look` | Made once for each of Dell's looks |
| `only_if` | Shown only if this is true, such as `records_20` |
| `same_view_as` | Uses the same place and camera as another picture, so it is quicker to make |
| `words` | Words that must be readable |
| `note` | What to be careful about |

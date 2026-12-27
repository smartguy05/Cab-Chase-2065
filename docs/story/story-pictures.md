# Story pictures

Rules for the still pictures that tell the big moments between flying. Agreed for Acts 3 and 4. Every picture has been made, reviewed twice, enlarged and approved.

**What each picture shows is in `content/stills.json`,** with how the camera moves and which lines play over it. To review it, use the page kept in `review-site/stills/`. After changing a picture, run `python3 review-site/stills/build.py` and publish the page again.

They were made ahead of time with Codex image generation, in the [game's own style](../production/art-production-and-steam.md#visual-style), with heavier ink. OpenAI's [terms](https://openai.com/policies/row-terms-of-use/) say you own the output. Read them again before release, and declare the pictures as AI-made on Steam.

| Folder | What is in it |
|---|---|
| `art/stills/` | One file for each picture, as `still_<set>_<number>_v01.png`. The highest version is the approved one, so use that in the game. The number is its place in the set. Picture 2 of `S01_hired` has one for each look, ending `dell_1` to `dell_4` |
| `art/cast/` | One sheet for each character, used to keep faces the same. Approved |
| `art/billboards/` | The three Gleam adverts, and one for each of the other 14 advertisers. All approved and enlarged. So are six of the seven [easter eggs](../world/city.md). The old car advert has a second draft, with a car that looks like no real make, and is waiting for approval |

Words are left out of the pictures, because they are a separate layer. The files are in Git LFS: run `git lfs install` once before cloning, or `git lfs pull` afterwards.

**Reviews:** what I found in each picture is in `review-site/pictures/findings.json`, and on the page made by `python3 review-site/pictures/build.py`, which needs Pillow. If a picture changes later, save it as the next version, and keep the old one until the new one is approved. Every finding is dealt with. The page shows the newest version, which is the large one.

**Size:** the newest version of each story picture, character sheet and approved billboard is 2880 × 1920, or 1920 × 2880 for a tall one. Older versions are 1536 × 1024. They were enlarged on your computer with [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN) (model `realesrgan-x4plus`), which sharpens and does not redraw. Backgrounds that are meant to be out of focus were enlarged smoothly instead, because sharpening made them patchy. Enlarging also shifts plain colours a little, so the billboards, except Gleam, had their approved colours put back afterwards. The program's licence is MIT and the model's is BSD 3-Clause. Both allow use in a game that is sold. If a picture changes, enlarge the new version last.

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

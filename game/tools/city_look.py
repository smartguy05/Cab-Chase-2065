"""What the walls, the ground and the billboards of the city look like: code for Unreal's materials, used by import_city.py.

Heights are in floors, as everywhere: the Sump up to 120, the Shade to 350, the Middles to 600, the Glassline to 850, then the Halo.
"""

# Small helpers that each of these has at its beginning
TOOLS = """
struct FHelp
{
    float R(float3 p) { p = frac(p * float3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yzx + 33.33); return frac((p.x + p.y) * p.z); }
    float N(float2 p, float k)
    {
        float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f);
        return lerp(lerp(R(float3(i, k)), R(float3(i + float2(1, 0), k)), f.x), lerp(R(float3(i + float2(0, 1), k)), R(float3(i + 1, k)), f.x), f.y);
    }
    float F(float2 p, float k) { return 0.5 * N(p, k) + 0.3 * N(p * 2.7, k + 7) + 0.2 * N(p * 6.1, k + 13); }
    // 1 from a to b, with edges as soft as a pixel is wide
    float Bar(float x, float a, float b, float w) { return smoothstep(a - w, a + w, x) * (1 - smoothstep(b - w, b + w, x)); }
    // A light with a bad contact: mostly on, now and then off for a while. Never a quick strobe
    float Bad(float seed, float t)
    {
        float slow = N(float2(t * 0.23 + seed * 91, seed * 17), 3), quick = N(float2(t * 1.9 + seed * 53, seed * 7), 5);
        return slow > 0.42 ? 1 : smoothstep(0.25, 0.65, quick);
    }
};
FHelp H;
"""

# Inputs: L where on its own box, 0 to 1 for each side. Size, Seed and Kind of the box. W in the world, in metres. Up. Px how wide a pixel is, in metres. T.
WALL = TOOLS + """
float Floor = W.z / 3.5;
float Below = saturate((130 - Floor) / 30), Shade = saturate((365 - Floor) / 30) * (1 - Below), High = saturate((Floor - 595) / 12), Top = saturate((Floor - 845) / 12);
float Middle = saturate(1 - Below - Shade - High);
float2 A = abs(L.xy - 0.5);
bool SideX = A.x > A.y;
float Wide = SideX ? Size.y : Size.x, Across = (SideX ? L.y : L.x) * Wide, Face = SideX ? (L.x > 0.5 ? 1 : 2) : (L.y > 0.5 ? 3 : 4);
float2 At = float2(Across, W.z);
float Own = H.R(float3(Seed * 311, 5, 9)), Own2 = H.R(float3(Seed * 173, 21, 3));

// ---- What the wall is made of
float3 Brick = Own < 0.24 ? float3(0.24, 0.085, 0.05) : Own < 0.46 ? float3(0.075, 0.16, 0.135) : Own < 0.68 ? float3(0.36, 0.27, 0.17) : Own < 0.84 ? float3(0.30, 0.15, 0.075) : float3(0.17, 0.18, 0.19);
float3 Pipe = Own < 0.4 ? float3(0.035, 0.075, 0.06) : Own < 0.7 ? float3(0.055, 0.05, 0.07) : float3(0.07, 0.065, 0.055);
float3 Muck = Own < 0.5 ? float3(0.075, 0.05, 0.03) : float3(0.055, 0.05, 0.04);
float3 Steel = Own < 0.55 ? float3(0.10, 0.13, 0.16) : Own < 0.8 ? float3(0.035, 0.045, 0.06) : float3(0.33, 0.32, 0.29);
float3 Stone = Own < 0.6 ? float3(0.62, 0.58, 0.49) : float3(0.55, 0.56, 0.55);
float3 Wall = Brick * Middle + Pipe * Shade + Muck * Below + lerp(Steel, Stone, Top) * High;

float Bays = max(1, round(Wide / 4)), Bay = Across / Wide * Bays, BayM = Wide / Bays;
float2 Cell = floor(float2(Bay, Floor)), In = float2(frac(Bay) * BayM, frac(Floor) * 3.5);
float Pick = H.R(float3(Cell + 0.5, Seed * 97 + Face)), Pick2 = H.R(float3(Cell.yx + 0.5, Seed * 61 + Face)), Pick3 = H.R(float3(Cell + 7.5, Seed * 29 + Face));
float Near = saturate(1.6 - Px * 1.6), Soft = max(Px * 0.7, 0.015);
bool Roof = abs(Up) > 0.5;

// Storeys, seams and old plaster
float Edge = 1 - H.Bar(In.y, 0.16, 3.42, Soft);
float Course = 1 - H.Bar(frac(Floor / 8) * 28, 0.7, 28, Soft * 2);
float Rough = H.F(At * float2(0.35, 0.22), Seed * 50), Fine = H.F(At * float2(2.1, 2.3), Seed * 20);
Wall *= lerp(1, 0.72 + 0.56 * Rough, 1 - 0.75 * High) * lerp(1, 0.86 + 0.28 * Fine, Near * (1 - High * 0.6));
Wall *= 1 - 0.35 * Edge * Near * (1 - High);
Wall = lerp(Wall, lerp(Wall * 0.45, float3(0.62, 0.42, 0.14), Top), Course * (0.35 + 0.4 * High));

// ---- Windows. How wide and high they are, and how many are lit, says who lives there
float2 Low = float2(0.42, 0.75) * (Middle + Shade + Below) + lerp(float2(0.07, 0.35), float2(0.55, 0.45), Top) * High;
float2 Up2 = float2(BayM - 0.42, 2.85) * (Middle + Shade + Below) + lerp(float2(BayM - 0.07, 3.45), float2(BayM - 0.55, 3.2), Top) * High;
float There = step(Pick, Kind > 0.5 ? 0.25 : Middle * 0.94 + Shade * 0.5 + Below * 0.55 + High) * lerp(1, step(0.5, frac(Cell.x / 2)) * step(0.3, frac(Cell.y / 8)), Top);
float Glass = H.Bar(In.x, Low.x, Up2.x, Soft) * H.Bar(In.y, Low.y, Up2.y, Soft) * There;
float Bars = max(H.Bar(In.x, BayM / 2 - 0.05, BayM / 2 + 0.05, Soft), H.Bar(In.y, 2.2, 2.28, Soft) * (1 - High));
float Many = (Up2.x - Low.x) * (Up2.y - Low.y) / (BayM * 3.5) * There;
Glass = lerp(Many, Glass * (1 - Bars), Near);
float LitShare = Middle * 0.34 + Shade * 0.34 + Below * 0.10 + 0.07 * High;
float Lit = step(Pick2, LitShare);
// Whole floors of an office are lit together
Lit = lerp(Lit, step(H.R(float3(Cell.y, floor(Bay / 5), Seed * 41 + Face)), 0.13) * step(0.12, Pick2), High * (1 - Top));
float3 Warm = Pick3 < 0.55 ? float3(1, 0.62, 0.28) : Pick3 < 0.8 ? float3(1, 0.78, 0.5) : Pick3 < 0.9 ? float3(0.55, 0.85, 1) : float3(1, 0.4, 0.35);
float3 Acid = Pick3 < 0.4 ? float3(0.45, 1, 0.35) : Pick3 < 0.7 ? float3(0.62, 0.3, 1) : float3(1, 0.65, 0.3);
float3 Cool = Pick3 < 0.75 ? float3(0.7, 0.88, 1) : float3(1, 0.85, 0.62);
float3 Sick = Pick3 < 0.6 ? float3(0.95, 0.72, 0.2) : float3(0.5, 0.75, 0.3);
float3 LightOf = Warm * Middle + Acid * Shade + Sick * Below + lerp(Cool, float3(1, 0.83, 0.55), Top) * High;
// Curtains, and somebody's shelves
float Hang = saturate(H.Bar(In.x, Low.x, Low.x + (0.1 + 0.6 * Pick3) * (BayM / 2), 0.05) * step(0.35, H.R(float3(Cell, 77))));
LightOf *= lerp(1, 1 - 0.55 * Hang, Near) * lerp(1, 0.65 + 0.5 * H.N(In * 1.7 + Cell * 3, 2), Near);
// Down there hardly any light still works, and half of those have a bad contact
float Works = lerp(1, step(0.5, Pick3) > 0 ? H.Bad(Pick, T) : 0.8, saturate(Below + Shade * step(0.7, Pick)));
float3 Dark = lerp(float3(0.02, 0.028, 0.036), float3(0.05, 0.085, 0.115), High) ;
// Broken panes, and some that are boarded up
float Hole = Below * step(0.35, Pick2) * step(0.52, H.N(In * 1.9 + Cell * 5, 4));
float Boards = (Below * step(0.55, Pick3) + Shade * step(0.86, Pick3)) * step(0.12, frac(In.y * 2.2)) * Near;
Dark = lerp(Dark, 0.004, Hole);

float3 Colour = lerp(Wall, Dark, Glass);
Colour = lerp(Colour, float3(0.10, 0.065, 0.035) * (0.7 + 0.5 * Fine), Glass * Boards);
float Shine = Glass * (1 - Boards) * (1 - Hole);
Emit = LightOf * Lit * Works * Shine * (Middle * 0.34 + Shade * 0.6 + Below * 0.8 + High * 0.16);

// ---- Dirt: streaks under the windows, rust, and a tide line by the old ground
float Streak = H.N(float2(Across * 2.2, W.z * 0.09), Seed * 80) * H.N(float2(Across * 0.7, W.z * 0.05), 8);
float Dirt = saturate(Streak * 2.2 - 0.35) * (Middle * 0.55 + Shade * 0.8 + Below * 1.0 + High * 0.06);
Colour *= 1 - 0.75 * Dirt * (1 - 0.6 * Shine);
float Rusty = smoothstep(0.56, 0.72, H.F(At * float2(0.5, 0.17) + Seed * 30, 6)) * (Below * 0.85 + Shade * 0.45 + Middle * 0.12) * (1 - Shine);
Colour = lerp(Colour, float3(0.17, 0.055, 0.016) * (0.55 + 0.9 * Fine), Rusty);
float Fallen = Below * smoothstep(0.6, 0.66, H.F(At * 0.11 + Seed * 9, 11)) * (1 - Shine);
Colour = lerp(Colour, float3(0.028, 0.026, 0.024) + 0.05 * step(0.86, frac(At.y * 0.7 + Fine)), Fallen * 0.85);
float Tide = saturate((9 - W.z + 3 * Rough) / 4);
Colour = lerp(Colour, float3(0.018, 0.022, 0.012), Tide * 0.9);
float Slime = saturate(H.F(At * 0.4 + 3, 15) * 2 - 1) * saturate((60 - W.z) / 60);
Colour = lerp(Colour, float3(0.03, 0.06, 0.015), Slime * 0.7);

// ---- Graffiti. In groups with bare walls between them, on the walls that somebody could reach. Every piece in a group is another one
float2 Which = floor(float2(Across / 7, W.z / 6)), Spot = frac(float2(Across / 7, W.z / 6));
float2 Group = floor((Which + 0.5) / float2(6, 4)), InGroup = Which - Group * float2(6, 4);
float3 Key = float3(Group + 0.5, Seed * 53 + Face), TagA = float3(Which + 0.5, Seed * 37 + Face), TagB = float3(Which + 3.5, Seed * 19 + Face);
float Tagged = H.R(Key) < Below * 0.26 * saturate((420 - W.z) / 200 + 0.35) + Shade * 0.05 ? 1 : 0;
float2 Heart = float2(1.8 + 1.4 * H.R(Key + 5), 1 + H.R(Key + 9));
Tagged *= step(H.R(TagA), saturate(1.35 - length((InGroup - Heart) / float2(2.1, 1.5))) * 0.9);
float Sort = fmod(floor(H.R(Key + 13) * 53.99) + InGroup.x * 7 + InGroup.y * 17, 54);
float2 UV = float2(SideX == (L.x > 0.5 && SideX) || (!SideX && L.y < 0.5) ? Spot.x : 1 - Spot.x, 1 - Spot.y) - 0.5;
// No two are as large or as straight
float Big = 0.62 + 0.36 * H.R(TagB), Lean = (H.R(TagB + 7) - 0.5) * 0.45;
UV = float2(UV.x * cos(Lean) - UV.y * sin(Lean), UV.x * sin(Lean) + UV.y * cos(Lean)) / Big + 0.5;
Tagged *= step(max(abs(UV.x - 0.5), abs(UV.y - 0.5)), 0.485);
float2 Sheet = (float2(fmod(Sort, 9), floor(Sort / 9)) + clamp(UV, 0.01, 0.99)) / float2(9, 6);
float3 Spray = Texture2DSampleGrad(Tags, TagsSampler, Sheet, float2(Px / (63 * Big), 0), float2(0, Px / (36 * Big))).rgb;
float Ink = saturate(max(Spray.r, max(Spray.g, Spray.b)) * 3 - 0.25) * Tagged * HasTags * lerp(0.4, 1, H.R(TagB + 11));
Colour = lerp(Colour, Spray * 0.8 * (0.6 + 0.6 * Rough), Ink * 0.88);
Emit *= 1 - Ink;

// ---- Roofs
if (Roof)
{
    float2 P = W.xy;
    float Stain = H.F(P * 0.13, Seed * 13);
    Colour = lerp(lerp(float3(0.10, 0.10, 0.10), float3(0.42, 0.40, 0.35), Top), float3(0.05, 0.043, 0.032), saturate(Below + Shade * 0.7)) * (0.55 + 0.8 * Stain) * (0.9 + 0.2 * Fine);
    Colour *= 1 - 0.3 * Near * (1 - H.Bar(frac(P.x / 6) * 6, 0.05, 6, Soft)) - 0.3 * Near * (1 - H.Bar(frac(P.y / 6) * 6, 0.05, 6, Soft));
    Emit = 0;
    Shine = saturate(Below * smoothstep(0.5, 0.6, H.F(P * 0.09, 31)));
}
Smooth = saturate(lerp(lerp(0.86, 0.5, Below * saturate(Slime + Tide + 0.35 * Rough)), lerp(0.16, 0.08, High), Shine) - 0.35 * High * (1 - Shine) * (1 - Top));
Metal = High * (1 - Top) * (Shine * 0.35 + (1 - Shine) * 0.55);
return Colour;
"""

# The old ground. W in metres
GROUND = TOOLS + """
float2 P = W.xy;
float Big = H.F(P * 0.021, 3), Mid = H.F(P * 0.13, 9), Fine = H.F(P * 1.7, 5), Near = saturate(1.5 - Px * 2);
float3 Colour = lerp(float3(0.030, 0.028, 0.026), float3(0.062, 0.043, 0.024), smoothstep(0.35, 0.65, Big)) * (0.6 + 0.8 * Mid) * lerp(1, 0.65 + 0.7 * Fine, Near);
// Cracks, lines of old streets, and what the water leaves
float Crack = smoothstep(0.035, 0.0, abs(H.F(P * 0.19, 21) - 0.5)) * Near;
Colour *= 1 - 0.75 * Crack;
float Line = step(abs(frac(P.x / 64) - 0.5), 0.0024) * step(0.4, frac(P.y / 9)) + step(abs(frac(P.y / 64) - 0.5), 0.0024) * step(0.4, frac(P.x / 9));
Colour = lerp(Colour, float3(0.26, 0.22, 0.13), Line * step(0.48, Mid) * 0.6);
float Scrap = step(0.80, H.N(P * 1.3, 41)) * step(0.5, Mid) * Near;
float Sort = H.R(float3(floor(P * 1.3), 5));
Colour = lerp(Colour, Sort < 0.3 ? float3(0.24, 0.21, 0.17) : Sort < 0.5 ? float3(0.16, 0.035, 0.025) : Sort < 0.7 ? float3(0.03, 0.10, 0.12) : float3(0.12, 0.09, 0.05), Scrap * 0.8);
float Wet = smoothstep(0.47, 0.56, H.F(P * 0.045, 33));
float Oil = H.N(P * 0.6 + W.z, 51);
Colour = lerp(Colour, float3(0.008, 0.011, 0.007) + 0.012 * float3(Oil, 1 - Oil, 0.6), Wet * 0.94);
Smooth = lerp(0.93, 0.06 + 0.06 * Mid, Wet);
Metal = 0;
Emit = 0;
return Colour;
"""

# A billboard. UV of the picture, State 0 works, 1 half broken, 2 dead. Shape is its width and height in metres
BOARD = TOOLS + """
float2 U = UV;
float Tear = 0, On = 1;
// Slats from top to bottom turn over one after another, and there is another advert on their backs
float Every = 13 + 9 * frac(Seed * 5.3), Clock = T / Every + Seed * 17, Slats = max(5, round(Shape.x / 0.8)), Slat = floor(U.x * Slats);
float Since = frac(Clock) * Every - 0.9 * Slat / Slats, Over = saturate(Since / 0.55), Own = H.R(float3(Slat + 0.5, Seed * 53, 4));
// Broken ones stick. Some of their slats show the wrong side, some stopped halfway
if (State > 0.5) Over = Own < 0.72 ? 1 : Own < 0.86 ? 0 : 0.5 + 0.35 * sign(Own - 0.93);
float Side = fmod(floor(State > 0.5 ? Seed * 17 : Clock) + (Over > 0.5 ? 1 : 0), 2);
float Narrow = max(0.03, abs(cos(3.14159 * Over))), Along = (frac(U.x * Slats) - 0.5) / Narrow;
float Gone = step(0.5, abs(Along)), Seam = smoothstep(0.5, 0.46, abs(Along)) * 0.35 + 0.65;
U.x = (Slat + 0.5 + clamp(Along, -0.5, 0.5)) / Slats;
if (State > 0.5)
{
    // The picture slips to one side in bands
    float Band = floor(U.y * 14), Slip = H.N(float2(Band * 3 + Seed * 40, T * 0.35), 6);
    Tear = step(0.74, Slip) * (H.R(float3(Band, floor(T * 0.8), Seed * 90)) - 0.5) * 0.22;
    U.x = frac(U.x + Tear);
}
// Slowly closer and away again. The jumps at the edges of slats must not make it look for a smaller picture
float2 Dx = ddx(UV), Dy = ddy(UV), Z = (U - 0.5) * (0.955 + 0.045 * cos(T * 0.13 + Seed * 40)) + 0.5;
float Strip = 0.22;
float2 At = float2(U.x, saturate((U.y - 1 + Strip) / Strip)), Dxw = Dx / float2(1, Strip), Dyw = Dy / float2(1, Strip);
float3 Pic = Side < 0.5 ? Picture.SampleGrad(PictureSampler, Z, Dx, Dy).rgb : Picture2.SampleGrad(Picture2Sampler, Z, Dx, Dy).rgb;
float Ink = U.y < 1 - Strip ? 0 : Side < 0.5 ? Words.SampleGrad(WordsSampler, At, Dxw, Dyw).r : Words2.SampleGrad(Words2Sampler, At, Dxw, Dyw).r;
Pic = lerp(Pic, Side < 0.5 ? InkColour : InkColour2, Ink) * (1 - Gone) * Seam;
// The police take it over: panel after panel turns into a picture of the cab, and later back. Wanted is when that began, below 0 for back
float2 Panel = floor(UV * max(1, round(Shape / 2.5)));
const float Wanted = WantedTable.Load(int3(int(Board + 0.5) % 64, int(Board + 0.5) / 64, 0)).r;
if (Wanted != 0)
{
    float Share = saturate((T - abs(Wanted)) / 1.4);
    if (Wanted < 0) Share = 1 - Share;
    if (Share > 0 && H.R(float3(Panel + 0.5, Seed * 37)) <= Share)
    {
        float2 Room = float2(Shape.x, Shape.y * (1 - Strip)), Q = (float2(UV.x + Tear, UV.y / (1 - Strip)) - 0.5) * Room / min(Room.x, Room.y) + 0.5;
        float2 Qx = ddx(UV) * Room / min(Room.x, Room.y), Qy = ddy(UV) * Room / min(Room.x, Room.y);
        // Before the wall with the heights, as at any police station
        float Line = min(frac(Q.y * 8), 1 - frac(Q.y * 8)) / 8;
        Pic = lerp(float3(0.05, 0.10, 0.22), float3(0.26, 0.36, 0.55), smoothstep(0.006 + length(Qy), 0.004, Line)) * (0.75 + 0.25 * step(0.5, frac(Q.y * 4)));
        float4 Paint = CabPaint.SampleGrad(CabPaintSampler, saturate(Q), Qx, Qy);
        float3 Way = CabWay.SampleGrad(CabWaySampler, saturate(Q), Qx, Qy).rgb;
        // Nothing is behind the cab, and the corner tells how nothing looks
        float Is = max(smoothstep(0.0008, 0.003, max(Paint.r, max(Paint.g, Paint.b))), smoothstep(0.02, 0.06, length(Way - CabWay.SampleLevel(CabWaySampler, float2(0.01, 0.01), 0).rgb))) * step(abs(Q.x - 0.5), 0.499) * step(abs(Q.y - 0.5), 0.499);
        Pic = lerp(Pic, sqrt(saturate(Paint.rgb)) * (0.2 + 0.62 * saturate(dot(Way, normalize(CabLight)))), Is);
        if (U.y > 1 - Strip) Pic = lerp(float3(0.62, 0.02, 0.02), 0.95, WantedWords.SampleGrad(WantedWordsSampler, float2(UV.x + Tear, At.y), Dxw, Dyw).r);
    }
}
// It is made of those panels, and those of dots, as seen from close by
float2 Dot = frac(UV * Shape * 14) - 0.5;
float Close = saturate(1 - Px * 45);
float Lamp = lerp(1, saturate(1.5 - dot(Dot, Dot) * 5), Close);
float Which = H.R(float3(Panel + 0.5, Seed * 71));
if (State > 1.5) { On = Which > 0.965 ? 0.5 * H.Bad(Which * 9, T) : 0; }
else if (State > 0.5)
{
    On = Which < 0.3 ? 0 : Which < 0.5 ? H.Bad(Which * 7 + Seed, T) : 1;
    On *= 0.55 + 0.45 * H.Bad(Seed * 3, T * 0.8);
    if (Which > 0.5 && Which < 0.58) { Pic = Which < 0.54 ? float3(0.1, 0.9, 0.4) * Pic.g : Pic.rrr * float3(1, 0.2, 0.5); }
}
float Dirt = State > 0.5 ? H.F(UV * Shape * 0.35, Seed * 20) : 0;
Emit = Pic * Pic * Lamp * On * Power * (1 - 0.6 * Dirt);
Smooth = 0.35 + 0.5 * Dirt;
Metal = 0;
// What is switched off is a dark sheet, or an old poster that has faded
return (State > 1.5 ? lerp(Pic * float3(0.17, 0.14, 0.09), 0.012, step(0.45, frac(Seed * 7))) : 0.012) * (1 - 0.7 * Dirt);
"""

# A deck with a park on it, or the lawn on a roof. L where on its box, 0 to 1. Size in metres. Up 1 on top
PARK = TOOLS + """
float2 P = (L.xy - 0.5) * Size;
float Fine = H.F(W.xy * 1.7, 3), Broad = H.F(W.xy * 0.12, 21), Edge = min(Size.x / 2 - abs(P.x), Size.y / 2 - abs(P.y));
float Top = step(0.5, Up);
float Bend = (H.N(float2(P.x * 0.09, 4), 7) - 0.5) * 3, Bend2 = (H.N(float2(P.y * 0.09, 9), 8) - 0.5) * 3;
float Large = smoothstep(900, 1100, Size.x * Size.y);
float Path = max(smoothstep(1.5, 1.2, abs(P.y + Bend)), smoothstep(1.5, 1.2, abs(P.x + Bend2)));
Path = max(Path, smoothstep(6.6, 6.2, length(P))) * Large;
float Mown = 0.92 + 0.08 * sign(sin(P.x * 1.6));
float3 Grass = lerp(float3(0.045, 0.13, 0.022), float3(0.11, 0.21, 0.035), saturate(Broad * 1.6 - 0.3)) * (0.6 + 0.7 * Fine) * Mown;
Grass = lerp(Grass, float3(0.16, 0.15, 0.05), smoothstep(0.62, 0.8, Broad) * 0.5);
float3 Gravel = float3(0.42, 0.36, 0.27) * (0.7 + 0.5 * Fine);
float3 Stone = float3(0.40, 0.38, 0.34) * (0.65 + 0.5 * H.F(float2(W.x + W.y, W.z) * 0.6, 12));
float3 C = lerp(Grass, Gravel, Path);
C = lerp(C, Stone, smoothstep(0.55, 0.45, Edge));
Emit = 0;
Smooth = 0.92;
Metal = 0;
return lerp(Stone * (Up < -0.5 ? 0.45 : 0.8), C, Top);
"""

# One of the nine murals to collect, on the sheet with all of them. Which 0 to 8. Its paint glows a little, so that somebody can find it down there
MURAL = TOOLS + """
float2 Cell = float2(fmod(Which, 3), floor(Which / 3));
float4 Paint = Texture2DSampleBias(Sheet, SheetSampler, (Cell + clamp(UV, 0.01, 0.99)) / 3, -0.5);
float Rough = H.F(UV * 14, Which * 7 + 3), Gone = smoothstep(0.6, 0.7, H.F(UV * 9, Which * 5 + 40));
float Dry = Paint.a * (1 - 0.75 * Gone);
// Brolly first rolls the wall dark, with a ragged edge
float2 Far = abs(UV - 0.5) * 2;
float Edge = max(Far.x, Far.y) + 0.22 * (H.F(UV * 6, Which * 3 + 11) - 0.5) + 0.1 * (H.N(UV * float2(4, 60), Which + 2) - 0.5);
float3 C = lerp(0.012 + 0.018 * Rough, Paint.rgb * (0.65 + 0.5 * Rough), Dry);
Mask = 1 - smoothstep(0.86, 0.92, Edge) > 0.05 + 0.9 * InterleavedGradientNoise(Parameters.SvPosition.xy, View.StateFrameIndexMod8) ? 1 : 0;
Emit = C * 0.10;
Smooth = 0.7;
Metal = 0;
return C * 0.8;
"""

# Parts of walls and litter, which a model file already gave colours. Floor, Mine a number of its own, 0 to 1
AGED_PAINT = TOOLS + """
float Below = saturate((130 - W.z / 3.5) / 30), Shade = saturate((365 - W.z / 3.5) / 30) * (1 - Below);
float2 At = float2(W.x + W.y, W.z);
float Rough = H.F(At * float2(0.8, 0.5), Mine * 40), Rusty = smoothstep(0.5, 0.68, H.F(At * float2(1.1, 0.5), 6 + Mine * 9)) * (Below * 0.9 + Shade * 0.35);
float3 C = Own * lerp(1, 0.35 + 0.5 * Rough, Below) * lerp(1, 0.65 + 0.4 * Rough, Shade);
C = lerp(C, dot(C, 0.33) * float3(1.1, 0.95, 0.7), Below * 0.45);
return lerp(C, float3(0.15, 0.05, 0.015) * (0.5 + Rough), Rusty * 0.8);
"""
AGED_LIGHT = TOOLS + """
float Below = saturate((130 - W.z / 3.5) / 30), Shade = saturate((365 - W.z / 3.5) / 30) * (1 - Below);
float Dead = Below * 0.55 + Shade * 0.18, Bad = Dead + Below * 0.3 + Shade * 0.2;
return Own * (Mine < Dead ? 0.0 : Mine < Bad ? H.Bad(Mine * 5, T) : 1.0);
"""

# Traffic too far away to be there. A bar as long as its piece of the lane becomes one light that flies along it.
# Inputs: L where on its own bar, in its lengths. D along the bar, in the world. W in the world, in centimetres. Start 0 to 1. Speed, Long, LightM and NearM in metres. T.
STREAM_MOVE = """
float3 Way = normalize(D);
float Along = (frac(Start + T * Speed / max(Long, 1)) - 0.5) * Long;
float3 By = Way * (Along + L.x * (LightM - Long)) * 100;
// Nearer than this is the real traffic. The whole light decides together, from its middle, and then shrinks to nothing.
// When each corner decided for itself and dropped out of sight, a light at the edge became a bar kilometres tall
return distance(Pivot + Way * Along * 100, Cam) < NearM * 100 ? Pivot - W : By;
"""

# White from ahead, red from behind
STREAM_GLOW = """
float Towards = dot(normalize(D), normalize(Eye));
return lerp(float3(1, 0.035, 0.02) * 0.7, float3(1, 0.86, 0.66), smoothstep(-0.15, 0.15, Towards)) * Power;
"""

# Smoke and fire, on a ball. N the way its surface faces, V the way to the eye. Heat 1 for fire, 0 for smoke. Thick 0 to 1. Far in metres
PUFF = TOOLS + """
float Face = saturate(dot(N, V));
float Lump = H.F(float2(N.x + N.z * 0.8, N.y - N.z * 0.7) * 1.7 + float2(Seed * 7.3, Seed * 3.1 - T * 0.5), Seed);
float Soft = pow(Face, 1.6) * smoothstep(0.18, 0.72, Lump * 0.75 + Face * 0.45);
// Nothing hangs right before the camera
Opacity = saturate(Soft * Thick * 2.4) * smoothstep(3, 9, Far);
float3 Fire = lerp(float3(0.75, 0.05, 0.003), float3(1.0, 0.36, 0.04), saturate(Face * Lump * 2.4 * Heat - 0.15));
// Below 0 it is smog that somebody tore open, a little paler than what hangs there
if (Heat < -0.5) return float3(0.105, 0.125, 0.118) * (0.55 + 0.9 * Lump);
return lerp(float3(0.014, 0.014, 0.016) * (0.4 + 1.3 * Lump), Fire * Power, smoothstep(0.08, 0.6, Heat));
"""

# The beam of a searchlight in smog. L where in the cone, in centimetres, with the lamp at the top. Long how far it reaches now, Most at most, Glows how far away it can be seen
BEAM = TOOLS + """
float Along = (50 - L.z) / 100 * Long;
float Edge = pow(saturate(abs(dot(N, V))), 2.2) * 1.3;
float Dust = 0.65 + 0.7 * H.F(float2(W.x + W.z * 0.6, W.y - W.z * 0.8) * 0.09 + float2(T * 0.25, -T * 0.12), 3);
float Out = 0.12 + 0.88 * pow(saturate(1 - Along / Most), 1.6);
float Ends = saturate((Behind - Far) / 4) * smoothstep(2, 14, Far) * (1 - smoothstep(Glows * 0.7, Glows, Far));
return float3(0.78, 0.92, 1.0) * Edge * Dust * Out * Ends * Power;
"""

# Falling waste water on a flat sheet. W in the world, in metres. U across the sheet and down it, 0 to 1. Far and Behind in metres
WATER = TOOLS + """
float X = U.x * Wide + Seed * 37, Fast = 24 + 5 * Seed;
// Long threads that come down, thick ones slower than thin ones, and the whole sheet swings a little
X += 0.7 * sin(W.z * 0.05 + T * 1.1) + 0.25 * sin(W.z * 0.21 + T * 2.3);
float Threads = 0.55 * H.N(float2(X * 0.45, W.z * 0.035 + T * Fast * 0.035), Seed) + 0.3 * H.N(float2(X * 1.7, W.z * 0.13 + T * Fast * 0.13), Seed + 3) + 0.15 * H.N(float2(X * 5.1, W.z * 0.3 + T * Fast * 0.33), Seed + 9);
float Foam = pow(smoothstep(0.42, 0.74, Threads + 0.2 * smoothstep(Tall - 75, Tall, U.y * Tall) + 0.12 * (H.N(float2(X * 2.3, W.z * 0.35 + T * Fast * 0.35), Seed + 21) - 0.5)), 1.5);
float Sides = smoothstep(0, 0.07, U.x + 0.05 * (Threads - 0.5)) * smoothstep(0, 0.07, 1 - U.x + 0.05 * (Threads - 0.5));
Opacity = saturate(smoothstep(0.2, 0.5, Threads) * 0.72 + Foam * 0.3) * Sides * smoothstep(0, Lip, U.y * Tall) * smoothstep(1, 6, Far) * saturate((Behind - Far) / 1.5);
return lerp(float3(0.011, 0.0095, 0.006), float3(0.24, 0.23, 0.19), Foam) * (0.7 + 0.6 * Threads) * Power;
"""

# A light far off in the smog: a glow without a shape, over a ball. Far and Behind in metres. Seen from how far, and gone nearer than Near, where the lamp itself is seen
GLOW = """
float Face = saturate(dot(N, V));
float Ends = smoothstep(Near, Near * 3, Far) * (1 - smoothstep(Seen * 0.6, Seen, Far))
    // A wall hides it only if the wall itself shows. Further off, the smog before it glows
    * lerp(saturate((Behind - Far) / 5), 1, smoothstep(45, 120, Behind));
return Colour * pow(Face, 3.4) * Ends * Power;
"""

# Somebody who stands or sits, not quite still. L where on the person, in centimetres. O the middle of the person in the world, in metres. AX and AY their own sides. Walk is 0 for who stands, 1 for who walks, and more for who runs
PERSON_MOVE = TOOLS + """
float Mine = H.R(floor(O * 3) + 0.5), Up = L.z / 100, Clock = T * (0.8 + 0.4 * Mine) + Mine * 97;
// From one leg to the other, and breathing
float Lean = smoothstep(0.25, 1.7, Up) * 8 * (H.N(float2(Clock * 0.35, 1), 5) - 0.5) * 2;
float Breath = smoothstep(0.9, 1.35, Up) * 0.6 * sin(Clock * 1.7);
// Now and then a look to one side
float Look = (smoothstep(0.55, 0.7, H.N(float2(Clock * 0.3, 7), 9)) - smoothstep(0.55, 0.7, H.N(float2(Clock * 0.3, 19), 11))) * 0.85 * smoothstep(0.95, 1.6, Up);
float2 Turned = float2(L.x * cos(Look) - L.y * sin(Look), L.x * sin(Look) + L.y * cos(Look)) - L.xy;
// Whoever walks: one leg forward and the other back, the arms against them, and a foot is up while it comes forward. They look at their own +Y
float Goes = saturate(Walk), Runs = saturate((Walk - 1) * 2), Pace = T * lerp(9, 15, Runs) + Mine * 6.283;
float Side = clamp(L.x / 3, -1, 1), Long = lerp(0.34, 0.5, Runs);
float Leg = Side * sin(Pace) * max(0, 0.9 - Up) * Long * 100;
float Arm = -Side * sin(Pace) * max(0, 1.42 - Up) * lerp(0.4, 0.75, Runs) * 100 * smoothstep(17, 23, abs(L.x)) * smoothstep(0.6, 0.75, Up);
float Lift = max(0, Side * cos(Pace)) * (1 - smoothstep(0.05, 0.6, Up)) * lerp(9, 22, Runs) - abs(sin(Pace)) * 3 * smoothstep(0.3, 0.9, Up);
return AX * (Turned.x + Lean * (1 - Goes * 0.7)) + AY * (Turned.y + Breath + Goes * (Leg + Arm)) + float3(0, 0, Goes * Lift);
"""

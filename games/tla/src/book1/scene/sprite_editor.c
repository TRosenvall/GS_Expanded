// The editor build's sprite editor (GS_BIGSAVE; docs/editing-maps-by-hand.md, "The sprite
// editor"; book1/map_edits.h, "The redrawn sprite frames"), a scene of its own opened from
// Extras. A browser of the sprite bank's rows: the pad's left and right choose the sprite, up and
// down the animation, L and R the frame within it; the frame is shown enlarged and at its own
// size. A opens the frame in the drawing screen (the tile pixel editor's keys); B takes the frame
// shown as a source and SELECT loads the source into the frame shown, with its colours matched
// to the sprite's own or as they are. A frame that was drawn is kept on the cartridge as a
// record, which the field draws in place of the ROM's picture (fdSpriteComposePicture).
//
// The screen is the scene's own, in mode 1: the windows stay on background 0; background 2,
// which that mode scales, shows a map of one tile a pixel, each tile a square of one colour, so
// the frame can be shown at any whole size; background 1 shows the frame itself in tiles of 256
// colours, and the row of colours being drawn with. The backgrounds' palette is given the
// sprites' 224 colours for the while. The ordinary build's scene only goes back to the File
// Screen; nothing opens it.

#include "game/game.h"
#include "field/field.h"
#include "field/field_engine.h"
#include "field/field_engine_script.h"
#include "field/script_inline.h"
#include "field/map_grid.h"
#include "window/screens.h"
#include "window/window.h"
#include "book1/map_edits.h"
#include "sdk/bigsave.h"

extern char           SceneIdSpriteEditor;
extern SCENE_ENTRANCE SceneEntrances[];
extern Uint32         SceneExits[];
extern ACTOR_PLACE    ActorPlacements[];
extern CUE            SceneCues[];

const SCENE_ENTRANCE *scGetEntrances(void)
{
    return SceneEntrances;
}

const SCENE_REGION *scGetExitRegions(void)
{
    return 0;
}

const Uint32 *scGetExits(void)
{
    return SceneExits;
}

const ACTOR_PLACE *scGetActorPlacements(void)
{
    return ActorPlacements;
}

const CUE *scGetCues(void)
{
    return SceneCues;
}

Sint32 scPrepareMap(void)
{
    return 0;
}

#if GS_BIGSAVE
#include "sprite_editor_names.inc"

MAP_SPRITE_ENTRY *scMapSpriteFindRow(Uint32 sprite, Uint32 picture);
Sint32            scMapSpriteRead(const MAP_SPRITE_ENTRY *entry, MAP_SPRITE *head, Uint8 *data);
Sint32            scMapSpritePut(const MAP_SPRITE *head, const Uint8 *data, Sint32 remove);
void              scMapSpriteRoom(Uint32 *room);
Uint32            scMapSpriteHash(const Uint8 *pixels, Uint32 size);
Uint8            *scSpriteDecompressLZ(const Uint8 *src, Uint8 *dest);
Uint8            *scMapAnimScript(Uint32 sprite, Uint32 animation);
Uint32            scMapAnimHash(const Uint8 *script);
MAP_SPRITE_ENTRY *scMapSpriteFindScript(Uint32 sprite, Uint32 animation);

// The most pixels a frame has here (64 by 64), the colours a pixel can be (the sprites' basic
// palettes: 0 is clear), and how a picture is packed (field_sprite_draw.c): a byte a pixel, a
// byte over 223 that many clear pixels less 223, a zero byte the end.
#define FRAME_MAX     4096
#define COLOURS       224
#define RUN_FIRST     224
#define RUN_MOST      32
// The screen: the panel's rows of tiles at the top, the enlarged view under it on the left, and
// on the right the frame at its own size and the colours.
#define PANEL_ROWS    7
#define VIEW_TOP      (PANEL_ROWS * 8)
#define VIEW_WIDTH    128
#define VIEW_HEIGHT   (DISPLAY_HEIGHT - VIEW_TOP)
#define SIDE_COLUMN   17
#define SIDE_ROW      7
#define SWATCH_ROW    16
// The browser's small window, under the frame at its own size.
#define INFO_COLUMN   16
#define INFO_ROW      15
// Background 1's and 2's tiles: one of each colour, the mark under the colour chosen, and from
// 256 on the frame's own pixels.
#define TILE_MARK     224
#define TILE_FRAME    256
#define SOLID_TILES   ((Uint16 *)BG_CHAR_BLOCK(1))
#define VIEW_MAP      ((Uint16 *)BG_SCREEN_BLOCK(20)) // 64 by 64 tiles, a byte each
#define SIDE_MAP      ((Uint16 *)BG_SCREEN_BLOCK(28))
#define VIEW_MAP_SIDE 64
// The palette as the enlarged layer shows it to choose from: 16 colours a row.
#define PICK_ZOOM     7

// The facing tables with more than one picture (field_internal.h, ANIMATION_FACING_KIND).
enum
{
    ANIM_FACING_FRONT_BACK         = 2,
    ANIM_FACING_THREE_PICTURES     = 3,
    ANIM_FACING_FIVE_PICTURES      = 5,
    ANIM_FACING_EIGHT_PICTURES     = 8,
    ANIM_FACING_TWO_PART           = 20,
    ANIM_FACING_FRONT_BACK_SWAPPED = 22
};

enum
{
    PUT_KEPT,
    PUT_FAILED,
    PUT_NO_ROOM
};

// The buffers, of FRAME_MAX bytes each (the heap's): the frame as shown or drawn, as it was
// when the drawing screen opened, the ROM's own, the frame taken as a source, and room to pack
// and unpack one in.
static Uint8      *Work, *Opened, *Rom, *Taken, *Packed;
static Sint32      TakenWidth, TakenHeight; // 0: nothing taken
static Sint32      Sprite, Owner, Animation, Frame;
static Sint32      FramesListed;
static Sint32      Picture;
static Sint32      Redrawn; // the frame shown is the store's record
// The picture shown is one an added animation added (the sheet has none of that number): the
// record's kind, MAP_SPRITE_KIND_ADDED(its animation), or 0.
static Sint32      Added;
static Sint32      Width, Height;
static Sint32      Zoom, OriginX, OriginY; // the enlarged view: screen pixels a pixel, its first column and row
static Uint8       Frames[256];            // the animation's pictures, in the order L and R go through
static Uint8       FrameFacing[256];       // each one's facing, a place in FacingNames (0: none)
static WINDOW     *Info;                   // the browser's small window under the frame at its own size
static Uint32      KeysLast, KeysChord;
static WINDOW     *Panel;
static const char *Notice;
static char        Line[64];
static char        NoticeLine[48];
static char        StatusLine[48];

static const ANIMATION_METADATA *edMetadata(Sint32 sprite)
{
    return &SpriteAnimationMetadata[sprite];
}

static char *edPutString(char *out, const char *text)
{
    while (*text)
        *out++ = *text++;
    return out;
}

static char *edPutNumber(char *out, Uint32 value)
{
    char   digits[6];
    Sint32 count = 0;

    do
    {
        digits[count++] = '0' + value % 10;
        value          /= 10;
    } while (value != 0);
    while (count > 0)
        *out++ = digits[--count];
    return out;
}

// L and R as they are let go, unless another button went down while one was held (the local
// maps' editor's edLift).
static Uint32 edLift(Uint32 keys, Uint32 push)
{
    Uint32 lift = KeysLast & ~keys & (KEY_L | KEY_R);

    KeysLast = keys;
    if ((push & (KEY_A | KEY_B | KEY_SELECT | KEY_START | KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN))
        && (keys & (KEY_L | KEY_R)))
        KeysChord = 1;
    if (KeysChord)
        lift = 0;
    if (!(keys & (KEY_L | KEY_R)))
        KeysChord = 0;
    return lift;
}

// Whether the editor shows a row: a sprite with pictures of its own kind in the ROM.
static Sint32 edShown(Sint32 sprite)
{
    const ANIMATION_METADATA *metadata = edMetadata(sprite);

    return SpritePictureCounts[sprite] != 0 && metadata->width != 0 && metadata->pictures != NULL
        && metadata->width * metadata->height <= FRAME_MAX && (metadata->width & 7) == 0
        && (metadata->height & 7) == 0;
}

// The ROM's own picture of a sprite, unpacked into `out` (the sprite's width times its height,
// cleared first). Returns 0 for a picture that is none.
static Sint32 edRomFrame(Sint32 sprite, Sint32 picture, Uint8 *out)
{
    const ANIMATION_METADATA *metadata = edMetadata(sprite);
    Uint32                    size     = metadata->width * metadata->height;
    const Uint8              *from;
    Uint32                    at = 0;
    Uint32                    i, value;

    for (i = 0; i < size; i++)
        out[i] = 0;
    if (picture >= SpritePictureCounts[sprite] || metadata->pictures[picture] == NULL)
        return 0;
    from = metadata->pictures[picture];
    if (metadata->pictureCodec == 1)
    {
        syDecompressTaggedLZ(from, out);
        return 1;
    }
    if (metadata->pictureCodec == 3)
        from = scSpriteDecompressLZ(from, Packed);
    while ((value = *from++) != 0)
    {
        if (value >= RUN_FIRST)
            at += value - (RUN_FIRST - 1);
        else
        {
            if (at < size)
                out[at] = value;
            at++;
        }
    }
    return 1;
}

// Unpacks a record's frame.
static void edUnpack(const Uint8 *from, Uint8 *out, Uint32 size)
{
    Uint32 at = 0;
    Uint32 i, value;

    for (i = 0; i < size; i++)
        out[i] = 0;
    while ((value = *from++) != 0)
    {
        if (value >= RUN_FIRST)
            at += value - (RUN_FIRST - 1);
        else
        {
            if (at < size)
                out[at] = value;
            at++;
        }
    }
}

// Packs a frame into Packed. Returns its length, the end's byte counted, or 0 when it is more
// than a record holds.
static Uint32 edPack(const Uint8 *pixels, Uint32 size)
{
    Uint32 length = 0;
    Uint32 i      = 0;

    while (size != 0 && pixels[size - 1] == 0)
        size--;
    while (i < size)
    {
        if (length >= MAP_SPRITE_DATA_MAX - 1)
            return 0;
        if (pixels[i] == 0)
        {
            Uint32 run = 0;

            while (i < size && pixels[i] == 0 && run < RUN_MOST)
            {
                run++;
                i++;
            }
            Packed[length++] = RUN_FIRST - 1 + run;
        }
        else
            Packed[length++] = pixels[i] < COLOURS ? pixels[i] : 1, i++;
    }
    Packed[length++] = 0;
    return length;
}

// The facings: which picture of a step a sprite shows for each way it faces, counted from the
// step's own (field/facing.c's tables; a mirrored facing is the same picture, drawn the other
// way round, so the west side is the east's). The order the editor goes through them, each a
// picture's place after the step's and its name's place in FacingNames.
static const char *const FacingNames[] = {
    "", "S", "SE", "E", "NE", "N", "NW", "W", "SW", "Front", "Side", "Back",
};
// (Five pictures: the step's is the south-east, then east, north-east, south, north.)
static const Uint8 FacingFive[5][2]  = {{3, 1}, {0, 2}, {1, 3}, {2, 4}, {4, 5}};
// (Three: front, a little to one side; side; back.)
static const Uint8 FacingThree[3][2] = {{0, 9}, {1, 10}, {2, 11}};
static const Uint8 FacingTwo[2][2]   = {{0, 9}, {1, 11}};
static const Uint8 FacingEight[8][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}, {5, 6}, {6, 7}, {7, 8}};
static const Uint8 FacingOne[1][2]   = {{0, 0}};

// How many pictures a step has by its facing table's kind, and the facings in the editor's
// order.
static Sint32 edFacings(Uint32 kind, const Uint8 (**facings)[2])
{
    if (kind == ANIM_FACING_FIVE_PICTURES)
    {
        *facings = FacingFive;
        return 5;
    }
    if (kind == ANIM_FACING_THREE_PICTURES)
    {
        *facings = FacingThree;
        return 3;
    }
    if (kind == ANIM_FACING_EIGHT_PICTURES)
    {
        *facings = FacingEight;
        return 8;
    }
    if (kind == ANIM_FACING_FRONT_BACK || kind == ANIM_FACING_TWO_PART || kind == ANIM_FACING_FRONT_BACK_SWAPPED)
    {
        *facings = FacingTwo;
        return 2;
    }
    *facings = FacingOne;
    return 1;
}

// The script the game plays for an animation of the sprite shown: the one the editor gave it,
// or the ROM's.
static const Uint8 *edScript(Sint32 animation)
{
    const ANIMATION_METADATA *metadata = edMetadata(Sprite);
    const Uint8              *added    = scMapAnimScript(Sprite, animation);

    if (added != NULL)
        return added;
    return metadata->animation != NULL ? metadata->animation[animation] : NULL;
}

// Whether the sprite shown has a picture of that number: in the ROM's list, or after it as a
// record of an added animation.
static Sint32 edPictureThere(Sint32 picture)
{
    if (picture < SpritePictureCounts[Sprite])
        return edMetadata(Sprite)->pictures[picture] != NULL;
    return scMapSpriteFindRow(Owner, picture) != NULL;
}

// The pictures of the sprite's animation `Animation` into Frames, a facing at a time: for each
// facing in turn, each step of the script, each picture once. The animation after the sprite's
// last is all the pictures of its list.
static void edListFrames(void)
{
    const ANIMATION_METADATA *metadata = edMetadata(Sprite);
    Sint32                    count    = SpritePictureCounts[Sprite];
    Uint8                     seen[32];
    Uint8                     steps[64][2]; // a step's picture and its facing table's kind
    const Uint8              *script;
    Uint32                    kind = metadata->drawKind;
    Sint32                    stepCount = 0;
    Sint32                    i, place;

    FramesListed = 0;
    for (i = 0; i < 32; i++)
        seen[i] = 0;
    if (Animation >= metadata->animationCount || (script = edScript(Animation)) == NULL)
    {
        for (i = 0; i < count; i++)
        {
            if (metadata->pictures[i] != NULL)
            {
                FrameFacing[FramesListed] = 0;
                Frames[FramesListed++]    = i;
            }
        }
        return;
    }
    for (i = 0; i < 200 && stepCount < 64; i++)
    {
        Uint32 command  = script[i * 2];
        Uint32 argument = script[i * 2 + 1];

        if (command == ANIMCMD_END || command == ANIMCMD_HOLD || command == ANIMCMD_JUMP || command == ANIMCMD_PLAY)
            break;
        if (command == ANIMCMD_SET_KIND)
            kind = argument;
        if (command >= ANIMCMD_END)
            continue;
        steps[stepCount][0] = command;
        steps[stepCount][1] = kind;
        stepCount++;
    }
    for (place = 0; place < 8; place++)
    {
        for (i = 0; i < stepCount; i++)
        {
            const Uint8 (*facings)[2];
            Sint32       most, picture;

            most = edFacings(steps[i][1], &facings);
            if (place >= most)
                continue;
            picture = steps[i][0] + facings[place][0];
            if (picture >= 239 || !edPictureThere(picture) || (seen[picture >> 3] >> (picture & 7) & 1))
                continue;
            seen[picture >> 3]        |= 1 << (picture & 7);
            FrameFacing[FramesListed]  = facings[place][1];
            Frames[FramesListed++]     = picture;
        }
    }
}

// The frames of the facing that frame `frame` is of: the first's number; *length takes how many.
static Sint32 edFacingRun(Sint32 frame, Sint32 *length)
{
    Sint32 first = frame;
    Sint32 last  = frame;

    while (first > 0 && FrameFacing[first - 1] == FrameFacing[frame])
        first--;
    while (last + 1 < FramesListed && FrameFacing[last + 1] == FrameFacing[frame])
        last++;
    *length = last - first + 1;
    return first;
}

// What an animation's number is called on the sprite shown: 0 nothing, 1 the table's name but
// the sheet may draw something else there, 2 surely (sprite_editor_names.inc).
static Sint32 edAnimationNamed(Sint32 animation, const char **name)
{
    Uint32 set   = SpriteAnimSet[Sprite];
    Uint32 table = set >= SPRITE_ANIM_OWN ? set - SPRITE_ANIM_OWN + 1 : 0;

    if (set == 0 || (Uint32)animation >= SpriteAnimTables[table].count
        || SpriteAnimTables[table].names[animation][0] == 0)
        return 0;
    *name = SpriteAnimTables[table].names[animation];
    // (An animation the editor gave the sheet is the leader's pose.)
    if (scMapAnimScript(Sprite, animation) != NULL)
        return 2;
    if (set >= SPRITE_ANIM_OWN || animation <= 4)
        return 2;
    if (set == SPRITE_ANIM_PERSON)
        return 0;
    if (Sprite == SPRITE_ANIM_LEADER_ROW)
        return 2;
    if (animation > SPRITE_ANIM_PARTY_MOST)
        return 0;
    return (SpritePartySure[Sprite] >> animation & 1) ? 2 : 1;
}

// The animation's name after its number: " Walk"; " Look Around?" where the sheet may draw
// another pose under that number; and for a number whose script another number has too, that
// number first, " =17 Cast" (the one surely named, else the lowest).
static char *edPutAnimationName(char *out)
{
    const ANIMATION_METADATA *metadata = edMetadata(Sprite);
    const char               *name     = 0;
    Sint32                    sure     = edAnimationNamed(Animation, &name);
    Sint32                    other    = -1;
    Sint32                    b;

    if (sure != 2)
    {
        for (b = 0; b < metadata->animationCount; b++)
        {
            const char *otherName;

            if (b == Animation || metadata->animation[b] != metadata->animation[Animation])
                continue;
            if (edAnimationNamed(b, &otherName) == 2)
            {
                other = b;
                break;
            }
            if (other < 0 && b < Animation)
                other = b;
        }
    }
    if (other >= 0)
    {
        out  = edPutString(out, " =");
        out  = edPutNumber(out, other);
        sure = edAnimationNamed(other, &name);
    }
    if (sure != 0)
    {
        *out++ = ' ';
        out    = edPutString(out, name);
        if (sure == 1)
            *out++ = '?';
    }
    if (scMapAnimScript(Sprite, Animation) != NULL)
        out = edPutString(out, " (added)");
    return out;
}

// Writes one tile-map byte of the enlarged layer (VRAM takes halfwords).
static void edViewPoke(Sint32 x, Sint32 y, Uint32 tile)
{
    Uint16 *at    = &VIEW_MAP[(y * VIEW_MAP_SIDE + x) >> 1];
    Uint32  shift = (x & 1) * 8;

    *at = (*at & ~(0xff << shift)) | tile << shift;
}

// Sets the enlarged layer's scale and where it starts: `zoom` screen pixels a tile, the tile
// (originX, originY) at the view's top left.
static void edViewPlace(Sint32 zoom, Sint32 originX, Sint32 originY)
{
    Sint32 step = (8 * 256 + zoom - 1) / zoom;

    REG_BG2PA = step;
    REG_BG2PB = 0;
    REG_BG2PC = 0;
    REG_BG2PD = step;
    REG_BG2X  = originX * 8 * 256;
    REG_BG2Y  = originY * 8 * 256 - VIEW_TOP * step;
}

// The frame in Work on the enlarged layer, and at its own size beside it.
static void edShowFrame(void)
{
    Uint16 *tiles = SOLID_TILES + TILE_FRAME * 32;
    Sint32  x, y, i;

    for (i = 0; i < VIEW_MAP_SIDE * VIEW_MAP_SIDE / 2; i++)
        VIEW_MAP[i] = 0;
    for (y = 0; y < Height; y++)
    {
        for (x = 0; x < Width; x += 2)
            VIEW_MAP[(y * VIEW_MAP_SIDE + x) >> 1] = Work[y * Width + x] | Work[y * Width + x + 1] << 8;
    }
    for (y = 0; y < Height; y++)
    {
        for (x = 0; x < Width; x += 2)
            tiles[((y >> 3) * 8 + (x >> 3)) * 32 + (y & 7) * 4 + ((x & 7) >> 1)] =
                Work[y * Width + x] | Work[y * Width + x + 1] << 8;
    }
    for (y = 0; y < 8; y++)
    {
        for (x = 0; x < 8; x++)
            SIDE_MAP[(SIDE_ROW + y) * 32 + SIDE_COLUMN + x] =
                x < Width / 8 && y < Height / 8 ? TILE_FRAME + y * 8 + x : 0;
    }
}

// One pixel of Work, shown.
static void edSetPixel(Sint32 x, Sint32 y, Uint32 colour)
{
    Uint16 *at    = &SOLID_TILES[(TILE_FRAME + (y >> 3) * 8 + (x >> 3)) * 32 + (y & 7) * 4 + ((x & 7) >> 1)];
    Uint32  shift = (x & 1) * 8;

    Work[y * Width + x] = colour;
    *at                 = (*at & ~(0xff << shift)) | colour << shift;
    edViewPoke(x, y, colour);
}

// The largest whole size at which the frame is all in the view, 8 at most.
static Sint32 edFitZoom(void)
{
    Sint32 zoom = VIEW_WIDTH / Width;

    if (zoom > VIEW_HEIGHT / Height)
        zoom = VIEW_HEIGHT / Height;
    return zoom > 8 ? 8 : zoom < 1 ? 1 : zoom;
}

// Brings the frame shown into Work: the store's record for the owner's picture, or the ROM's
// picture. A record made over another picture than the ROM now has is taken off the cartridge.
static void edLoadFrame(void)
{
    const ANIMATION_METADATA *metadata = edMetadata(Sprite);
    MAP_SPRITE_ENTRY         *entry;
    MAP_SPRITE                head;
    Uint32                    i;

    Width   = metadata->width;
    Height  = metadata->height;
    Picture = FramesListed != 0 ? Frames[Frame] : 0;
    Redrawn = 0;
    edRomFrame(Sprite, Picture, Rom);
    for (i = 0; i < (Uint32)(Width * Height); i++)
        Work[i] = Rom[i];
    Added = 0;
    entry = scMapSpriteFindRow(Owner, Picture);
    if (entry != NULL && scMapSpriteRead(entry, &head, Packed) != 0)
    {
        if (head.zero != MAP_SPRITE_KIND_REDRAW)
        {
            // An added animation's picture: there is no ROM picture under it.
            edUnpack(Packed, Work, Width * Height);
            Added = head.zero;
        }
        else if (head.rom != scMapSpriteHash(Rom, Width * Height) || head.width != Width || head.height != Height)
        {
            scMapSpritePut(&head, Packed, 1);
            Notice = "Stale redraw dropped";
        }
        else
        {
            edUnpack(Packed, Work, Width * Height);
            Redrawn = 1;
        }
    }
    Zoom    = edFitZoom();
    OriginX = OriginY = 0;
    edViewPlace(Zoom, 0, 0);
    edShowFrame();
}

// Goes to a sprite: its owner (the first row with the same pictures), its animation and frame
// kept where it has them.
static void edSetSprite(Sint32 sprite)
{
    const ANIMATION_METADATA *metadata = edMetadata(sprite);

    Sprite = sprite;
    for (Owner = 0; Owner < sprite; Owner++)
    {
        if (edMetadata(Owner)->pictures == metadata->pictures && SpritePictureCounts[Owner] != 0)
            break;
    }
    if (Animation > metadata->animationCount)
        Animation = metadata->animationCount;
    edListFrames();
    if (FramesListed == 0)
    {
        Animation = metadata->animationCount;
        edListFrames();
    }
    if (Frame >= FramesListed)
        Frame = FramesListed != 0 ? FramesListed - 1 : 0;
    edLoadFrame();
}

// The next sprite shown, `step` rows on (round the bank).
static void edStepSprite(Sint32 step)
{
    Sint32 sprite = Sprite;
    Sint32 left   = step < 0 ? -step : step;
    Sint32 guard;

    for (guard = 0; guard < SPRITE_EDITOR_ROWS * 2 && left != 0; guard++)
    {
        sprite += step < 0 ? -1 : 1;
        if (sprite < 0)
            sprite = SPRITE_EDITOR_ROWS - 1;
        if (sprite >= SPRITE_EDITOR_ROWS)
            sprite = 0;
        if (edShown(sprite))
            left--;
    }
    edSetSprite(sprite);
}

// The next animation with a picture, up or down (the one after the last is all the pictures).
static void edStepAnimation(Sint32 step)
{
    Sint32 count = edMetadata(Sprite)->animationCount + 1;
    Sint32 guard;

    for (guard = 0; guard < count; guard++)
    {
        Animation = (Animation + count + step) % count;
        edListFrames();
        if (FramesListed != 0)
            break;
    }
    Frame = 0;
    edLoadFrame();
}

// The browser's small window: the facing and the frame's place among that facing's ("SE 3/6"),
// then the picture and the size ("p57 32x32").
static void edDrawInfo(void)
{
    char  *out = Line;
    Sint32 length, first;

    if (Info == 0)
        return;
    mnWindowSpriteRedrawSavedRect(Info);
    if (FramesListed != 0)
    {
        first = edFacingRun(Frame, &length);
        if (FrameFacing[Frame] != 0)
        {
            out    = edPutString(out, FacingNames[FrameFacing[Frame]]);
            *out++ = ' ';
        }
        out    = edPutNumber(out, Frame - first + 1);
        *out++ = '/';
        out    = edPutNumber(out, length);
    }
    *out = 0;
    mnTextDrawStringInWindow((Uint8 *)Line, (Sint32)Info, 0, 0);
    out    = edPutString(Line, "p");
    out    = edPutNumber(out, Picture);
    *out++ = ' ';
    out    = edPutNumber(out, Width);
    *out++ = 'x';
    out    = edPutNumber(out, Height);
    *out   = 0;
    mnTextDrawStringInWindow((Uint8 *)Line, (Sint32)Info, 0, 16);
}

static void edDrawPanel(const char *second, const char *third)
{
    const ANIMATION_METADATA *metadata = edMetadata(Sprite);
    char                     *out      = Line;

    mnWindowSpriteRedrawSavedRect(Panel);
    out    = edPutNumber(out, Sprite);
    *out++ = ' ';
    out    = edPutString(out, &SpriteNameText[SpriteNameOffsets[Sprite]]);
    if (Redrawn)
        out = edPutString(out, " REDRAWN");
    *out = 0;
    mnTextDrawStringInWindow((Uint8 *)Line, (Sint32)Panel, 0, 0);
    if (second == 0)
    {
        out = edPutString(Line, "an ");
        if (Animation >= metadata->animationCount)
            out = edPutString(out, "all");
        else
        {
            out    = edPutNumber(out, Animation);
            *out++ = '/';
            out    = edPutNumber(out, metadata->animationCount - 1);
            out    = edPutAnimationName(out);
        }
        *out   = 0;
        second = Line;
    }
    mnTextDrawStringInWindow((Uint8 *)second, (Sint32)Panel, 0, 16);
    mnTextDrawStringInWindow((Uint8 *)third, (Sint32)Panel, 0, 32);
    if (second == Line)
        edDrawInfo();
}

// A menu of rows of text in a window over the screen. Returns the row chosen, or -1 for B.
static Sint32 edMenu(const char *const *rows, Sint32 count)
{
    WINDOW *window   = mnWindowCreate(1, 8, 28, count * 2 + 1, WINDOW_FLAG_INSTANT);
    Sint32  selected = 0;
    Sint32  dirty    = 1;
    Sint32  row;

    sySynch(1);
    for (;;)
    {
        if (dirty)
        {
            dirty = 0;
            mnWindowSpriteRedrawSavedRect(window);
            for (row = 0; row < count; row++)
            {
                mnTextDrawStringInWindow((Uint8 *)rows[row], (Sint32)window, 14, row * 16);
                if (row == selected)
                    mnTextDrawStringInWindow((Uint8 *)">", (Sint32)window, 2, row * 16);
            }
        }
        sySynch(1);
        if (PerWork.repeat & KEY_UP)
        {
            selected = selected == 0 ? count - 1 : selected - 1;
            dirty    = 1;
        }
        else if (PerWork.repeat & KEY_DOWN)
        {
            selected = selected == count - 1 ? 0 : selected + 1;
            dirty    = 1;
        }
        else if (PerWork.push & KEY_B)
        {
            selected = -1;
            break;
        }
        else if (PerWork.push & KEY_A)
            break;
    }
    mnWindowClose(window, 1);
    sySynch(1);
    KeysLast = KeysChord = 0;
    return selected;
}

// Keeps Work as the frame's record, or with the ROM's own pixels takes the record out. Says
// what came of it in Notice.
static void edKeep(void)
{
    MAP_SPRITE head;
    Uint32     size = Width * Height;
    Uint32     i;
    Sint32     same = 1;
    Sint32     result;

    for (i = 0; i < size; i++)
    {
        if (Work[i] != Rom[i])
            same = 0;
    }
    head.sprite  = Owner;
    head.picture = Picture;
    head.width   = Width;
    head.height  = Height;
    // (An added animation's picture is kept whatever it holds, a clear one too.)
    if (Added)
        same = 0;
    head.zero    = Added;
    head.check   = 0;
    head.rom     = Added ? 0 : scMapSpriteHash(Rom, size);
    head.length  = same ? 0 : edPack(Work, size);
    if (!same && head.length == 0)
    {
        Notice = "Too many pixels: not kept";
        return;
    }
    mnWindowSpriteRedrawSavedRect(Panel);
    mnTextDrawStringInWindow((Uint8 *)"Writing to the cartridge...", (Sint32)Panel, 0, 16);
    sySynch(2);
    result = scMapSpritePut(&head, Packed, same);
    if (result == PUT_KEPT)
    {
        Redrawn = !same && !Added;
        Notice  = same ? "ROM's own frame: no redraw" : "Frame kept";
    }
    else
        Notice = result == PUT_NO_ROOM ? "No room: frame not kept" : "Save failed: frame not kept";
}

// The room, for the menu's line: "Kept 12 of 170, sectors 2+9".
static void edRoomLine(char *out)
{
    Uint32 room[4];

    scMapSpriteRoom(room);
    out    = edPutNumber(edPutString(out, "Kept "), room[0]);
    out    = edPutNumber(edPutString(out, "/"), MAP_SPRITE_INDEX_MAX);
    out    = edPutNumber(edPutString(out, ", sectors "), room[1]);
    *out++ = '+';
    out    = edPutNumber(out, room[2]);
    *out   = 0;
}

// A table from every colour to the colour drawn for it on the sprite shown: itself, or with
// `match`, for a colour none of the sprite's own pictures uses, the nearest one they do use.
// (Work is spoilt.)
static void edColourMap(Uint8 *map, Sint32 match)
{
    Uint8  used[COLOURS];
    Sint32 i, j;

    for (i = 0; i < COLOURS; i++)
    {
        map[i]  = i;
        used[i] = 0;
    }
    if (!match)
        return;
    mnWindowSpriteRedrawSavedRect(Panel);
    mnTextDrawStringInWindow((Uint8 *)"Matching the colours...", (Sint32)Panel, 0, 16);
    sySynch(2);
    for (i = 0; i < SpritePictureCounts[Sprite]; i++)
    {
        if (!edRomFrame(Sprite, i, Work))
            continue;
        for (j = 0; j < Width * Height; j++)
        {
            if (Work[j] < COLOURS)
                used[Work[j]] = 1;
        }
    }
    for (i = 1; i < COLOURS; i++)
    {
        Uint32 colour = OBJ_PLTT[i];
        Uint32 best   = 0x7fffffff;

        if (used[i])
            continue;
        for (j = 1; j < COLOURS; j++)
        {
            Uint32 other = OBJ_PLTT[j];
            Sint32 red   = (Sint32)(colour & 31) - (Sint32)(other & 31);
            Sint32 green = (Sint32)(colour >> 5 & 31) - (Sint32)(other >> 5 & 31);
            Sint32 blue  = (Sint32)(colour >> 10 & 31) - (Sint32)(other >> 10 & 31);
            Uint32 far   = red * red + green * green + blue * blue;

            if (used[j] && far < best)
            {
                best   = far;
                map[i] = j;
            }
        }
    }
}

// Loads the frame taken into the frame shown, its middle on the frame's middle, what does not
// fit left out; with `match`, each colour the sprite's pictures do not use becomes the nearest
// one they do. The result is kept as the frame's record.
static void edLoadTaken(Sint32 match)
{
    Uint8  map[COLOURS];
    Sint32 offsetX = (Width - TakenWidth) / 2;
    Sint32 offsetY = (Height - TakenHeight) / 2;
    Sint32 x, y;

    edColourMap(map, match);
    for (y = 0; y < Height; y++)
    {
        for (x = 0; x < Width; x++)
        {
            Sint32 fromX = x - offsetX;
            Sint32 fromY = y - offsetY;
            Uint32 value = 0;

            if (fromX >= 0 && fromX < TakenWidth && fromY >= 0 && fromY < TakenHeight)
                value = Taken[fromY * TakenWidth + fromX];
            Work[y * Width + x] = value < COLOURS ? map[value] : 1;
        }
    }
    edShowFrame();
    edKeep();
    if (Redrawn && (TakenWidth != Width || TakenHeight != Height))
    {
        char *out = edPutString(NoticeLine, "Centred: ");
        out       = edPutNumber(out, TakenWidth);
        *out++    = 'x';
        out       = edPutNumber(out, TakenHeight);
        out       = edPutString(out, TakenWidth > Width || TakenHeight > Height ? " cut to " : " in ");
        out       = edPutNumber(out, Width);
        *out++    = 'x';
        out       = edPutNumber(out, Height);
        *out      = 0;
        Notice    = NoticeLine;
    }
    else if (Redrawn)
        Notice = match ? "Loaded, colours matched" : "Loaded as it is: kept";
}

// The colours of a palette row beside the frame, eight to a line, the mark under the one chosen
// and a larger square of it.
static void edShowSwatches(Uint32 colour)
{
    Sint32 i;

    for (i = 0; i < 16; i++)
    {
        SIDE_MAP[(SWATCH_ROW + (i >> 3) * 2) * 32 + SIDE_COLUMN + (i & 7)]     = (colour & ~15) + i;
        SIDE_MAP[(SWATCH_ROW + (i >> 3) * 2 + 1) * 32 + SIDE_COLUMN + (i & 7)] = (Uint32)i == (colour & 15) ? TILE_MARK : 0;
    }
    for (i = 0; i < 4; i++)
        SIDE_MAP[(SWATCH_ROW + (i >> 1)) * 32 + SIDE_COLUMN + 9 + (i & 1)] = colour;
}

static void edHideSwatches(void)
{
    Sint32 i;

    for (i = 0; i < 4 * 32; i++)
        SIDE_MAP[SWATCH_ROW * 32 + i] = 0;
}

// Chooses a colour from all 224, shown on the enlarged layer 16 to a row. Returns it, or
// `colour` again for B.
static Uint32 edPickColour(Uint32 colour)
{
    Uint32 chosen = colour;
    Sint32 tick   = 0;
    Sint32 i;

    for (i = 0; i < VIEW_MAP_SIDE * VIEW_MAP_SIDE / 2; i++)
        VIEW_MAP[i] = 0;
    for (i = 0; i < COLOURS; i += 2)
        VIEW_MAP[((i >> 4) * VIEW_MAP_SIDE + (i & 15)) >> 1] = i | (i + 1) << 8;
    edViewPlace(PICK_ZOOM, 0, 0);
    for (;;)
    {
        char *out = edPutString(StatusLine, "Colour ");

        out = edPutNumber(out, chosen);
        if (chosen == 0)
            out = edPutString(out, " (clear)");
        *out = 0;
        edDrawPanel(StatusLine, "Pad move  A choose  B back");
        do
        {
            // The square chosen blinks light and dark.
            edViewPoke(chosen & 15, chosen >> 4, (tick & 8) ? chosen : (tick & 16) ? 15 : 1);
            sySynch(1);
            tick++;
        } while (!(PerWork.repeat & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN)) && !(PerWork.push & (KEY_A | KEY_B)));
        edViewPoke(chosen & 15, chosen >> 4, chosen);
        if (PerWork.push & KEY_B)
        {
            chosen = colour;
            break;
        }
        if (PerWork.push & KEY_A)
            break;
        if ((PerWork.repeat & KEY_LEFT) && (chosen & 15) > 0)
            chosen--;
        if ((PerWork.repeat & KEY_RIGHT) && (chosen & 15) < 15)
            chosen++;
        if ((PerWork.repeat & KEY_UP) && chosen >= 16)
            chosen -= 16;
        if ((PerWork.repeat & KEY_DOWN) && chosen + 16 < COLOURS)
            chosen += 16;
    }
    edShowFrame();
    KeysLast = KeysChord = 0;
    return chosen;
}

// The drawing screen (the keys of the tiles' pixel editor, local_map_editor.c): the pad moves
// over the frame's pixels, A (held, too) sets the pixel to the colour chosen, B chooses the
// pixel's colour, L and R the colour before and after, SELECT chooses among all the colours,
// R+SELECT changes the size shown, L+B brings back the frame as it was when opened, L+SELECT the
// ROM's own, START keeps the frame and goes back to the browser.
static void edDraw(void)
{
    Sint32      x      = Width / 2;
    Sint32      y      = Height / 2;
    Uint32      colour = 1;
    Sint32      held   = 0;
    Sint32      tick   = 0;
    const char *note   = 0;
    Uint32      size   = Width * Height;
    Uint32      i;

    for (i = 0; i < size; i++)
        Opened[i] = Work[i];
    // (The colours go where the browser's small window is.)
    mnWindowClose(Info, 1);
    Info = 0;
    sySynch(1);
    if (Zoom < 4)
        Zoom = 4;
    KeysLast = KeysChord = 0;
    for (;;)
    {
        Sint32 columns = VIEW_WIDTH / Zoom;
        Sint32 rows    = VIEW_HEIGHT / Zoom;
        Uint32 keys, push, lift;
        char  *out;

        // The view follows the cursor, a pixel's margin kept where the frame goes on.
        if (x < OriginX + 1)
            OriginX = x - 1;
        if (x > OriginX + columns - 2)
            OriginX = x - columns + 2;
        if (OriginX > Width - columns)
            OriginX = Width - columns;
        if (OriginX < 0)
            OriginX = 0;
        if (y < OriginY + 1)
            OriginY = y - 1;
        if (y > OriginY + rows - 2)
            OriginY = y - rows + 2;
        if (OriginY > Height - rows)
            OriginY = Height - rows;
        if (OriginY < 0)
            OriginY = 0;
        edViewPlace(Zoom, OriginX, OriginY);
        edShowSwatches(colour);
        out    = edPutNumber(StatusLine, x);
        *out++ = ',';
        out    = edPutNumber(out, y);
        if (colour == 0)
            out = edPutString(out, "  clear");
        else
        {
            out = edPutString(out, "  colour ");
            out = edPutNumber(out, colour);
        }
        out    = edPutString(out, "  x");
        out    = edPutNumber(out, Zoom);
        *out   = 0;
        edDrawPanel(StatusLine, note != 0             ? note
                          : ((tick >> 7) & 3) == 0 ? "A draw B pick up L,R colour"
                          : ((tick >> 7) & 3) == 1 ? "SEL all colours  START keep"
                          : ((tick >> 7) & 3) == 2 ? "L+B undo  L+SEL ROM's frame"
                                                   : "R+SEL size shown");
        do
        {
            // The pixel under the cursor blinks light and dark.
            edViewPoke(x, y, (tick & 8) ? Work[y * Width + x] : (tick & 16) ? 15 : 1);
            sySynch(1);
            tick++;
            keys = PerWork.data;
            push = PerWork.push;
            lift = edLift(keys, push);
            if (keys & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN))
                held++;
            else
                held = 0;
        } while (!(push & (KEY_A | KEY_B | KEY_SELECT | KEY_START)) && lift == 0
                 && !(held == 1 || (held > 20 && (held & 3) == 0)) && (tick & 127) != 0);
        edViewPoke(x, y, Work[y * Width + x]);

        if (push & KEY_START)
            break;
        if (push & (KEY_A | KEY_B | KEY_SELECT))
            note = 0;
        if (push & KEY_SELECT)
        {
            if (keys & KEY_R)
                Zoom = Zoom >= 8 ? 2 : Zoom * 2;
            else if (keys & KEY_L)
            {
                for (i = 0; i < size; i++)
                    Work[i] = Rom[i];
                edShowFrame();
                note = "The ROM's own frame";
            }
            else
                colour = edPickColour(colour);
        }
        if (push & KEY_B)
        {
            if (keys & KEY_L)
            {
                for (i = 0; i < size; i++)
                    Work[i] = Opened[i];
                edShowFrame();
                note = "As it was";
            }
            else
                colour = Work[y * Width + x] < COLOURS ? Work[y * Width + x] : 1;
        }
        if (lift & KEY_R)
            colour = (colour + 1) % COLOURS;
        if (lift & KEY_L)
            colour = (colour + COLOURS - 1) % COLOURS;
        if (held == 1 || (held > 20 && (held & 3) == 0))
        {
            if ((keys & KEY_LEFT) && x > 0)
                x--;
            if ((keys & KEY_RIGHT) && x < Width - 1)
                x++;
            if ((keys & KEY_UP) && y > 0)
                y--;
            if ((keys & KEY_DOWN) && y < Height - 1)
                y++;
        }
        if ((keys & (KEY_A | KEY_L | KEY_R)) == KEY_A)
            edSetPixel(x, y, colour);
    }
    edHideSwatches();
    for (i = 0; i < size; i++)
    {
        if (Work[i] != Opened[i])
            break;
    }
    Notice = 0;
    if (i < size)
        edKeep();
    Zoom    = edFitZoom();
    OriginX = OriginY = 0;
    edViewPlace(Zoom, 0, 0);
    Info = mnWindowCreate(INFO_COLUMN, INFO_ROW, 30 - INFO_COLUMN, 5, WINDOW_FLAG_INSTANT);
    sySynch(1);
    KeysLast = KeysChord = 0;
}

// Takes off the cartridge every record made over a picture the ROM no longer has (a frame that
// is in the ROM now).
static void edProgress(const char *text, Sint32 done, Sint32 of);

static void edSweep(void)
{
    MAP_SPRITE_INDEX *index = MAP_SPRITE_INDEX_AT;
    MAP_SPRITE        head;
    Uint32            i;
    Sint32            taken = 0;

    for (i = 0; index->magic == MAP_SPRITE_INDEX_MAGIC && i < index->count;)
    {
        MAP_SPRITE_ENTRY *entry = &index->entries[i];
        Sint32            row   = entry->sprite;

        Sint32            read  = scMapSpriteRead(entry, &head, Packed) != 0 && row < SPRITE_EDITOR_ROWS;
        Sint32            keep;

        if ((entry->place & MAP_SPRITE_SCRIPT) == MAP_SPRITE_SCRIPT)
        {
            // An added animation's script: kept while the game plays it (not once the sheet has
            // the animation itself).
            keep      = scMapAnimScript(row, entry->picture) != NULL;
            head.zero = MAP_SPRITE_KIND_SCRIPT;
        }
        else if (read && head.zero != MAP_SPRITE_KIND_REDRAW)
            // Its pictures: with their script, and while the sheet has no picture of that number.
            keep = scMapAnimScript(row, head.zero - 1) != NULL && head.picture >= SpritePictureCounts[row];
        else
        {
            keep = read && edShown(row) && head.width == edMetadata(row)->width
                && head.height == edMetadata(row)->height && edRomFrame(row, head.picture, Rom)
                && scMapSpriteHash(Rom, head.width * head.height) == head.rom;
            head.zero = MAP_SPRITE_KIND_REDRAW;
        }
        if (keep)
        {
            i++;
            continue;
        }
        edProgress("Taking out an old record: ", ++taken, 0);
        head.sprite  = entry->sprite;
        head.picture = entry->picture;
        // (The index is made again without it; a record that cannot be taken out is passed.)
        if (scMapSpritePut(&head, Packed, 1) != 0)
            i++;
    }
}

// Where a script's pictures end: one past the highest picture number from `base` on that its
// steps and their facings use (`base` with none).
static Sint32 edScriptEnd(const Uint8 *script, Uint32 kind, Sint32 base)
{
    const Uint8 (*facings)[2];
    Sint32       i;

    for (i = 0; i < 64; i++)
    {
        Uint32 command = script[i * 2];

        if (command == ANIMCMD_END || command == ANIMCMD_HOLD || command == ANIMCMD_JUMP || command == ANIMCMD_PLAY)
            break;
        if (command == ANIMCMD_SET_KIND)
            kind = script[i * 2 + 1];
        if (command < ANIMCMD_END && (Sint32)command + edFacings(kind, &facings) > base)
            base = command + edFacings(kind, &facings);
    }
    return base;
}

// A script's bytes, its last command's counted.
static Sint32 edScriptLength(const Uint8 *script)
{
    Sint32 i;

    for (i = 0; i < 64; i++)
    {
        Uint32 command = script[i * 2];

        if (command == ANIMCMD_END || command == ANIMCMD_HOLD || command == ANIMCMD_JUMP || command == ANIMCMD_PLAY)
            break;
    }
    return (i + 1) * 2;
}

// Whether the animation shown can be given frames of its own: a party sheet other than a
// leader's, a number the sheet fills with another pose (not surely its own), which a leader has.
static Sint32 edCanAdd(void)
{
    const char *name;

    return Sprite < 8 && Sprite != 0 && Sprite != SPRITE_ANIM_LEADER_ROW
        && Animation < edMetadata(Sprite)->animationCount && Animation > 4
        && (Animation < edMetadata(0)->animationCount || Animation < edMetadata(SPRITE_ANIM_LEADER_ROW)->animationCount)
        && scMapAnimScript(Sprite, Animation) == NULL && edAnimationNamed(Animation, &name) != 2;
}

static void edProgress(const char *text, Sint32 done, Sint32 of)
{
    char *out = edPutString(StatusLine, text);

    out = edPutNumber(out, done);
    if (of != 0)
    {
        *out++ = '/';
        out    = edPutNumber(out, of);
    }
    *out = 0;
    mnWindowSpriteRedrawSavedRect(Panel);
    mnTextDrawStringInWindow((Uint8 *)StatusLine, (Sint32)Panel, 0, 16);
    sySynch(1);
}

// Takes the animation's own frames and script off the cartridge again: the sheet's stand-in is
// back. `script` is a copy of the added script.
static void edRemoveAdded(const Uint8 *script)
{
    const Uint8 (*facings)[2];
    MAP_SPRITE   head;
    Uint32       kind = edMetadata(Sprite)->drawKind;
    Sint32       base = SpritePictureCounts[Sprite];
    Sint32       i, f;

    head.sprite = Owner;
    head.length = 0;
    for (i = 0; i < MAP_ANIM_SCRIPT / 2; i++)
    {
        Uint32 command = script[i * 2];

        if (command == ANIMCMD_END || command == ANIMCMD_HOLD || command == ANIMCMD_JUMP || command == ANIMCMD_PLAY)
            break;
        if (command == ANIMCMD_SET_KIND)
            kind = script[i * 2 + 1];
        if (command >= ANIMCMD_END || (Sint32)command < base)
            continue;
        for (f = edFacings(kind, &facings) - 1; f >= 0; f--)
        {
            head.picture = command + f;
            head.zero    = MAP_SPRITE_KIND_ADDED(Animation);
            edProgress("Taking out a frame ", command + f - base + 1, 0);
            scMapSpritePut(&head, Packed, 1);
        }
    }
    head.picture = Animation;
    head.zero    = MAP_SPRITE_KIND_SCRIPT;
    scMapSpritePut(&head, Packed, 1);
}

static const char *const PatternRows[] = {"Pattern: Isaac's", "Pattern: Felix's", "Cancel"};
static const char *const MakeRows[]    = {"Make the Frames", "Cancel"};

// "Give This Its Own Frames": the animation shown gets a script of its own made from a
// leader's (the same commands and timings, its pictures new ones numbered after the sheet's
// last), and each new picture starts as the leader's with its colours matched to this sheet's.
static void edAddAnimation(void)
{
    const ANIMATION_METADATA *metadata = edMetadata(Sprite);
    const Uint8 (*facings)[2];
    Uint8         script[MAP_ANIM_SCRIPT];
    Uint8         from[MAP_ANIM_SCRIPT / 2], to[MAP_ANIM_SCRIPT / 2], many[MAP_ANIM_SCRIPT / 2];
    Uint8         map[COLOURS];
    MAP_SPRITE    head;
    const Uint8  *pattern;
    Uint32        kind;
    Sint32        leader, length, mapped, next, base, frames, done, i, j, f, a;
    Uint32        size = Width * Height;

    leader = edMenu(PatternRows, 3);
    if (leader != 0 && leader != 1)
        return;
    leader = leader == 0 ? 0 : SPRITE_ANIM_LEADER_ROW;
    if (Animation >= edMetadata(leader)->animationCount || (pattern = edMetadata(leader)->animation[Animation]) == NULL)
    {
        Notice = "That sheet has no such number";
        return;
    }
    length = edScriptLength(pattern);
    if (length > MAP_ANIM_SCRIPT || MAP_ANIMS_AT->count >= MAP_ANIM_MAX
        || edMetadata(leader)->width != Width || edMetadata(leader)->height != Height)
    {
        Notice = MAP_ANIMS_AT->count >= MAP_ANIM_MAX ? "Eight are added: bake first" : "The pattern is too long";
        return;
    }
    // The new script: the pattern's, each picture it shows given a number after the sheet's last
    // and after those of the animations added before.
    base = SpritePictureCounts[Sprite];
    next = base;
    for (a = 0; a < metadata->animationCount; a++)
    {
        if (scMapAnimScript(Sprite, a) != NULL)
            next = edScriptEnd(scMapAnimScript(Sprite, a), metadata->drawKind, next);
    }
    kind   = edMetadata(leader)->drawKind;
    mapped = 0;
    frames = 0;
    for (i = 0; i < length; i += 2)
    {
        Uint32 command = pattern[i];

        script[i]     = command;
        script[i + 1] = pattern[i + 1];
        if (command == ANIMCMD_SET_KIND)
            kind = pattern[i + 1];
        if (command >= ANIMCMD_END)
            continue;
        for (j = 0; j < mapped && from[j] != command; j++)
            ;
        if (j == mapped)
        {
            from[j]  = command;
            to[j]    = next;
            many[j]  = edFacings(kind, &facings);
            next    += many[j];
            frames  += many[j];
            mapped++;
        }
        script[i] = to[j];
    }
    for (; i < MAP_ANIM_SCRIPT; i++)
        script[i] = 0;
    if (next > ANIMCMD_END || MAP_SPRITE_INDEX_AT->count + frames + 1 > MAP_SPRITE_INDEX_MAX)
    {
        Notice = next > ANIMCMD_END ? "No picture numbers left" : "No room: too many frames kept";
        return;
    }
    // The pattern's first frame, to look at before anything is made.
    edRomFrame(leader, from[0] + (many[0] == 5 ? 3 : 0), Work);
    edShowFrame();
    edProgress("The pattern. Frames: ", frames, 0);
    if (edMenu(MakeRows, 2) != 0)
    {
        edLoadFrame();
        return;
    }
    edColourMap(map, 1);
    head.sprite = Owner;
    head.width  = Width;
    head.height = Height;
    head.check  = 0;
    head.rom    = 0;
    head.zero   = MAP_SPRITE_KIND_ADDED(Animation);
    done        = 0;
    for (j = 0; j < mapped; j++)
    {
        for (f = 0; f < many[j]; f++)
        {
            edRomFrame(leader, from[j] + f, Rom);
            for (i = 0; i < (Sint32)size; i++)
                Work[i] = Rom[i] < COLOURS ? map[Rom[i]] : 1;
            head.picture = to[j] + f;
            head.length  = edPack(Work, size);
            edProgress("Making frame ", ++done, frames);
            if (head.length == 0 || scMapSpritePut(&head, Packed, 0) != PUT_KEPT)
                goto failed;
        }
    }
    head.picture = Animation;
    head.width   = base;
    head.height  = 0;
    head.zero    = MAP_SPRITE_KIND_SCRIPT;
    head.rom     = scMapAnimHash(metadata->animation[Animation]);
    head.length  = length;
    if (scMapSpritePut(&head, script, 0) != PUT_KEPT)
        goto failed;
    Frame = 0;
    edListFrames();
    edLoadFrame();
    Notice = "Added: redraw its frames";
    return;
failed:
    // (What was made is taken out again.)
    edRemoveAdded(script);
    edListFrames();
    edLoadFrame();
    Notice = "No room: nothing was added";
}

static const Uint16 MarkTile[16] = {
    0, 0x0f00, 0x000f, 0, 0, 0x0f0f, 0x0f0f, 0, 0x0f00, 0x0f0f, 0x0f0f, 0x000f, 0x0f0f, 0x0f0f, 0x0f0f, 0x0f0f,
};
static const char *const LoadRows[] = {"Load: Match Colours", "Load: As It Is", "Cancel"};
static const char *const MainRows[] = {"Back to the Sprites", "Forget This Redraw", "Leave the Editor",
                                       "Give This Its Own Frames"};
static const char *const MainRowsAdded[] = {"Back to the Sprites", "Forget This Redraw", "Leave the Editor",
                                            "Remove Its Own Frames"};

static const char *const Help[5] = {
    "Left,right sprite  Up,down",
    "L,R frame   A draw this one",
    "B take   SELECT load taken",
    "R+left,right: ten sprites",
    "R+up,down: facing START menu",
};

Sint32 scInit(void)
{
    FIELD_STATE *state = RamHeapSlots->fieldState;
    Uint16       shown, bg1, bg2;
    Sint32       held = 0;
    Sint32       tick = 0;
    Sint32       i;

    state->transition = 0;
    fdScriptStartScreenTransition();
    fdScriptWaitTransitionTicks();

    Work   = syHeapAllocateEWRAM(5 * FRAME_MAX + 256);
    Opened = Work + FRAME_MAX;
    Rom    = Opened + FRAME_MAX;
    Taken  = Rom + FRAME_MAX;
    Packed = Taken + FRAME_MAX;
    TakenWidth = TakenHeight = 0;
    Notice = 0;

    // The screen: mode 1, the windows' background, the frame's (1) and the enlarged one (2);
    // the enlarged one only in the view's rectangle.
    shown = REG_DISPCNT;
    bg1   = REG_BG1CNT;
    bg2   = REG_BG2CNT;
    for (i = 0; i < COLOURS; i++)
        BG_PLTT[i] = OBJ_PLTT[i];
    BG_PLTT[0] = RGB(6, 10, 14);
    for (i = 0; i < 0x4000 / 2; i++)
        SOLID_TILES[i] = 0;
    for (i = 0; i < COLOURS * 32; i++)
        SOLID_TILES[i] = (i >> 5) * 0x0101;
    // (The mark: a small arrow in white, four rows of four halfwords.)
    for (i = 0; i < 16; i++)
        SOLID_TILES[TILE_MARK * 32 + i] = MarkTile[i];
    for (i = 0; i < 32 * 32; i++)
        SIDE_MAP[i] = 0;
    REG_BG1CNT  = BGCNT_PRIORITY(1) | BGCNT_CHAR_BASE(1) | BGCNT_256_COLORS | BGCNT_SCREEN_BASE(28);
    REG_BG2CNT  = BGCNT_PRIORITY(2) | BGCNT_CHAR_BASE(1) | BGCNT_SCREEN_BASE(20) | BGCNT_SIZE(2);
    REG_BG1HOFS = 0;
    REG_BG1VOFS = 0;
    REG_WIN0H   = VIEW_WIDTH;
    REG_WIN0V   = VIEW_TOP << 8 | DISPLAY_HEIGHT;
    REG_WININ   = WININ_WIN0_ALL;
    REG_WINOUT  = WINOUT_WIN01_ALL & ~WINOUT_WIN01_BG2;
    REG_BLDCNT  = 0;
    Panel       = mnWindowCreate(0, 0, 30, PANEL_ROWS, WINDOW_FLAG_INSTANT);
    Info        = mnWindowCreate(INFO_COLUMN, INFO_ROW, 30 - INFO_COLUMN, 5, WINDOW_FLAG_INSTANT);
    sySynch(1);
    mnTextDrawStringInWindow((Uint8 *)"Checking the frames kept...", (Sint32)Panel, 0, 16);
    sySynch(1);
    edSweep();
    Animation = 1;
    Frame     = 0;
    edSetSprite(0);
    REG_DISPCNT = (shown & ~(DISPCNT_MODE_MASK | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_WIN1_ON))
                | 1 | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_WIN0_ON;
    KeysLast = KeysChord = 0;

    for (;;)
    {
        Uint32 keys, push, lift;

        edDrawPanel(0, Notice != 0 ? Notice : Help[(tick >> 7) % 5]);
        do
        {
            sySynch(1);
            REG_BG1HOFS = 0;
            REG_BG1VOFS = 0;
            tick++;
            keys = PerWork.data;
            push = PerWork.push;
            lift = edLift(keys, push);
            if (keys & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN))
                held++;
            else
                held = 0;
        } while (!(push & (KEY_A | KEY_B | KEY_SELECT | KEY_START | KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN))
                 && lift == 0 && !(held == 1 || (held > 20 && (held & 3) == 0)) && (tick & 127) != 0);

        if (push & (KEY_A | KEY_B | KEY_SELECT | KEY_START) || lift != 0 || held != 0)
            Notice = 0;
        if (push & KEY_START)
        {
            Sint32 row;

            edRoomLine(NoticeLine);
            edDrawPanel(0, NoticeLine);
            {
                const Uint8 *added = Animation < edMetadata(Sprite)->animationCount
                                         ? scMapAnimScript(Sprite, Animation) : NULL;

                row = edMenu(added != NULL ? MainRowsAdded : MainRows, added != NULL || edCanAdd() ? 4 : 3);
                if (row == 3 && added == NULL)
                    edAddAnimation();
                else if (row == 3)
                {
                    // (A copy: the game's table is made again as each record goes.)
                    Uint8  script[MAP_ANIM_SCRIPT];
                    Sint32 j;

                    for (j = 0; j < MAP_ANIM_SCRIPT; j++)
                        script[j] = added[j];
                    edRemoveAdded(script);
                    Frame = 0;
                    edListFrames();
                    edLoadFrame();
                    Notice = "Removed: the stand-in is back";
                }
            }
            if (row == 2)
                break;
            if (row == 1)
            {
                if (Added)
                    Notice = "An added frame: remove the lot";
                else if (!Redrawn)
                    Notice = "This frame is the ROM's own";
                else
                {
                    Uint32 size = Width * Height;
                    Uint32 j;

                    for (j = 0; j < size; j++)
                        Work[j] = Rom[j];
                    edShowFrame();
                    edKeep();
                    if (!Redrawn)
                        Notice = "Redraw forgotten";
                }
            }
        }
        else if (push & KEY_A)
        {
            if (FramesListed != 0)
                edDraw();
        }
        else if (push & KEY_B)
        {
            Uint32 size = Width * Height;
            Uint32 j;

            for (j = 0; j < size; j++)
                Taken[j] = Work[j];
            TakenWidth  = Width;
            TakenHeight = Height;
            Notice      = "Taken. SELECT loads it here";
        }
        else if (push & KEY_SELECT)
        {
            if (TakenWidth == 0)
                Notice = "Take a frame first (B)";
            else if (FramesListed != 0)
            {
                Sint32 row = edMenu(LoadRows, 3);

                if (row == 0 || row == 1)
                    edLoadTaken(row == 0);
            }
        }
        else if (lift & KEY_R)
        {
            if (FramesListed != 0)
                Frame = (Frame + 1) % FramesListed;
            edLoadFrame();
        }
        else if (lift & KEY_L)
        {
            if (FramesListed != 0)
                Frame = (Frame + FramesListed - 1) % FramesListed;
            edLoadFrame();
        }
        else if ((push & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN)) || held == 1 || (held > 20 && (held & 3) == 0))
        {
            if (keys & KEY_LEFT)
                edStepSprite((keys & KEY_R) ? -10 : -1);
            else if (keys & KEY_RIGHT)
                edStepSprite((keys & KEY_R) ? 10 : 1);
            else if ((keys & (KEY_UP | KEY_DOWN)) && (keys & KEY_R))
            {
                // The facing before or the next: the same step of it, where it has one.
                Sint32 length, first, at;

                if (FramesListed != 0)
                {
                    first = edFacingRun(Frame, &length);
                    at    = Frame - first;
                    Frame = (keys & KEY_DOWN) ? (first + length) % FramesListed
                                              : (first + FramesListed - 1) % FramesListed;
                    first = edFacingRun(Frame, &length);
                    Frame = first + (at < length ? at : length - 1);
                    edLoadFrame();
                }
            }
            else if (keys & KEY_UP)
                edStepAnimation(-1);
            else if (keys & KEY_DOWN)
                edStepAnimation(1);
        }
    }

    mnWindowClose(Panel, 1);
    mnWindowClose(Info, 1);
    sySynch(1);
    REG_DISPCNT = shown & ~(DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON);
    REG_BG1CNT  = bg1;
    REG_BG2CNT  = bg2;
    REG_BG2PA   = 0x100;
    REG_BG2PD   = 0x100;
    REG_BG2X    = 0;
    REG_BG2Y    = 0;
    syHeapRelease(Work);
    fdScriptSetDestination(SCENE_CLEAR, CLEAR_FROM_TITLE);
    return 0;
}
#else
Sint32 scInit(void)
{
    fdScriptSetDestination(SCENE_CLEAR, CLEAR_FROM_TITLE);
    return 0;
}
#endif

SCENE_ENTRANCE SceneEntrances[] = {
    {ENTRANCE_DEFAULT, CONDITION_ALWAYS, 8, 0, 8, FACING_SOUTH, 0, -1, -1, -1, -1, 0},
    {SCENE_TABLE_END},
};

Uint32 SceneExits[] = {
    SCENE_EXITS(SpriteEditor),
    SCENE_EXIT_UNLESS(1, WorldMap, 0, EXIT_FLAG_NONE),
    SCENE_EXITS_END,
};

ACTOR_PLACE ActorPlacements[] = {
    {SCENE_TABLE_END},
};

CUE SceneCues[] = {
    {CUE_TABLE_END},
};

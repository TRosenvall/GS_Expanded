// Each enemy's battle sprite, palette, size, attack effect, hop, impact, defeat sound and effect
// height getters. Part of battle.c.

// The enemies' battle sprites: Reloaded's for Book 2 with its pack on (seven rows differ).
// Fallen Star's for Book 1 with the Star pack on.
#if GS_EXPANDED
#define GS_BATTLE_SPRITES                                                                          \
    (GS_BOOK1_STAR ? (const BATTLE_SPR_DEFINITION *)StarBook1BattleSpriteWords                     \
                   : GS_TABLE2(const BATTLE_SPR_DEFINITION *, Book2BattleSprites, BattleSprites))
#else
#define GS_BATTLE_SPRITES BattleSprites
#endif

// Returns the enemy's defeat-sound kind, 0 to 4, or -1 for none; a fallen enemy's sound is
// SE_ENEMY_CRY plus it. Reads any index unchecked.
Uint32 btSpriteGetDefeatSound(Sint32 index)
{
    Uint32 kind = GS_BATTLE_SPRITES[index].defeatSound;

    if ((Sint32)kind > 4)
        kind = -1U;
    return kind;
}

// The last enemy with a row in BattleSprites (battle_sprites.c).
#define ENEMY_CLASS_LAST 386

// Returns the enemy's battle sprite, row 0's for an id out of range.
Sint32 btSpriteGetSprite(Sint32 index)
{
    if ((Uint32)index > ENEMY_CLASS_LAST)
        return GS_BATTLE_SPRITES[0].animation;
    return GS_BATTLE_SPRITES[index].animation;
}

// Returns the enemy's sprite palette. For an id out of range it returns row 0's sprite, not a
// palette.
Sint32 btSpriteGetPalette(Sint32 index)
{
    if ((Uint32)index > ENEMY_CLASS_LAST)
        return GS_BATTLE_SPRITES[0].animation;
    return GS_BATTLE_SPRITES[index].palette;
}

// Returns 1 for a small enemy, which takes one enemy sprite slot instead of two and stands closer
// to its neighbours; 0 out of range.
Sint32 btSpriteIsSmall(Sint32 index)
{
    Bool   result;
    Uint32 flags;

    if ((Uint32)index > ENEMY_CLASS_LAST)
        return 0;
    result = FALSE;
    flags  = GS_BATTLE_SPRITES[index].isSmall;
    if (flags)
        result = TRUE;
    return result;
}

// Returns the battle effect an enemy's plain attack shows, 1 for none or out of range.
Uint32 btSpriteGetAttackEffect(Uint32 index)
{
    Uint16 value;

    if (index > ENEMY_CLASS_LAST)
        return 1;
    value = GS_BATTLE_SPRITES[index].attackEffect;
    return value ? value : 1;
}

// Returns how high an enemy hops as it runs up to attack, in pixels; 0 out of range.
Uint32 btSpriteGetAttackHop(Uint32 index)
{
    Uint16 value;

    if (index > ENEMY_CLASS_LAST)
        return 0;
    value = GS_BATTLE_SPRITES[index].attackHop;
    return value ? value : 0;
}

// Returns 1 for an enemy whose blow lands with a heavier impact; 0 out of range.
Sint32 btSpriteHasHeavyImpact(Sint32 index)
{
    if ((Uint32)index > ENEMY_CLASS_LAST)
        return 0;
    return GS_BATTLE_SPRITES[index].heavyImpact;
}

// Returns the height a battle effect is drawn at over an enemy, in pixels, or 0 for its size's
// default; 0 out of range.
Uint32 btSpriteGetEffectHeight(Uint32 index)
{
    if (index > ENEMY_CLASS_LAST)
        return 0;
    return GS_BATTLE_SPRITES[index].effectHeight;
}

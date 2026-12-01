// The Broken Seal's field/facing.h, which its scenes include for these names; the tables it also
// declares are The Lost Age's own under other types (field/field.h).
#ifndef BOOK1_COMPAT_FACING_H
#define BOOK1_COMPAT_FACING_H
#define FACING_MIRRORED_BIT        0x80
#define MIRRORED(picture)          (FACING_MIRRORED_BIT | (picture))
#define KEY_HEADING_NONE           (-1)
#define WORLD_MAP_KEY_HEADING_NONE 65535
#endif

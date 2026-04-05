#ifndef GS_CARD_SPRITES_H
#define GS_CARD_SPRITES_H

#include "bn_sprite_ptr.h"
#include "gs_card.h"

// Card sprite includes — split by character
#include "gs_sprites_ironclad.h"
#include "gs_sprites_silent.h"
#include "gs_sprites_defect.h"

namespace gs
{

// Factory: create the correct sprite for any card ID
inline bn::sprite_ptr create_card_sprite(int card_id, int x, int y)
{
    switch(card_id)
    {
    case 0: return bn::sprite_items::c000.create_sprite(x, y);
    case 1: return bn::sprite_items::c001.create_sprite(x, y);
    case 2: return bn::sprite_items::c002.create_sprite(x, y);
    case 3: return bn::sprite_items::c003.create_sprite(x, y);
    case 4: return bn::sprite_items::c004.create_sprite(x, y);
    case 5: return bn::sprite_items::c005.create_sprite(x, y);
    case 6: return bn::sprite_items::c006.create_sprite(x, y);
    case 7: return bn::sprite_items::c007.create_sprite(x, y);
    case 8: return bn::sprite_items::c008.create_sprite(x, y);
    case 9: return bn::sprite_items::c009.create_sprite(x, y);
    case 10: return bn::sprite_items::c010.create_sprite(x, y);
    case 11: return bn::sprite_items::c011.create_sprite(x, y);
    case 12: return bn::sprite_items::c012.create_sprite(x, y);
    case 13: return bn::sprite_items::c013.create_sprite(x, y);
    case 14: return bn::sprite_items::c014.create_sprite(x, y);
    case 15: return bn::sprite_items::c015.create_sprite(x, y);
    case 16: return bn::sprite_items::c016.create_sprite(x, y);
    case 17: return bn::sprite_items::c017.create_sprite(x, y);
    case 18: return bn::sprite_items::c018.create_sprite(x, y);
    case 19: return bn::sprite_items::c019.create_sprite(x, y);
    case 20: return bn::sprite_items::c020.create_sprite(x, y);
    case 21: return bn::sprite_items::c021.create_sprite(x, y);
    case 22: return bn::sprite_items::c022.create_sprite(x, y);
    case 23: return bn::sprite_items::c023.create_sprite(x, y);
    case 24: return bn::sprite_items::c024.create_sprite(x, y);
    case 25: return bn::sprite_items::c025.create_sprite(x, y);
    case 26: return bn::sprite_items::c026.create_sprite(x, y);
    case 27: return bn::sprite_items::c027.create_sprite(x, y);
    case 28: return bn::sprite_items::c028.create_sprite(x, y);
    case 29: return bn::sprite_items::c029.create_sprite(x, y);
    case 30: return bn::sprite_items::c030.create_sprite(x, y);
    case 31: return bn::sprite_items::c031.create_sprite(x, y);
    case 32: return bn::sprite_items::c032.create_sprite(x, y);
    case 33: return bn::sprite_items::c033.create_sprite(x, y);
    case 34: return bn::sprite_items::c034.create_sprite(x, y);
    case 35: return bn::sprite_items::c035.create_sprite(x, y);
    case 36: return bn::sprite_items::c036.create_sprite(x, y);
    case 37: return bn::sprite_items::c037.create_sprite(x, y);
    case 38: return bn::sprite_items::c038.create_sprite(x, y);
    case 39: return bn::sprite_items::c039.create_sprite(x, y);
    case 40: return bn::sprite_items::c040.create_sprite(x, y);
    case 41: return bn::sprite_items::c041.create_sprite(x, y);
    case 42: return bn::sprite_items::c042.create_sprite(x, y);
    case 43: return bn::sprite_items::c043.create_sprite(x, y);
    case 44: return bn::sprite_items::c044.create_sprite(x, y);
    case 45: return bn::sprite_items::c045.create_sprite(x, y);
    case 46: return bn::sprite_items::c046.create_sprite(x, y);
    case 47: return bn::sprite_items::c047.create_sprite(x, y);
    case 48: return bn::sprite_items::c048.create_sprite(x, y);
    case 49: return bn::sprite_items::c049.create_sprite(x, y);
    case 50: return bn::sprite_items::c050.create_sprite(x, y);
    case 51: return bn::sprite_items::c051.create_sprite(x, y);
    case 52: return bn::sprite_items::c052.create_sprite(x, y);
    case 53: return bn::sprite_items::c053.create_sprite(x, y);
    case 54: return bn::sprite_items::c054.create_sprite(x, y);
    case 55: return bn::sprite_items::c055.create_sprite(x, y);
    case 56: return bn::sprite_items::c056.create_sprite(x, y);
    case 57: return bn::sprite_items::c057.create_sprite(x, y);
    case 58: return bn::sprite_items::c058.create_sprite(x, y);
    case 59: return bn::sprite_items::c059.create_sprite(x, y);
    case 60: return bn::sprite_items::c060.create_sprite(x, y);
    case 61: return bn::sprite_items::c061.create_sprite(x, y);
    case 62: return bn::sprite_items::c062.create_sprite(x, y);
    case 63: return bn::sprite_items::c063.create_sprite(x, y);
    case 64: return bn::sprite_items::c064.create_sprite(x, y);
    case 65: return bn::sprite_items::c065.create_sprite(x, y);
    case 66: return bn::sprite_items::c066.create_sprite(x, y);
    case 67: return bn::sprite_items::c067.create_sprite(x, y);
    case 68: return bn::sprite_items::c068.create_sprite(x, y);
    case 69: return bn::sprite_items::c069.create_sprite(x, y);
    case 70: return bn::sprite_items::c070.create_sprite(x, y);
    case 71: return bn::sprite_items::c071.create_sprite(x, y);
    case 72: return bn::sprite_items::c072.create_sprite(x, y);
    case 73: return bn::sprite_items::c073.create_sprite(x, y);
    case 74: return bn::sprite_items::c074.create_sprite(x, y);
    case 75: return bn::sprite_items::c075.create_sprite(x, y);
    case 76: return bn::sprite_items::c076.create_sprite(x, y);
    case 77: return bn::sprite_items::c077.create_sprite(x, y);
    case 78: return bn::sprite_items::c078.create_sprite(x, y);
    case 79: return bn::sprite_items::c079.create_sprite(x, y);
    case 80: return bn::sprite_items::c080.create_sprite(x, y);
    case 81: return bn::sprite_items::c081.create_sprite(x, y);
    case 82: return bn::sprite_items::c082.create_sprite(x, y);
    case 83: return bn::sprite_items::c083.create_sprite(x, y);
    case 84: return bn::sprite_items::c084.create_sprite(x, y);
    case 85: return bn::sprite_items::c085.create_sprite(x, y);
    case 86: return bn::sprite_items::c086.create_sprite(x, y);
    case 87: return bn::sprite_items::c087.create_sprite(x, y);
    case 88: return bn::sprite_items::c088.create_sprite(x, y);
    case 89: return bn::sprite_items::c089.create_sprite(x, y);
    case 90: return bn::sprite_items::c090.create_sprite(x, y);
    case 91: return bn::sprite_items::c091.create_sprite(x, y);
    case 92: return bn::sprite_items::c092.create_sprite(x, y);
    case 93: return bn::sprite_items::c093.create_sprite(x, y);
    case 94: return bn::sprite_items::c094.create_sprite(x, y);
    case 95: return bn::sprite_items::c095.create_sprite(x, y);
    case 96: return bn::sprite_items::c096.create_sprite(x, y);
    case 97: return bn::sprite_items::c097.create_sprite(x, y);
    case 98: return bn::sprite_items::c098.create_sprite(x, y);
    case 99: return bn::sprite_items::c099.create_sprite(x, y);
    case 100: return bn::sprite_items::c100.create_sprite(x, y);
    case 101: return bn::sprite_items::c101.create_sprite(x, y);
    case 102: return bn::sprite_items::c102.create_sprite(x, y);
    case 103: return bn::sprite_items::c103.create_sprite(x, y);
    case 104: return bn::sprite_items::c104.create_sprite(x, y);
    case 105: return bn::sprite_items::c105.create_sprite(x, y);
    case 106: return bn::sprite_items::c106.create_sprite(x, y);
    case 107: return bn::sprite_items::c107.create_sprite(x, y);
    case 108: return bn::sprite_items::c108.create_sprite(x, y);
    case 109: return bn::sprite_items::c109.create_sprite(x, y);
    case 110: return bn::sprite_items::c110.create_sprite(x, y);
    case 111: return bn::sprite_items::c111.create_sprite(x, y);
    case 112: return bn::sprite_items::c112.create_sprite(x, y);
    case 113: return bn::sprite_items::c113.create_sprite(x, y);
    case 114: return bn::sprite_items::c114.create_sprite(x, y);
    case 115: return bn::sprite_items::c115.create_sprite(x, y);
    case 116: return bn::sprite_items::c116.create_sprite(x, y);
    case 117: return bn::sprite_items::c117.create_sprite(x, y);
    case 118: return bn::sprite_items::c118.create_sprite(x, y);
    case 119: return bn::sprite_items::c119.create_sprite(x, y);
    case 120: return bn::sprite_items::c120.create_sprite(x, y);
    case 121: return bn::sprite_items::c121.create_sprite(x, y);
    case 122: return bn::sprite_items::c122.create_sprite(x, y);
    case 123: return bn::sprite_items::c123.create_sprite(x, y);
    case 124: return bn::sprite_items::c124.create_sprite(x, y);
    case 125: return bn::sprite_items::c125.create_sprite(x, y);
    case 126: return bn::sprite_items::c126.create_sprite(x, y);
    case 127: return bn::sprite_items::c127.create_sprite(x, y);
    case 128: return bn::sprite_items::c128.create_sprite(x, y);
    case 129: return bn::sprite_items::c129.create_sprite(x, y);
    case 130: return bn::sprite_items::c130.create_sprite(x, y);
    default: return bn::sprite_items::c000.create_sprite(x, y);
    }
}

} // namespace gs

#endif

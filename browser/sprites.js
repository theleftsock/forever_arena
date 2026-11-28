// 12x12 pixel-art sprites drawn at SPRITE_SCALE px per cell = 24x24 px, same size as the unit circle (UNIT_R = 12).
// Every filled cell's center lies within an 11.5 px radius of the sprite center, so sprites stay inside the circle.
// Sprites face right; the renderer mirrors them when facing left.
// Palette: '.' transparent, 'T' = team color (filled in per side), rest fixed.
const SPRITE_SCALE = 2;
const SPRITE_WIDTH_SCALE = 0.8; // drawn 20% narrower: 24 px -> 19.2 px wide, still 24 px tall
const SPRITE_PALETTE = {
  K: '#000000', // outline
  S: '#f1c27d', // skin
  G: '#8c96a0', // steel
  B: '#7a4a21', // wood / leather
  Y: '#e6b800', // gold / magic
  W: '#ffffff', // cloth
  H: '#3b2a1a', // hair
};

const SPRITES = {
  warrior: [
    '....KKKK....',
    '...KGGGGK...',
    '...KKKKKK.G.',
    '...KSSSSK.G.',
    '..KKTTTTKKG.',
    '.KSKTTTTKYYY',
    '.KSKTTTTKSK.',
    '..KKTTTTKK..',
    '...KTTTTK...',
    '...KGKKGK...',
    '...KGKKGK...',
    '....KKKK....',
  ],
  tank: [
    '....KKKK....',
    '...KGGGGK...',
    '...KKKKKK...',
    '...KSSSSK...',
    'KKKKTTTTKK..',
    'KGGKTTTTTSK.',
    'KGYKTTTTTSK.',
    'KGGKTTTTKK..',
    '.KKKTTTTK...',
    '...KGKKGK...',
    '...KGKKGK...',
    '....KKKK....',
  ],
  archer: [
    '....KKKK....',
    '...KTTTTK...',
    '..KTSSSTKB..',
    '..KTSSSTK.B.',
    '..KKTTTTKKB.',
    '.KSTTTTTTSB.',
    '.KKTTTTTK.B.',
    '..KTTTTTK.B.',
    '...KBBBBK.B.',
    '...KTKKTKB..',
    '...KBKKBK...',
    '....KKKK....',
  ],
  mage: [
    '.....KK.....',
    '....KTTK....',
    '...KTTTTK.Y.',
    '..KKKKKKKKB.',
    '...KSSSSK.B.',
    '...KSSSSKSB.',
    '..KTTTTTTKB.',
    '..KTTYTTTKB.',
    '..KTTTTTTKB.',
    '.KTTTTTTTTK.',
    '..KKKKKKKK..',
    '....KKKK....',
  ],
  healer: [
    '....KKKK....',
    '...KHHHHK...',
    '...KSSSSK...',
    '...KSSSSK.Y.',
    '..KKWWWWKYYY',
    '.KSWWTTWWSY.',
    '.KKWTTTTWKY.',
    '..KWWTTWWK..',
    '..KWWWWWWK..',
    '..KWWWWWWK..',
    '..KKKKKKKK..',
    '....KKKK....',
  ],
};

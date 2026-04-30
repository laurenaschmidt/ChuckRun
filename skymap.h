
//{{BLOCK(skymap)

//======================================================================
//
//	skymap, 256x256@4, 
//	+ palette 256 entries, not compressed
//	+ 533 tiles (t|f|p reduced) not compressed
//	+ regular map (flat), not compressed, 32x32 
//	Total size: 512 + 17056 + 2048 = 19616
//
//	Time-stamp: 2026-04-13, 16:21:35
//	Exported by Cearn's GBA Image Transmogrifier, v0.8.3
//	( http://www.coranac.com/projects/#grit )
//
//======================================================================

#ifndef GRIT_SKYMAP_H
#define GRIT_SKYMAP_H

#define skymapTilesLen 17056
extern const unsigned short skymapTiles[8528];

#define skymapMapLen 2048
extern const unsigned short skymapMap[1024];

#define skymapPalLen 512
extern const unsigned short skymapPal[256];

#endif // GRIT_SKYMAP_H

//}}BLOCK(skymap)

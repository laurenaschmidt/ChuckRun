#include "gba.h"
#include "mode0.h"
#include "sprites.h"
#include "print.h"
#include "map.h"
#include "font.h"
#include "mode4.h"
#include "spriteSheet.h"
#include "collision1.h"
#include "level2.h"
#include "collision2.h"
#include "skymap.h"
#include "menuImage.h"
#include "instructionsImage.h"
#include "pauseImage.h"
#include "winImage.h"
#include "loseImage.h"
#include "digitalSound.h"
#include "music.h"
#include "bark.h"

#define MAPWIDTH 256
#define MAPHEIGHT 256

//enum for states
typedef enum {
    MENU,
    INSTRUCTIONS,
    GAME,
    PAUSE,
    LOSE,
    WIN
} GameState;
GameState state;

//struct for dog and squirrel sprites
typedef struct {
    int row;
    int col;
    int width;
    int height;
    int cdel;
} PLAYER;
PLAYER chucky;
PLAYER squirrel;

//struct for pinecone sprite
typedef struct {
    int row;
    int col;
    int width;
    int height;
    int active;
} PINECONE;
#define PINECONE_COUNT 10
#define FLOWER_COUNT 15
#define BUSH_COUNT 4
PINECONE bushes[BUSH_COUNT];
PINECONE pinecones[PINECONE_COUNT];

//stuff for flash between levels
#define REG_BLDCNT (*(volatile unsigned short*)0x4000050)
#define REG_BLDY (*(volatile unsigned short*)0x4000054)
#define BLEND_BLACK (2 << 6)
#define BLEND_BG0     (1 << 0)
#define BLEND_BG1     (1 << 1)
#define BLEND_SPRITES (1 << 4)

//variables
int pineconesCollected = 0;
int timeRemaining = 30;
unsigned short buttons;
unsigned short oldButtons;
int hOff = 0;
int vOff = 0;
OBJ_ATTR shadowOAM[128];
int level = 1;
int skyOff = 0;
int chuckyFlashTimer = 0;
int isMoving;
int aniCounter;
int aniState;
int facingRight;
int squirrelCounter;
int squirrelState;
int timeCounter;
int squirrelTimer = 0;
int invincible = 0;

//function declarations
void menu();
void instructions();
void game();
void pause();
void lose();
void win();
void initGame();
void initMenu();
void initInstructions();
void initPause();
void initWin();
void initLose();
void drawChucky();
inline unsigned char colorAt(int row, int col);
void loadLevel2();
void setUpDisplay();
void loadLevel1();
void game2();
inline unsigned char colorAt2(int x, int y);
void drawSquirrel();
void drawPinecones();
void updateSquirrel();
void drawFlower();
void drawScore();
void updateSound();
int rand();
void updateSquirrel2();
void game3();
void drawTimer();
void drawBush();
void initBushes();
int bushCollision();
void fadeOut();
void fadeIn();

//main loop for switching states
int main() {
    state = MENU;
    initMenu();
    while (1) {
        switch (state) {
            case MENU:
                menu();
                break;
            case INSTRUCTIONS:
                instructions();
                break;
            case GAME:
                if (level == 1) {
                    game();
                } else if (level == 2) {
                    game2();
                } else {
                    game3();
                }
                break;
            case PAUSE:
                pause();
                break;
            case LOSE:
                lose();
                level = 1;
                break;
            case WIN: 
                win();
                pineconesCollected = 0;
                level = 1;
                break;
        }
        oldButtons = buttons;
        buttons = REG_BUTTONS;
        updateSound();
        waitForVBlank();
    }
}

//start menu
void menu() {
    if (BUTTON_PRESSED(BUTTON_START)) {
        level = 1;
        setUpDisplay();
        initGame();
        state = GAME;
        timeRemaining = 30;
        invincible = 0;
    }
    if (BUTTON_PRESSED(BUTTON_SELECT)) {
        initInstructions();
        state = INSTRUCTIONS;
    }
}

//main game logic
void game() {
    hideSprites();
    isMoving = 0;
    int top = chucky.row;
    int bottom = chucky.row + chucky.height - 1;
    int left = chucky.col;
    int right = chucky.col + chucky.width - 1;
    timeCounter++;
    if (BUTTON_PRESSED(BUTTON_A)) {
        invincible = !invincible;
    }
    if (timeCounter % 60 == 0) {
        timeRemaining--;
    }
    if (BUTTON_PRESSED(BUTTON_B)) {
        squirrelTimer = 60;
        playSoundB(bark_data, bark_length, 0);
    }
    if (pineconesCollected == PINECONE_COUNT) {
        fadeOut();
        level = 2;
        for (int i = 0; i < PINECONE_COUNT; i++) {
            pinecones[i].active = 1;
        }
        pineconesCollected = 0;
        chucky.row = 100;
        chucky.col = 100;
        chuckyFlashTimer = 0;
        timeRemaining = 30;
        loadLevel1();
        fadeIn();
    }
    if (BUTTON_PRESSED(BUTTON_START)) {
        initPause();
        pauseSounds();
        state = PAUSE;
    }
    if (BUTTON_HELD(BUTTON_RIGHT) && chucky.col < 300) {
            chucky.col++;
            hOff++;
            isMoving = 1;
            facingRight = 1;
}
    if (BUTTON_HELD(BUTTON_LEFT) && chucky.col > 0) {
        chucky.col--;
        hOff--;
        isMoving = 1;
        facingRight = 0;
}
    if (BUTTON_HELD(BUTTON_DOWN) && chucky.row + 32 < 256 ) {
        chucky.row++;
        vOff++;
        isMoving = 1;
}
    if (BUTTON_HELD(BUTTON_UP) && chucky.row >= 100) {
        chucky.row--;
        vOff--;
        isMoving = 1;
}


    if (isMoving) {
        aniCounter++;
        if (aniCounter % 10 == 0) {
            aniState++;
            if (aniState > 2) {
                aniState = 0;
            }
        }
    } else {
        aniState = 0;
        aniCounter = 0;
    }


    for (int i = 0; i < PINECONE_COUNT; i++) { 
        if (pinecones[i].active) { 
            if (collision(chucky.col, chucky.row, 32, 32, pinecones[i].col, pinecones[i].row, pinecones[i].width, pinecones[i].height)) { 
                pinecones[i].active = 0; 
                pineconesCollected++; 
                chuckyFlashTimer = 10;
            } 
        } 
    }

    if (chuckyFlashTimer > 0) {
        SPRITE_PAL[1] = RGB(26, 0, 15);
        chuckyFlashTimer--;
    } else {
        SPRITE_PAL[1] = RGB(30, 24, 0);
    }

    if (vOff < 0) {
        vOff = 0;
    }
    if (vOff > MAPHEIGHT - SCREENHEIGHT) {
        vOff = MAPHEIGHT - SCREENHEIGHT;
    }
    if (hOff < 0) {
        hOff = 0;
    }
    if (hOff > MAPWIDTH - SCREENWIDTH + 100) {
        hOff = MAPWIDTH - SCREENWIDTH + 100;
    }
    if (collision(chucky.col, chucky.row, 32, 32, squirrel.col, squirrel.row, squirrel.width, squirrel.height) || timeRemaining <= 0) {
        if (!invincible) {
            initLose();
            pineconesCollected = 0;
            stopSounds();
            state = LOSE;
        }
    
    }
    updateSquirrel();
    drawChucky();
    drawPinecones();
    drawFlower();
    drawScore();
    drawSquirrel();
    drawTimer();
    skyOff++;
    REG_BG0HOFF = hOff;
    REG_BG0VOFF = vOff;
    REG_BG1HOFF = (hOff / 4) + skyOff;
    REG_BG1VOFF = vOff / 2;
    DMANow(3, shadowOAM, OAM, 128*4);
}

//pause screen
void pause() {
    if (BUTTON_PRESSED(BUTTON_START)) {
        setUpDisplay();
        unpauseSounds();
        state = GAME;
    }
    if (BUTTON_PRESSED(BUTTON_SELECT)) {
        initMenu();
        stopSounds();
        level = 1;
        pineconesCollected = 0;
        state = MENU;
    }
}

//win screen
void win() {
    if (BUTTON_PRESSED(BUTTON_START)) {
        initMenu();
        state = MENU;
    }
}

//lose screen
void lose() {
    if (BUTTON_PRESSED(BUTTON_START)) {
        initMenu();
        state = MENU;
    }
}

//instructions screen
void instructions() {
    if (BUTTON_PRESSED(BUTTON_START)) {
        initMenu();
        state = MENU;
    }
}

//initialize chucky, squirrel, and pinecone values
void initGame() {
    chucky.row = 100;
    chucky.col = 100;
    chucky.width = 32;
    chucky.height = 32;
    squirrel.row = 200;
    squirrel.col = 200;
    squirrel.width = 32;
    squirrel.height = 32;
    squirrel.cdel = 1;

    for (int i = 0; i < PINECONE_COUNT; i++) {
        pinecones[i].row = (rand() % (240-140)) + 140;
        pinecones[i].col = (i * (MAPWIDTH / PINECONE_COUNT)) + (rand() % 20);
        pinecones[i].height = 16;
        pinecones[i].width = 16;
        pinecones[i].active = 1;
    }
    initBushes();
    hOff = 10;
    vOff = 10;
    playSoundA(music_data, music_length, 1);
    timeRemaining = 30;
}

//set up mode 4 for menu
void initMenu() {
    REG_DISPCTL = MODE(4) | BG_ENABLE(2);
    DMANow(3, menuImagePal, BG_PALETTE, menuImagePalLen / 2);
    drawFullscreenImage4(menuImageBitmap);  
}

//set up mode 4 for instructions
void initInstructions() {
    REG_DISPCTL = MODE(4) | BG_ENABLE(2);
    DMANow(3, instructionsImagePal, BG_PALETTE, instructionsImagePalLen/2);
    drawFullscreenImage4(instructionsImageBitmap);
    //BG_PALETTE[1] = RGB(255, 255, 255);
    //fillScreen4(0);
    //drawString4(80, 50, "PRESS START TO GO TO THE MENU",  1);
    //drawString4(50, 20, "THIS IS THE INSTRUCTIONS PAGE",  1);
}

//set up mode 4 for pause
void initPause() {
    REG_DISPCTL = MODE(4) | BG_ENABLE(2);
    DMANow(3, pauseImagePal, BG_PALETTE, pauseImagePalLen/2);
    drawFullscreenImage4(pauseImageBitmap);
}

//set up mode 4 for win
void initWin() {
    REG_DISPCTL = MODE(4) | BG_ENABLE(2);
    DMANow(3, winImagePal, BG_PALETTE, winImagePalLen/2);
    drawFullscreenImage4(winImageBitmap);
}

//set up mode 4 for lose
void initLose() {
    REG_DISPCTL = MODE(4) | BG_ENABLE(2);
    DMANow(3, loseImagePal, BG_PALETTE, loseImagePalLen/2);
    drawFullscreenImage4(loseImageBitmap);
}

//drawing sprite
void drawChucky() {
    int row = chucky.row - vOff;
    int col = chucky.col - hOff;
    int tileRow;
    int tileCol;
    if (isMoving) {
        if (aniState == 0) {
            tileCol = 0;
            tileRow = 11;
        } else if (aniState == 1) {
            tileCol = 0;
            tileRow = 15;
        } else {
            tileCol = 0;
            tileRow = 19;
        }
    } else {
        tileCol = 23;
        tileRow = 0;
    }
    shadowOAM[0].attr0 = ATTR0_Y(row) | ATTR0_SQUARE | ATTR0_4BPP;
    if (!facingRight) {
        shadowOAM[0].attr1 = ATTR1_X(col) | ATTR1_MEDIUM | ATTR1_HFLIP;
    } else {
        shadowOAM[0].attr1 = ATTR1_X(col) | ATTR1_MEDIUM;
    }
    shadowOAM[0].attr2 = ATTR2_TILEID(tileCol, tileRow) | ATTR2_PALROW(0);
}

//checking color in collision map
inline unsigned char colorAt(int row, int col) {
    return ((unsigned char *) collision1Map) [OFFSET(col, row, 256)];
}

//setting up for level 2
void loadLevel2() {
    REG_DISPCTL = MODE(0) | BG_ENABLE(0) | SPRITE_ENABLE;
    REG_BG0CNT = BG_CHARBLOCK(0) | BG_SCREENBLOCK(28) | BG_SIZE_SMALL | BG_4BPP;
    DMANow(3, level2Pal, BG_PALETTE, level2PalLen / 2);
    DMANow(3, level2Tiles, &CHARBLOCK[0], level2TilesLen / 2);
    DMANow(3, level2Map, &SCREENBLOCK[28], level2MapLen / 2);
    DMANow(3, spriteSheetTiles, &CHARBLOCK[4], spriteSheetTilesLen/2);
    DMANow(3, spriteSheetPal, SPRITE_PAL, spriteSheetPalLen/2);
}

//setting up mode 0
void setUpDisplay() {
    REG_DISPCTL = MODE(0) | BG_ENABLE(0) | BG_ENABLE(1) | SPRITE_ENABLE;
    REG_BG0CNT = BG_CHARBLOCK(0) | BG_SCREENBLOCK(28) | BG_SIZE_SMALL | BG_4BPP;
    REG_BG1CNT = BG_CHARBLOCK(1) | BG_SCREENBLOCK(27) | BG_SIZE_SMALL | BG_4BPP;

    REG_BLDCNT = BLEND_BLACK | BLEND_BG0 | BLEND_BG1 | BLEND_SPRITES;
    
    setupSounds();
    if (level == 1) {
        loadLevel1();
    } else {
        loadLevel1();
    }
}

//setting up for level 1
void loadLevel1() {
    DMANow(3, mapPal, BG_PALETTE, mapPalLen / 2);
    //DMANow(3, skymapPal, BG_PALETTE, skymapPalLen / 2);
    DMANow(3, mapTiles, &CHARBLOCK[0], mapTilesLen / 2);
    DMANow(3, mapMap, &SCREENBLOCK[28], mapMapLen / 2);
    DMANow(3, skymapTiles, &CHARBLOCK[1], skymapTilesLen / 2);
    DMANow(3, skymapMap, &SCREENBLOCK[27], skymapMapLen / 2);
    DMANow(3, spriteSheetTiles, &CHARBLOCK[4], spriteSheetTilesLen/2);
    DMANow(3, spriteSheetPal, SPRITE_PAL, spriteSheetPalLen/2);
    REG_BG1HOFF = 0;
    REG_BG1VOFF = 0;
}

// game logic for level 2
void game2() {
    hideSprites();
    int centerRow = chucky.row + 32;
    int centerCol = chucky.col + 32;
    isMoving = 0;
    timeCounter++;
    if (timeCounter % 60 == 0) {
        timeRemaining--;
    }
     if (BUTTON_PRESSED(BUTTON_A)) {
        invincible = !invincible;
    }
    if (BUTTON_PRESSED(BUTTON_B)) {
        squirrelTimer = 60;
        playSoundB(bark_data, bark_length, 0);
    }
    if (BUTTON_PRESSED(BUTTON_START)) {
        initPause();
        pauseSounds();
        state = PAUSE;
    }
    if (pineconesCollected == PINECONE_COUNT) {
        fadeOut();
        level = 3;
        for (int i = 0; i < PINECONE_COUNT; i++) {
            pinecones[i].active = 1;
        }
        pineconesCollected = 0;
        chucky.row = 100;
        chucky.col = 100;
        chuckyFlashTimer = 0;
        timeRemaining = 30;
        loadLevel1();
        fadeIn();
    }
    if (BUTTON_HELD(BUTTON_RIGHT) && chucky.col + 32 < 256) {
            chucky.col++;
            hOff++;
            isMoving = 1;
            facingRight = 1;
    }
    if (BUTTON_HELD(BUTTON_LEFT) && chucky.col > 0) {
            chucky.col--;
            hOff--;
            isMoving = 1;
            facingRight = 0;
    }
    if (BUTTON_HELD(BUTTON_DOWN) && chucky.row + 32 < 256) { 
            chucky.row++;
            vOff++;
            isMoving = 1;
    }
    if (BUTTON_HELD(BUTTON_UP) && chucky.row >= 100) {
            chucky.row--;
            vOff--;
            isMoving = 1;
    }

    if (isMoving) {
        aniCounter++;
        if (aniCounter % 10 == 0) {
            aniState++;
            if (aniState > 2) {
                aniState = 0;
            }
        }
    } else {
        aniState = 0;
        aniCounter = 0;
    }

    for (int i = 0; i < PINECONE_COUNT; i++) {
        if (pinecones[i].active) {
            if (collision(chucky.col, chucky.row, 32, 32, pinecones[i].col, pinecones[i].row, pinecones[i].width, pinecones[i].height)) {
                pinecones[i].active = 0;
                pineconesCollected++;
                chuckyFlashTimer = 10;
            }
        }
    }

    if (chuckyFlashTimer > 0) {
        SPRITE_PAL[1] = RGB(26, 0, 15);
        chuckyFlashTimer--;
    } else {
        SPRITE_PAL[1] = RGB(30, 24, 0);
    }

    if (!invincible && collision(chucky.col, chucky.row, 32, 32, squirrel.col, squirrel.row, squirrel.width, squirrel.height) || timeRemaining <= 0) {
        initLose();
        pineconesCollected = 0;
        stopSounds();
        state = LOSE;
    }
    if (hOff < 0) {
        hOff = 0;
    }
    if (hOff > MAPWIDTH - SCREENWIDTH) {
        hOff = MAPWIDTH - SCREENWIDTH;
    }
    if (vOff < 0) {
        vOff = 0;
    }
    if (vOff > MAPHEIGHT - SCREENHEIGHT) {
        vOff = MAPHEIGHT - SCREENHEIGHT;
    }
    REG_BG0HOFF = hOff;
    REG_BG0VOFF = vOff;
    skyOff++;
    REG_BG1HOFF = (hOff * 2) + skyOff;
    REG_BG1VOFF = vOff * 2;

    updateSquirrel2();
    drawChucky();
    drawSquirrel();
    drawPinecones();
    drawFlower();
    drawScore();
    drawTimer();
    DMANow(3, shadowOAM, OAM, 128*4);
}

//checking color in collision2 map
inline unsigned char colorAt2(int x, int y) {
    return ((unsigned char *) collision2Map) [OFFSET(y, x, 256)];
}

//drawing squirrel
void drawSquirrel() {
    int row = squirrel.row - vOff;
    int col = squirrel.col - hOff;
    int tileCol;
    if (squirrelState == 0) {
        tileCol = 0;
    } else if (squirrelState == 1) {
        tileCol = 4;
    } else {
        tileCol = 8;
    }
    shadowOAM[1].attr0 = ATTR0_Y(row) | ATTR0_SQUARE | ATTR0_4BPP;
    if (squirrel.cdel < 1) {
        shadowOAM[1].attr1 = ATTR1_X(col) | ATTR1_MEDIUM;
    } else {
        shadowOAM[1].attr1 = ATTR1_X(col) | ATTR1_MEDIUM  | ATTR1_HFLIP;
    }
    shadowOAM[1].attr2 = ATTR2_TILEID(tileCol,24) | ATTR2_PALROW(0);
}

//drawing pinecones
void drawPinecones() {
    for (int i = 0; i < PINECONE_COUNT; i++) {
        if (pinecones[i].active) {
            int row = pinecones[i].row - vOff;
            int col = pinecones[i].col - hOff;
            shadowOAM[2+i].attr0 = ATTR0_Y(row) | ATTR0_SQUARE | ATTR0_4BPP;
            shadowOAM[2+i].attr1 = ATTR1_X(col) | ATTR1_SMALL;
            shadowOAM[2+i].attr2 = ATTR2_TILEID(10, 0) | ATTR2_PALROW(0);
        } else {
            shadowOAM[2+i].attr0 = ATTR0_HIDE;
        }
    }
}

//updating squirrel movement
void updateSquirrel() {
    int direction = squirrel.cdel;
    if (squirrelTimer > 0) {
        squirrelTimer--;
        direction = -squirrel.cdel;
    } 
    squirrel.col += direction;
        if (squirrel.col <= 0 || squirrel.col + squirrel.width >= MAPWIDTH) {
            squirrel.cdel *= -1;
        }
        squirrelCounter++;
        if (squirrelCounter % 10 == 0) {
            squirrelState++;
            if (squirrelState > 2) {
                squirrelState = 0;
            }
        }
            
}

//drawing flowers
void drawFlower() {
    for (int i = 0; i < FLOWER_COUNT; i++) {
        int row = 110 - vOff;
        int col = (i * 25) - hOff;
        shadowOAM[20+i].attr0 = ATTR0_Y(row) | ATTR0_SQUARE | ATTR0_4BPP;
        shadowOAM[20+i].attr1 = ATTR1_X(col) | ATTR1_SMALL;
        shadowOAM[20+i].attr2 = ATTR2_TILEID(17,1) | ATTR2_PALROW(0);
    }
}

void drawScore() {
    for (int i = 0; i < 6; i++) {
        shadowOAM[40+i].attr0 = ATTR0_Y(5) | ATTR0_SQUARE | ATTR0_4BPP;
        shadowOAM[40+i].attr1 = ATTR1_X(5+i*8) | ATTR1_TINY;
        shadowOAM[40+i].attr2 = ATTR2_TILEID(i, 5) | ATTR2_PALROW(0);
    }
    int tens = pineconesCollected / 10;
    int ones = pineconesCollected % 10;
    shadowOAM[46].attr0 = ATTR0_Y(5) | ATTR0_SQUARE | ATTR0_4BPP;
    shadowOAM[46].attr1 = ATTR1_X(8 + 5*8) | ATTR1_TINY;
    shadowOAM[46].attr2 = ATTR2_TILEID(tens, 7) | ATTR2_PALROW(0);
    shadowOAM[47].attr0 = ATTR0_Y(5) | ATTR0_SQUARE | ATTR0_4BPP;
    shadowOAM[47].attr1 = ATTR1_X(8 + 6*8) | ATTR1_TINY;
    shadowOAM[47].attr2 = ATTR2_TILEID(ones, 7) | ATTR2_PALROW(0);
}

//updating sound
void updateSound() {
    if (soundA.isPlaying) {
        soundA.vBlankCount++;

        if (soundA.vBlankCount >= soundA.durationInVBlanks) {
            if (soundA.looping) {
                playSoundA(soundA.data, soundA.dataLength, 1);
            } else {
                soundA.isPlaying = 0;
                DMA[1].ctrl = 0;
            }
        }
    }
    if (soundB.isPlaying) {
        soundB.vBlankCount++;
        if (soundB.vBlankCount >= soundB.durationInVBlanks) {
            if (soundB.looping) {
                soundB.vBlankCount = 0;
                playSoundB(soundB.data, soundB.dataLength, 1);
            } else {
                soundB.isPlaying = 0;

                DMA[2].ctrl = 0;
                REG_TM1CNT = 0;
            }
     }
    }
}

void updateSquirrel2() {
    if (squirrelTimer > 0) {
        squirrelTimer--;
        if (squirrelCounter % 3 == 0) {
            if (squirrel.row > chucky.row) {
                squirrel.row++;
                squirrel.cdel = 1;
            } 
            else if (squirrel.row < chucky.row) {
                squirrel.row--;
                squirrel.cdel = -1;
            }
            if (squirrel.col > chucky.col) {
                squirrel.col++;
            }
            else if (squirrel.col < chucky.col) {
                squirrel.col--;
            }
        }
    } else {
        if (squirrelCounter % 3 == 0) {
            if (squirrel.row > chucky.row) {
                squirrel.row--;
                squirrel.cdel = -1;
            } 
            else if (squirrel.row < chucky.row) {
            squirrel.row++;
                squirrel.cdel = 1;
            }
            if (squirrel.col > chucky.col) {
                squirrel.col--;
            }
            else if (squirrel.col < chucky.col) {
                squirrel.col++;
            }
        }
    }

    squirrelCounter++;
    if (squirrelCounter % 10 == 0) {
        squirrelState++;
        if (squirrelState > 2) {
            squirrelState = 0;
        }
    }
}


// game logic for level 3
void game3() {
    hideSprites();
    int centerRow = chucky.row + 32;
    int centerCol = chucky.col + 32;
    isMoving = 0;
    timeCounter++;
    if (timeCounter % 60 == 0) {
        timeRemaining--;
    }  
    if (BUTTON_PRESSED(BUTTON_A)) {
        invincible = !invincible;
    }
    if (BUTTON_PRESSED(BUTTON_B)) {
        squirrelTimer = 60;
        playSoundB(bark_data, bark_length, 0);
    }
    if (BUTTON_PRESSED(BUTTON_START)) {
        initPause();
        pauseSounds();
        state = PAUSE;
    }
    if (pineconesCollected == PINECONE_COUNT) {
        timeRemaining = 30;
        initWin();
        stopSounds();
        state = WIN;
    }
    if (BUTTON_HELD(BUTTON_RIGHT) && chucky.col + 32 < 256 ) {
            chucky.col++;
            hOff++;
            isMoving = 1;
            facingRight = 1;
            if (!bushCollision()) {
                chucky.col--;
                hOff--;
            }
     }
    if (BUTTON_HELD(BUTTON_LEFT) && chucky.col > 0) {
            chucky.col--;
            hOff--;
            isMoving = 1;
            facingRight = 0;
            if (!bushCollision()) {
                chucky.col++;
                hOff++;
            }
    }
    if (BUTTON_HELD(BUTTON_DOWN) && chucky.row + 32 < 256 ) { 
            chucky.row++;
            vOff++;
            isMoving = 1;
            if (!bushCollision()) {
                chucky.row--;
                vOff--;
            }
    }
    if (BUTTON_HELD(BUTTON_UP) && chucky.row >= 100){
            chucky.row--;
            vOff--;
            isMoving = 1;
            if (!bushCollision()) {
                chucky.row++;
                vOff++;
            }
    }

    if (isMoving) {
        aniCounter++;
        if (aniCounter % 10 == 0) {
            aniState++;
            if (aniState > 2) {
                aniState = 0;
            }
        }
    } else {
        aniState = 0;
        aniCounter = 0;
    }

    for (int i = 0; i < PINECONE_COUNT; i++) {
        if (pinecones[i].active) {
            if (collision(chucky.col, chucky.row, 32, 32, pinecones[i].col, pinecones[i].row, pinecones[i].width, pinecones[i].height)) {
                pinecones[i].active = 0;
                pineconesCollected++;
                chuckyFlashTimer = 10;
            }
        }
    }

    if (chuckyFlashTimer > 0) {
        SPRITE_PAL[1] = RGB(26, 0, 15);
        chuckyFlashTimer--;
    } else {
        SPRITE_PAL[1] = RGB(30, 24, 0);
    }

    if (!invincible && collision(chucky.col, chucky.row, 32, 32, squirrel.col, squirrel.row, squirrel.width, squirrel.height)  || timeRemaining <= 0) {
        initLose();
        pineconesCollected = 0;
        stopSounds();
        state = LOSE;
    }

    if (hOff < 0) {
        hOff = 0;
    }
    if (hOff > MAPWIDTH - SCREENWIDTH) {
        hOff = MAPWIDTH - SCREENWIDTH;
    }
    if (vOff < 0) {
        vOff = 0;
    }
    if (vOff > MAPHEIGHT - SCREENHEIGHT) {
        vOff = MAPHEIGHT - SCREENHEIGHT;
    }
    REG_BG0HOFF = hOff;
    REG_BG0VOFF = vOff;
    skyOff++;
    REG_BG1HOFF = (hOff * 2) + skyOff;
    REG_BG1VOFF = vOff * 2;

    updateSquirrel2();
    drawChucky();
    drawSquirrel();
    drawPinecones();
    drawFlower();
    drawScore();
    drawTimer();
    drawBush();
    DMANow(3, shadowOAM, OAM, 128*4);
}


void drawTimer() {
    for (int i = 0; i < 6; i++) {
        shadowOAM[50+i].attr0 = ATTR0_Y(5) | ATTR0_SQUARE | ATTR0_4BPP;
        shadowOAM[50+i].attr1 = ATTR1_X(5+i*8) | ATTR1_TINY;
        shadowOAM[50+i].attr2 = ATTR2_TILEID(i, 5) | ATTR2_PALROW(0);
    }
    int tens = timeRemaining / 10;
    int ones = timeRemaining % 10;
    shadowOAM[56].attr0 = ATTR0_Y(5) | ATTR0_SQUARE | ATTR0_4BPP;
    shadowOAM[56].attr1 = ATTR1_X(160 + 5*8) | ATTR1_TINY;
    shadowOAM[56].attr2 = ATTR2_TILEID(tens, 7) | ATTR2_PALROW(0);
    shadowOAM[57].attr0 = ATTR0_Y(5) | ATTR0_SQUARE | ATTR0_4BPP;
    shadowOAM[57].attr1 = ATTR1_X(160 + 6*8) | ATTR1_TINY;
    shadowOAM[57].attr2 = ATTR2_TILEID(ones, 7) | ATTR2_PALROW(0);
}

void initBushes() {
    for (int i = 0; i < BUSH_COUNT; i++) {
        int valid = 0;
        while (!valid) {
            valid = 1;
            bushes[i].row = (rand() % (240 - 140)) + 140;
            bushes[i].col = rand() % (MAPWIDTH - 24);
            bushes[i].width = 32;
            bushes[i].height = 16;
            for (int j = 0; j < PINECONE_COUNT; j++) {
                if (collision(bushes[i].col, bushes[i].row, 32, 16,pinecones[j].col, pinecones[j].row,pinecones[j].width, pinecones[j].height)) {
                    valid = 0;
                    break;
                }
            }
            for (int k = 0; k < i; k++) {
                if (collision(bushes[i].col, bushes[i].row, 32, 16,bushes[k].col, bushes[k].row, 24, 16)) {
                    valid = 0;
                    break;
                }
            }
        }
    }
}

//bush sprite
void drawBush() {
    for (int i = 0; i < BUSH_COUNT; i++) {
            shadowOAM[60+i].attr0 = ATTR0_Y(bushes[i].row - vOff) | ATTR0_WIDE | ATTR0_4BPP;
            shadowOAM[60+i].attr1 = ATTR1_X(bushes[i].col - hOff) | ATTR1_MEDIUM;
            shadowOAM[60+i].attr2 = ATTR2_TILEID(5,15) | ATTR2_PALROW(1);
        }
    
    }


//check if bush is in a good position
int bushCollision() {
    for (int i = 0; i < BUSH_COUNT; i++) {
        if (collision(bushes[i].col, bushes[i].row, 24, 16, chucky.col, chucky.row, chucky.width, chucky.height)) {
            return 0;
        } 
    }
    return 1;
}

//for change in level
void fadeOut() {
    for (int i = 0; i <= 16; i++) {
        REG_BLDY = i;
        waitForVBlank();
    }
}

//for change in level
void fadeIn() {
    for (int i = 16; i >= 0; i--) {
        REG_BLDY = i;
        waitForVBlank();
    }
}
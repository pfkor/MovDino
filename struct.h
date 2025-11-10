#ifndef STRUCT_H
#define STRUCT_H

#define BLANK_TILE '_'
#define DINO_TILE '#'
#define PIT_TILE '%'
#define MOUNTAIN_TILE '^'
#define TREE_TILE '&'
#define STONE_TILE '@'

typedef struct {
    int width, height;
    char **tiles;
} Field;

typedef struct {
    int x, y;
} Dino;

typedef enum {
    DIR_UP,
    DIR_RIGHT,
    DIR_DOWN,
    DIR_LEFT,
    DIR_UNKNOWN,
} Dir;

typedef enum {
    CMD_SIZE, CMD_START,
    CMD_MOVE,
    CMD_PAINT,
    CMD_DIG, CMD_MOUND,
    CMD_JUMP,
    CMD_GROW, CMD_CUT,
    CMD_MAKE, CMD_PUSH,
    CMD_EXEC, CMD_LOAD,
    CMD_IF,
    CMD_UNDO,
    CMD_UNKNOWN,
    CMD_WRONG_FORMAT,
} CmdType;

typedef enum {
    RES_SUCCESS, RES_WARNING, RES_ERROR, RES_FATAL_ERROR,
} Code;

typedef struct{
    Code code;
    char message[256];
} CmdResult;

typedef struct {
    CmdType type;
    union {
        struct { int w, h; } size;
        struct { int x, y; } start;

        struct { Dir dir; } move;
        struct { Dir dir; int shift; } jump;
        
        struct { Dir dir; } dig;
        struct { Dir dir; } mound;
        struct { Dir dir; } grow;
        struct { Dir dir; } cut;
        struct { Dir dir; } make;
        struct { Dir dir; } push;
        
        struct { char c; } paint;
        struct { int x, y; char c; char subcommand[256]; } ifthen;

        struct { char filepath[256]; } exec;
        struct { char filepath[256]; } load;    
    } data;
} Cmd;

#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
    #include <io.h>
    #define access _access 
    #define F_OK 0
    #define W_OK 2
    #define R_OK 4
#else
    #include <unistd.h>
#endif

#include "struct.h"

int init_field(Field *field, int w, int h){
    field->width = w;
    field->height = h;

    field->tiles = malloc(sizeof(char *) * h);
    if (field->tiles == NULL){
        return 0;
    }
    
    for (int i = 0; i < h; i++){
        field->tiles[i] = malloc(sizeof(char) * w);

        if (field->tiles[i] == NULL){
            for (int j = 0; j < i; j++){
                free(field->tiles[j]);
            }
            free(field->tiles);
            return 0;
        }

        for (int j = 0; j < w; j++){
            field->tiles[i][j] = BLANK_TILE;
        }
    }
    return 1;
}   

int copy_field(Field *dest, Field *source){
    dest->width = source->width;
    dest->height = source->height;
    dest->tiles = malloc(sizeof(char*) * source->height);
    
    for (int y = 0; y < source->height; y++){
        dest->tiles[y] = malloc(sizeof(char) * source->width);
        for (int x = 0; x < source->width; x++){
            dest->tiles[y][x] = source->tiles[y][x]; 
        }
    }
    return 1;
}

int free_field(Field *field){
    if (field->tiles != NULL){
        for (int i = 0; i < field->height; i++){
            free(field->tiles[i]);
        }
        free(field->tiles);
        field->tiles = NULL;
    }
    field->width = 0;
    field->height = 0;
    return 1;
}

int set_tile(Field *field, int x, int y, char c){
    field->tiles[y][x] = c;
    return 1;
}

int new_coords(Field *field, int x, int y, Dir dir, int *nx, int *ny){
    int dx = 0, dy = 0;

    switch (dir){
        case DIR_UP: 
            dy--;
            break;
        case DIR_RIGHT: 
            dx++;
            break;
        case DIR_DOWN: 
            dy++;
            break;
        case DIR_LEFT: 
            dx--;
            break;
    }
    
    *nx = (x + dx + field->width) % field->width;
    *ny = (y + dy + field->height) % field->height;
    return 1;
}

CmdResult execute_size(Cmd command, Field *field, Field *canvas){    
    int w = command.data.size.w;
    int h = command.data.size.h;

    if (w < 10 || h < 10 || w > 100 || h > 100){
        return (CmdResult){RES_FATAL_ERROR, "Field size out of bounds. Allowed range: 10-100."};
    }

    Field new_field = {0, 0, NULL};
    Field new_canvas = {0, 0, NULL};

    if (!init_field(&new_field, w, h) || !init_field(&new_canvas, w, h)){
        free_field(&new_field);
        free_field(&new_canvas);
        return (CmdResult){RES_FATAL_ERROR, "Failed to initialize field."};
    }

    free_field(field);
    free_field(canvas);

    *field = new_field;
    *canvas = new_canvas;

    return (CmdResult){RES_SUCCESS};
}

CmdResult execute_start(Cmd command, Dino *dino, Field *field){
    int x = command.data.start.x - 1;
    int y = command.data.start.y - 1;
    
    if (x < 0 || x >= field->width || y < 0 || y >= field->height){
        return (CmdResult){RES_FATAL_ERROR, "Dino position is out of field bounds."};
    }

    dino->x = x;
    dino->y = y;
    
    return (CmdResult){RES_SUCCESS};
}

CmdResult execute_move(Cmd command, Dino *dino, Field *field){
    Dir dir = command.data.move.dir;
    if (dir == DIR_UNKNOWN) {
        return (CmdResult){RES_ERROR, "Unknown direction."};
    }

    int nx, ny;
    new_coords(field, dino->x, dino->y, dir, &nx, &ny);
    
    switch (field->tiles[ny][nx]){
        case PIT_TILE:
            return (CmdResult){RES_FATAL_ERROR, "Dino stepped into a pit."};
        case MOUNTAIN_TILE:
            return (CmdResult){RES_WARNING, "Mountain ahead. Move ignored."};
        case TREE_TILE:
            return (CmdResult){RES_WARNING, "Tree ahead. Move ignored."};
        case STONE_TILE:
            return (CmdResult){RES_WARNING, "Stone ahead. Move ignored."};
        default:
            dino->x = nx;
            dino->y = ny;
            return (CmdResult){RES_SUCCESS};
    }
}

CmdResult execute_paint(Cmd command, Dino *dino, Field *canvas){
    // Color must be small letter (a-z)
    if (command.data.paint.c < 'a' || 'z' < command.data.paint.c){
        return (CmdResult){RES_WARNING, "Invalid paint value. Must be a single lowercase letter (a-z)."};
    }

    canvas->tiles[dino->y][dino->x] = command.data.paint.c;
    
    return (CmdResult){RES_SUCCESS};
}

CmdResult execute_dig(Cmd command, Dino *dino, Field *field){
    Dir dir = command.data.move.dir;
    if (dir == DIR_UNKNOWN) {
        return (CmdResult){RES_ERROR, "Unknown direction."};
    }

    int nx, ny;
    new_coords(field, dino->x, dino->y, dir, &nx, &ny);

    field->tiles[ny][nx] = PIT_TILE;
    
    return (CmdResult){RES_SUCCESS};
}

CmdResult execute_mound(Cmd command, Dino *dino, Field *field){
    Dir dir = command.data.move.dir;
    if (dir == DIR_UNKNOWN) {
        return (CmdResult){RES_ERROR, "Unknown direction."};
    }

    int nx, ny;
    new_coords(field, dino->x, dino->y, dir, &nx, &ny);
    
    field->tiles[ny][nx] = field->tiles[ny][nx] == PIT_TILE ? BLANK_TILE : MOUNTAIN_TILE;
    return (CmdResult){RES_SUCCESS};
}

CmdResult execute_jump(Cmd command, Dino *dino, Field *field){
    Dir dir = command.data.jump.dir;
    int shift = command.data.jump.shift;

    if (dir == DIR_UNKNOWN){
        return (CmdResult){RES_ERROR, "Unknown direction."};
    }

    if (shift < 0) {
        return (CmdResult){RES_ERROR, "Invalid jump length. Must be natural number."};
    } else if (shift == 0){
        return (CmdResult){RES_SUCCESS};
    }

    int x = dino->x, y = dino->y;
    int newx, newy;
    for (int i = 0; i < command.data.jump.shift; i++){
        new_coords(field, x, y, dir, &newx, &newy);

        switch (field->tiles[newy][newx]){
            case MOUNTAIN_TILE: 
                dino->x = x; 
                dino->y = y;
                return (CmdResult){RES_WARNING, "Jump blocked by mountain. Stopped before obstacle."};
            case TREE_TILE: 
                dino->x = x; 
                dino->y = y;
                return (CmdResult){RES_WARNING, "Jump blocked by tree. Stopped before obstacle."};
            case STONE_TILE: 
                dino->x = x; 
                dino->y = y;
                return (CmdResult){RES_WARNING, "Jump blocked by stone. Stopped before obstacle."};
            case PIT_TILE:
                if (i == shift - 1) return (CmdResult){RES_FATAL_ERROR, "Jump landed on pit."};
        }
        x = newx;
        y = newy;
    }
    dino->x = newx; 
    dino->y = newy;
    return (CmdResult){RES_SUCCESS};
}

CmdResult execute_grow(Cmd command, Dino *dino, Field *field){
    Dir dir = command.data.grow.dir;
    if (dir == DIR_UNKNOWN) {
        return (CmdResult){RES_ERROR, "Unknown direction."};
    }

    int nx, ny;
    new_coords(field, dino->x, dino->y, dir, &nx, &ny);
    
    if (field->tiles[ny][nx] != BLANK_TILE) return (CmdResult){RES_WARNING, "Cannot grow tree on non-empty cell."};
    field->tiles[ny][nx] = TREE_TILE;
    
    return (CmdResult){RES_SUCCESS};
}

CmdResult execute_cut(Cmd command, Dino *dino, Field *field){
    Dir dir = command.data.cut.dir;
    if (dir == DIR_UNKNOWN) {
        return (CmdResult){RES_ERROR, "Unknown direction."};
    }

    int nx, ny;
    new_coords(field, dino->x, dino->y, dir, &nx, &ny);
    
    if (field->tiles[ny][nx] != TREE_TILE) return (CmdResult){RES_WARNING, "No tree found in target cell."};
    field->tiles[ny][nx] = BLANK_TILE;
    
    return (CmdResult){RES_SUCCESS};
}

CmdResult execute_make(Cmd command, Dino *dino, Field *field){
    Dir dir = command.data.make.dir;
    if (dir == DIR_UNKNOWN) {
        return (CmdResult){RES_ERROR, "Unknown direction."};
    }

    int nx, ny;
    new_coords(field, dino->x, dino->y, dir, &nx, &ny);

    if (field->tiles[ny][nx] != BLANK_TILE) return (CmdResult){RES_WARNING, "Cannot place stone on non-empty cell."};
    field->tiles[ny][nx] = STONE_TILE;
    
    return (CmdResult){RES_SUCCESS};
}

CmdResult execute_push(Cmd command, Dino *dino, Field *field){
    Dir dir = command.data.push.dir;
    if (dir == DIR_UNKNOWN) {
        return (CmdResult){RES_ERROR, "Unknown direction."};
    }

    int ox, oy; // old pos of the stone
    new_coords(field, dino->x, dino->y, dir, &ox, &oy);
    
    int nx, ny; // new pos of the stone
    new_coords(field, ox, oy, dir, &nx, &ny);
    
    if (field->tiles[oy][ox] != STONE_TILE) return (CmdResult){RES_WARNING, "No stone to push in specified direction."};
    else {
        switch (field->tiles[ny][nx]){
            case MOUNTAIN_TILE: 
                return (CmdResult){RES_WARNING, "Stone movement blocked by mountain."};
            case TREE_TILE: 
                return (CmdResult){RES_WARNING, "Stone movement blocked by tree."};
            case STONE_TILE: 
                return (CmdResult){RES_WARNING, "Stone movement blocked by stone."};
            case PIT_TILE: 
                field->tiles[oy][ox] = BLANK_TILE;
                field->tiles[ny][nx] = BLANK_TILE;
                break;
            default:
                field->tiles[oy][ox] = BLANK_TILE;
                field->tiles[ny][nx] = STONE_TILE;
                break;  
        }
    }

    return (CmdResult){RES_SUCCESS};
}

CmdResult execute_load(Field *field, Field *canvas, Dino *dino, char *filepath){
    int width = 0, height = 1;

    if (access(filepath, F_OK) != 0){
        return (CmdResult){RES_FATAL_ERROR, "LOAD file not found."};
    }
    if (access(filepath, R_OK) != 0){
        return (CmdResult){RES_FATAL_ERROR, "Failed to read file."};
    }

    FILE *loaded = fopen(filepath, "r");
    if (loaded == NULL){
        return (CmdResult){RES_FATAL_ERROR, "Failed to open file."};
    }
    
    char line[256];
    if (fgets(line, sizeof(line), loaded) == NULL){
        fclose(loaded);
        return (CmdResult){RES_FATAL_ERROR, "Something went wrong: line is NULL."};
    }
    
    size_t len = strlen(line);
    width = (int)len;
    if (len > 0 && line[len-1] == '\n'){
        width--;
    }

    while (fgets(line, sizeof(line), loaded) != NULL){
        height++;
        len = strlen(line);
        int cur_width = (int)len;
        if (len > 0 && line[len-1] == '\n'){
            cur_width--;
        }
        if (width != cur_width){
            fclose(loaded);
            return (CmdResult){RES_FATAL_ERROR, "Invalid field in LOAD file."};
        }
    }
    rewind(loaded);

    Field new_field = {0, 0, NULL};
    Field new_canvas = {0, 0, NULL};

    if(!init_field(&new_field, width, height) || !init_field(&new_canvas, width, height)){
        free_field(&new_field);
        free_field(&new_canvas);
        fclose(loaded);
        return (CmdResult){RES_FATAL_ERROR, "Failed to initialize field."};
    }

    free_field(field);
    free_field(canvas);
    *field = new_field;
    *canvas = new_canvas;

    int dino_is_set = 0;
    int i = 0, c;
    while ((c = fgetc(loaded)) != EOF){
        if (c == '\n'){
            continue;
        }

        int x = i%width;
        int y = i/width;
        
        if (c == DINO_TILE){
            dino->x = x;
            dino->y = y;
            dino_is_set = 1;
            
            field->tiles[y][x] = BLANK_TILE;
            canvas->tiles[y][x] = BLANK_TILE;

        } else if ('a' <= c && c <= 'z'){
            field->tiles[y][x] = BLANK_TILE;
            canvas->tiles[y][x] = (char)c;
        
        } else if (c == BLANK_TILE || c == PIT_TILE || 
                c == MOUNTAIN_TILE || c == TREE_TILE || c == STONE_TILE){
        
            field->tiles[y][x] = (char)c;
            canvas->tiles[y][x] = BLANK_TILE;
        
        } else {
            fclose(loaded);
            return (CmdResult){RES_FATAL_ERROR, "Invalid symbol in LOAD file."};
        }

        i++;
    }

    fclose(loaded);
    
    if (!dino_is_set){
        return (CmdResult){RES_WARNING, "Dino is not set in LOAD file."};
    } else {
        return (CmdResult){RES_SUCCESS};
    }
}


CmdResult process_command(Cmd command, Field *field, Field *canvas, Dino *dino) {
    switch (command.type){
        case CMD_SIZE:  
            return execute_size(command, field, canvas);
        case CMD_START: 
            return execute_start(command, dino, field);
        case CMD_MOVE:  
            return execute_move(command, dino, field);
        case CMD_PAINT: 
            return execute_paint(command, dino, canvas);
        case CMD_DIG:   
            return execute_dig(command, dino, field);
        case CMD_MOUND: 
            return execute_mound(command, dino, field);
        case CMD_JUMP:  
            return execute_jump(command, dino, field);
        case CMD_GROW:  
            return execute_grow(command, dino, field);
        case CMD_CUT:   
            return execute_cut(command, dino, field);
        case CMD_MAKE:  
            return execute_make(command, dino, field);
        case CMD_PUSH:  
            return execute_push(command, dino, field);
        case CMD_LOAD:
            return execute_load(field, canvas, dino, command.data.load.filepath);
        case CMD_WRONG_FORMAT: 
            return (CmdResult){RES_FATAL_ERROR, "Invalid command syntax."};
        case CMD_UNKNOWN:
            return (CmdResult){RES_ERROR, "Unknown command."};
    }
}

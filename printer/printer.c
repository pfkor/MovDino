#include <stdio.h>
#include <stdlib.h>
#include "../struct.h"

void clear_screen (){
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

void print_field(Field *field, Field *canvas, Dino *dino){
    if (field == NULL || canvas == NULL){
        fprintf(stderr, "Something went wrong: field is NULL.");
        return;
    }

    if (dino == NULL){
        fprintf(stderr, "Something went wrong: Dino is NULL.");
        return;
    }

    if (field->tiles == NULL || canvas->tiles == NULL){
        fprintf(stderr, "Something went wrong: field is not initialized.");
        return;
    }
    
    for (int y = 0; y < field->height; y++){
    
        for (int x = 0; x < field->width; x++){
            char c = field->tiles[y][x];
    
            if (c == BLANK_TILE){
                c = canvas->tiles[y][x];
            }
    
            if (x == dino->x && y == dino->y){
                c = DINO_TILE;
            }
    
            printf("%c ", c);
        }
    
        printf("\n");
    }
}

void file_print_field(FILE *file, Field *field, Field *canvas, Dino *dino){
    if (field == NULL || canvas == NULL){
        fprintf(stderr, "Something went wrong: field is NULL.");
        return;
    }

    if (dino == NULL){
        fprintf(stderr, "Something went wrong: Dino is NULL.");
        return;
    }

    if (field->tiles == NULL || canvas->tiles == NULL){
        fprintf(stderr, "Something went wrong: field is not initialized.");
        return;
    }
    
    for (int y = 0; y < field->height; y++){
    
        for (int x = 0; x < field->width; x++){
            char c = field->tiles[y][x];
    
            if (c == BLANK_TILE){
                c = canvas->tiles[y][x];
            }
    
            if (x == dino->x && y == dino->y){
                c = DINO_TILE;
            }
    
            fputc(c, file);
        }
    
        if (y+1 != field->height) fputc('\n', file);
    }
}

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
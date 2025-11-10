#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "../struct.h"
#include "../proc.h"

int is_comment(char *line){
    if (line == NULL){
        fprintf(stderr, "Something went wrong: line is NULL.");
        return 0;
    }

    if (strlen(line) < 2) return 0;
    return (line[0] == '/' && line[1] == '/');
}


int str_to_cmd_type (char *);
int str_to_dir (char *);

Cmd parse_line(char *line){
    Cmd command;
    command.type = CMD_WRONG_FORMAT;

    char type[256];
    int pos = 0;

    if (sscanf(line, "%255s", type) != 1) return command;

    if (line[0] == ' ' || line[0] == '\t'){
        command.type = CMD_WRONG_FORMAT;
        return command;
    }
    
    switch (str_to_cmd_type(type)){
        case CMD_SIZE: {
            int w, h;
            if (sscanf(line, "%255s %d %d %n", type, &w, &h, &pos) == 3){
                command.type = CMD_SIZE;
                command.data.size.w = w;
                command.data.size.h = h;   
            }
            break;
        }

        case CMD_START: {
            int x, y;
            if (sscanf(line, "%255s %d %d %n", type, &x, &y, &pos) == 3){
                command.type = CMD_START;
                command.data.start.x = x;
                command.data.start.y = y;   
            }
            break;
        }

        case CMD_MOVE: {
            char dir[256];
            if (sscanf(line, "%255s %255s %n", type, dir, &pos) == 2){
                command.type = CMD_MOVE;
                command.data.move.dir = str_to_dir(dir);
            }
            break;
        }

        case CMD_PAINT: {
            char c;
            if (sscanf(line, "%255s %c %n", type, &c, &pos) == 2){
                command.type = CMD_PAINT;
                command.data.paint.c = c;
            }
            break;
        }

        case CMD_DIG: {
            char dir[256];
            if (sscanf(line, "%255s %255s %n", type, dir, &pos) == 2){
                command.type = CMD_DIG;
                command.data.dig.dir = str_to_dir(dir);
            }
            break;
        }

        case CMD_MOUND: {
            char dir[256];
            if (sscanf(line, "%255s %255s %n", type, dir, &pos) == 2){
                command.type = CMD_MOUND;
                command.data.mound.dir = str_to_dir(dir);
            }
            break;
        }

        case CMD_JUMP: {
            char dir[256];
            int shift;
            if (sscanf(line, "%255s %255s %d %n", type, dir, &shift, &pos) == 3){
                command.type = CMD_JUMP;
                command.data.jump.dir = str_to_dir(dir);
                command.data.jump.shift = shift;
            }
            break;
        }

        case CMD_GROW: {
            char dir[256];
            if (sscanf(line, "%255s %255s %n", type, dir, &pos) == 2){
                command.type = CMD_GROW;
                command.data.grow.dir = str_to_dir(dir);
            }
            break;
        }

        case CMD_CUT: {
            char dir[256];
            if (sscanf(line, "%255s %255s %n", type, dir, &pos) == 2){
                command.type = CMD_CUT;
                command.data.cut.dir = str_to_dir(dir);
            }
            break;
        }

        case CMD_MAKE: {
            char dir[256];
            if (sscanf(line, "%255s %255s %n", type, dir, &pos) == 2){
                command.type = CMD_MAKE;
                command.data.make.dir = str_to_dir(dir);
            }
            break;
        }

        case CMD_PUSH: {
            char dir[256];
            if (sscanf(line, "%255s %255s %n", type, dir, &pos) == 2){
                command.type = CMD_PUSH;
                command.data.push.dir = str_to_dir(dir);
            }
            break;
        }

        case CMD_IF: {
            int x, y, sub_pos;
            char c;
            char subcommand[256];
            if (sscanf(line, "IF CELL %d %d IS %c THEN %n", &x, &y, &c, &sub_pos) == 3) {
                
                command.type = CMD_IF;
                command.data.ifthen.x = x;
                command.data.ifthen.y = y;
                command.data.ifthen.c = c;

                strncpy(command.data.ifthen.subcommand, line+sub_pos, sizeof(command.data.ifthen.subcommand)-1);
                return command;
            }
            break;        
        }

        case CMD_EXEC: {
            char filepath[256];
            if (sscanf(line, "%255s %255s %n", type, filepath, &pos) == 2){
                command.type = CMD_EXEC;
                strncpy(command.data.exec.filepath, filepath, sizeof(command.data.exec.filepath) - 1);
                command.data.exec.filepath[sizeof(command.data.exec.filepath) - 1] = '\0';
            }
            break;
        }

        case CMD_LOAD: {
            char filepath[256];
            if (sscanf(line, "%255s %255s %n", type, filepath, &pos) == 2){
                command.type = CMD_LOAD;
                strncpy(command.data.load.filepath, filepath, sizeof(command.data.load.filepath) - 1);
                command.data.load.filepath[sizeof(command.data.load.filepath) - 1] = '\0';
            }
            break;
        }

        case CMD_UNDO: {
            pos = (int)strlen("UNDO");
            command.type = CMD_UNDO;
            break;
        }

        default: {
            command.type = CMD_UNKNOWN;
            return command;
        }
    }

    if (command.type != CMD_WRONG_FORMAT){
        char *ptr = line + pos; 
        while (isspace((unsigned char) *ptr)) ptr++;
        if (*ptr != '\0' && *ptr != '\n') {
            command.type = CMD_WRONG_FORMAT;
        }
    }

    return command;
}

int str_to_cmd_type (char *word){

    if (strcmp(word, "SIZE") == 0) return CMD_SIZE;
    if (strcmp(word, "START") == 0) return CMD_START;
    if (strcmp(word, "MOVE") == 0) return CMD_MOVE;
    if (strcmp(word, "PAINT") == 0) return CMD_PAINT;
    if (strcmp(word, "DIG") == 0) return CMD_DIG;
    if (strcmp(word, "MOUND") == 0) return CMD_MOUND;
    if (strcmp(word, "JUMP") == 0) return CMD_JUMP;
    if (strcmp(word, "GROW") == 0) return CMD_GROW;
    if (strcmp(word, "CUT") == 0) return CMD_CUT;
    if (strcmp(word, "MAKE") == 0) return CMD_MAKE;
    if (strcmp(word, "PUSH") == 0) return CMD_PUSH;
    if (strcmp(word, "EXEC") == 0) return CMD_EXEC;
    if (strcmp(word, "LOAD") == 0) return CMD_LOAD;
    if (strcmp(word, "IF") == 0) return CMD_IF;
    if (strcmp(word, "UNDO") == 0) return CMD_UNDO; 
    
    return CMD_UNKNOWN;
}

int str_to_dir (char *word){
    
    if (strcmp(word, "UP") == 0) return DIR_UP;
    if (strcmp(word, "RIGHT") == 0) return DIR_RIGHT;
    if (strcmp(word, "DOWN") == 0) return DIR_DOWN;
    if (strcmp(word, "LEFT") == 0) return DIR_LEFT;
    
    return DIR_UNKNOWN;
}

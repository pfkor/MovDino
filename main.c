#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
    #include <windows.h>
    #include <io.h>
    #define access _access
    #define F_OK 0
    #define W_OK 2
    #define R_OK 4
#else
    #include <unistd.h>
#endif

#include "struct.h"
#include "proc.h"
#include "parser/parser.h"
#include "printer/printer.h"

int interval = 1;
int no_display = 0;
int no_save = 0;

void error_execute(CmdResult result, char *line, int lines_count, FILE *input_file, FILE *current_in, Field *field, Field *canvas){
    switch (result.code){
        case RES_FATAL_ERROR : 
            fprintf(stderr, "%d: FATAL_ERROR: %s\n\n", lines_count, result.message); 
            free_field(field);
            free_field(canvas);
            fclose(input_file);
            if (current_in != input_file) fclose(current_in);
            exit(0);

        case RES_ERROR : 
            fprintf(stderr, "%d: ERROR: %s\n\n", lines_count, result.message); 
            break;

        case RES_WARNING : 
            fprintf(stderr, "%d: WARNING: %s\n\n", lines_count, result.message); \
            break;
        
        case RES_SUCCESS : 
            if (!no_display){
                fprintf(stdout, "%d: %s\n", lines_count, line); 
            }
            break;
    }
}

int main (int argn, char *argv[]){
    if (argn < 3){
        fprintf(stderr, "Usage: input.txt output.txt\n");
        return 0;
    }

    if (strcmp(argv[1], argv[2]) == 0){
        fprintf(stderr, "Input and output files cannot be the same.\n");
        return 0;
    }

    for (int i = 3; i < argn; i++){
        if (strcmp(argv[i], "interval") == 0){
            if (++i >= argn){
                fprintf(stderr, "Missed interval value.\n");
                return 0;
            } else{
                sscanf(argv[i], "%d", &interval);    
                continue;
            }
        }
        if (strcmp(argv[i], "no-display") == 0){
            no_display = 1;
            continue;
        }
        if (strcmp(argv[i], "no-save") == 0){
            no_save = 1;
            continue;
        }
    }

    if (access(argv[1], F_OK) != 0){
        fprintf(stderr, "Input file not found.\n");
        return 0;
    }
    if (access(argv[1], R_OK) != 0){
        fprintf(stderr, "Input file cannot be read.\n");
        return 0;
    }
    
    FILE *input_file = fopen(argv[1], "r");
    if (input_file == NULL){
        fprintf(stderr, "Failed to open input file.\n");
        return 0;
    }

    Field field = {0, 0, NULL}; 
    Field canvas = {0, 0, NULL};
    Dino dino = {-1, -1};

    int field_is_set = 0;
    int dino_is_set = 0;

    char line[1024];
    int lines_count = 0;
    int lines_in_exec = 0;
    int in_exec = 0;

    FILE *current_in = input_file;
    char *read = fgets(line, sizeof(line), current_in);

    Field last_field = {0, 0, NULL};
    Field last_canvas = {0, 0, NULL};
    Dino last_dino = {-1, -1};

    while (read != NULL){
        if (in_exec){
            lines_in_exec++;
        } else {
            lines_count++;
        }

        if (is_comment(line)) continue;

        clear_screen();  
        Cmd command = parse_line(line);
        CmdResult result = {RES_SUCCESS, ""};

        if (command.type == CMD_UNDO){
            if (!field_is_set || !dino_is_set){
                fprintf(stderr, "FATAL_ERROR: UNDO is unavailable.\n");
                return 0;
            }
            
            Field temp_field = {0, 0, NULL};
            Field temp_canvas = {0, 0, NULL};
            int temp_x = dino.x;
            int temp_y = dino.y;

            copy_field(&temp_field, &field);
            copy_field(&temp_canvas, &canvas);
        
            copy_field(&field, &last_field);
            copy_field(&canvas, &last_canvas);
            dino.x = last_dino.x;
            dino.y = last_dino.y;

            copy_field(&last_field, &temp_field);
            copy_field(&last_canvas, &temp_canvas);
            last_dino.x = temp_x;
            last_dino.y = temp_y;

        }  else if (command.type == CMD_EXEC){
            
            if (current_in != input_file){
                fprintf(stderr, "%d: FATAL_ERROR: EXEC duplication.\n", in_exec ? lines_in_exec : lines_count);
                free_field(&field);
                free_field(&canvas);
                fclose(input_file);
                if (current_in != input_file) fclose(current_in);
                return 0;
            }

            char *filepath = command.data.exec.filepath;
            if (access(filepath, F_OK) != 0){
                fprintf(stderr, "%d: FATAL_ERROR: EXEC file not found.\n", in_exec ? lines_in_exec : lines_count);
                free_field(&field);
                free_field(&canvas);
                fclose(input_file);
                if (current_in != input_file) fclose(current_in);
                return 0;
            }
            if (access(filepath, R_OK) != 0){
                fprintf(stderr, "%d: FATAL_ERROR: EXEC file cannot be read.\n", in_exec ? lines_in_exec : lines_count);
                free_field(&field);
                free_field(&canvas);
                fclose(input_file);
                if (current_in != input_file) fclose(current_in);
                return 0;
            }
            FILE *executed = fopen(filepath, "r");
            if (executed == NULL){
                fprintf(stderr, "%d: FATAL_ERROR: Failed to open EXEC file.\n", in_exec ? lines_in_exec : lines_count);
                free_field(&field);
                free_field(&canvas);
                fclose(input_file);
                if (current_in != input_file) fclose(current_in);
                return 0;
            }

            current_in = executed;
            lines_in_exec = 0;
            in_exec = 1;

        } else {

            if (!field_is_set && command.type != CMD_SIZE && command.type != CMD_LOAD && command.type != CMD_WRONG_FORMAT){
                fprintf(stderr, "%d: FATAL_ERROR: First non-comment line must be SIZE or LOAD.\n", in_exec ? lines_in_exec : lines_count);
                free_field(&field);
                free_field(&canvas);
                fclose(input_file);
                if (current_in != input_file) fclose(current_in);
                return 0;   
            }

            if (field_is_set && (command.type == CMD_SIZE || command.type == CMD_LOAD)){
                fprintf(stderr, "%d: FATAL_ERROR: Duplicate command %s. Field already initialized.\n", in_exec ? lines_in_exec : lines_count, (command.type == CMD_SIZE) ? "SIZE" : "LOAD");
                free_field(&field);
                free_field(&canvas);
                fclose(input_file);
                if (current_in != input_file) fclose(current_in);
                return 0;   
            }
            
            if (!dino_is_set && command.type != CMD_START && command.type != CMD_SIZE && command.type != CMD_LOAD && command.type != CMD_IF){
                fprintf(stderr, "%d: FATAL_ERROR: Missing START command before this action.\n", in_exec ? lines_in_exec : lines_count);
                free_field(&field);
                free_field(&canvas);
                fclose(input_file);
                if (current_in != input_file) fclose(current_in);
                return 0;   
            }
            
            if (dino_is_set && command.type == CMD_START){
                fprintf(stderr, "%d: FATAL_ERROR: Duplicate START command detected.\n", in_exec ? lines_in_exec : lines_count);
                free_field(&field);
                free_field(&canvas);
                fclose(input_file);
                if (current_in != input_file) fclose(current_in);
                return 0;   
            }
            
            if (command.type == CMD_IF){
                int x = command.data.ifthen.x - 1;
                int y = command.data.ifthen.y - 1;

                if (x < 0 || x >= field.width || y < 0 || y >= field.height){
                    fprintf(stderr, "%d: FATAL_ERROR: Coordinates out of bounds.\n", in_exec ? lines_in_exec : lines_count);
                    free_field(&field);
                    free_field(&canvas);
                    fclose(input_file);
                    if (current_in != input_file) fclose(current_in);
                    return 0;
                }
                char source = field.tiles[y][x] == '_' ? canvas.tiles[y][x] : field.tiles[y][x];
            
                if (source == command.data.ifthen.c){
                    command = parse_line(command.data.ifthen.subcommand);
                } else {
                    continue;
                }
            }

            if (command.type != CMD_UNDO && command.type != CMD_EXEC){
                copy_field(&last_field, &field);
                copy_field(&last_canvas, &canvas);
                last_dino.x = dino.x;
                last_dino.y = dino.y;
            }

            result = process_command(command, &field, &canvas, &dino);

            if (command.type == CMD_SIZE || command.type == CMD_LOAD) field_is_set = 1;
            if (command.type == CMD_START || (command.type == CMD_LOAD && result.code == RES_SUCCESS)) dino_is_set = 1;    
        }

        error_execute(result, line, in_exec ? lines_in_exec : lines_count, input_file,  current_in, &field, &canvas);
        if (!no_display){
            print_field(&field, &canvas, &dino);
        }

        read = fgets(line, sizeof(line), current_in);
        if (read == NULL && current_in != input_file){
            fclose(current_in);
            current_in = input_file;
            in_exec = 0;
            read = fgets(line, sizeof(line), current_in);
        }

        if (command.type != CMD_EXEC){
            #ifdef _WIN32
                Sleep(interval*1000);
            #else
                sleep(interval);
            #endif
        }
    
    }
    
    if (!field_is_set){
        fprintf(stderr, "Empty input file.\n");
        return 0;
    }

    fclose(input_file);

    if (!no_save){

        if (access(argv[2], F_OK) == 0){
            if (access(argv[2], W_OK) != 0){
                fprintf(stderr, "Output file cannot be read.\n");
                free_field(&field);
                free_field(&canvas);
                return 0;
            }
        }

        FILE *output_file = fopen(argv[2], "w");
        
        if (output_file == NULL){
            fprintf(stderr, "Failed to create output file.\n");
            free_field(&field);
            free_field(&canvas);
            return 0;
        }

        file_print_field(output_file, &field, &canvas, &dino);
        fclose(output_file);
    }

    if (field_is_set){
        free_field(&field);
        free_field(&canvas);
    }

    return 0;
}
#ifndef PROC_H
#define PROC_H

#include "struct.h"

CmdResult process_command(Cmd, Field *, Field *, Dino *);
int init_field(Field *, int, int);
int copy_field(Field *, Field *);
int free_field(Field *);

CmdResult execute_size(Cmd command, Field *field, Field *canvas);
CmdResult execute_start(Cmd command, Dino *dino, Field *field);
CmdResult execute_move(Cmd command, Dino *dino, Field *field);
CmdResult execute_paint(Cmd command, Dino *dino, Field *canvas);
CmdResult execute_dig(Cmd command, Dino *dino, Field *field);
CmdResult execute_mound(Cmd command, Dino *dino, Field *field);
CmdResult execute_jump(Cmd command, Dino *dino, Field *field);
CmdResult execute_grow(Cmd command, Dino *dino, Field *field);
CmdResult execute_cut(Cmd command, Dino *dino, Field *field);
CmdResult execute_make(Cmd command, Dino *dino, Field *field);
CmdResult execute_push(Cmd command, Dino *dino, Field *field);

#endif
#ifndef PRINTER_H
#define PRINTER_H

void clear_screen();
void print_field(Field *, Field *, Dino *);  
void file_print_field(FILE *, Field *, Field *, Dino *);

#endif
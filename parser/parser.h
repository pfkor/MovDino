#ifndef PARSER_H
#define PARSER_H

int is_comment(char *);
Cmd parse_line(char *);
CmdResult parse_loaded_field(Field *, Field *, Dino *, char *);

#endif
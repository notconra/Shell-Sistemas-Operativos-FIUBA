#ifndef RUNCMD_H
#define RUNCMD_H

#include "defs.h"
#include "parsing.h"
#include "exec.h"
#include "printstatus.h"
#include "freecmd.h"
#include "builtin.h"
#include <sys/types.h>

extern pid_t shell_pgid;
int run_cmd(char *cmd);

#endif  // RUNCMD_H

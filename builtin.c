#include "builtin.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#define BUILTIN_ERROR 0
#define BUILTIN_SUCCESS 1
#define EXIT_BUILTIN "exit"
#define CD_BUILTIN "cd"
#define PWD_BUILTIN "pwd"

// returns true if the 'exit' call
// should be performed
//
// (It must not be called from here)
static int
matches(char *string, char *comparing)
{
	for (int i = 0; comparing[i] != '\0'; i++) {
		if (string[i] != comparing[i]) {
			return 1;
		}
	}
	return 0;
}

// PRE: cmd no es NULL y contiene el comando ingresado por el usuario
// POST: Retorna BUILTIN_SUCCESS si cmd es "exit", si no retorna BUILTIN_ERROR
int
exit_shell(char *cmd)
{
	if (matches(cmd, EXIT_BUILTIN) == 0) {
		return BUILTIN_SUCCESS;
	}
	return BUILTIN_ERROR;
}

// PRE: La variable de entorno HOME existe y es accesible
// POST: El directorio actual se cambia a HOME y el prompt se actualiza
static int
no_path_cd()
{
	char *home_directory = getenv("HOME");
	if (!home_directory)
		return BUILTIN_ERROR;
	if (chdir(home_directory) != 0) {
		fprintf(stderr,
		        "cannot cd to %s : %s\n",
		        home_directory,
		        strerror(errno));
		return BUILTIN_ERROR;
	}
	extern char prompt[BUFLEN];
	snprintf(prompt, BUFLEN, "%s$ ", home_directory);
	return BUILTIN_SUCCESS;
}

// PRE: cmd contiene un string que empieza con "cd" seguido de un path valido
// POST: El directorio actual se cambia al indicado y el prompt se actualiza
static int
cd_path(char *cmd)
{
	char *dir = cmd + strlen(CD_BUILTIN) + 1;
	if (chdir(dir) != 0) {
		fprintf(stderr, "cannot cd to %s : %s\n", dir, strerror(errno));
		return BUILTIN_ERROR;
	}

	char cwd[BUFLEN] = { 0 };
	if (!getcwd(cwd, sizeof(cwd))) {
		perror("Failed getcwd");
		return BUILTIN_ERROR;
	}
	extern char prompt[BUFLEN];
	snprintf(prompt, BUFLEN, "%s$ ", cwd);
	return BUILTIN_SUCCESS;
}

// returns true if "chdir" was performed
//  this means that if 'cmd' contains:
// 	1. $ cd directory (change to 'directory')
// 	2. $ cd (change to $HOME)
//  it has to be executed and then return true
//
//  Remember to update the 'prompt' with the
//  	new directory.
//
// Examples:
//  1. cmd = ['c','d', ' ', '/', 'b', 'i', 'n', '\0']
//  2. cmd = ['c','d', '\0']
int
cd(char *cmd)
{
	if (!cmd || strncmp(cmd, CD_BUILTIN, strlen(CD_BUILTIN)) != 0)
		return 0;
	char *arg = cmd + strlen(CD_BUILTIN);
	while (*arg == ' ')
		arg++;
	if (*arg == '\0') {
		return (no_path_cd() == BUILTIN_SUCCESS);
	}
	char *space = strchr(arg, ' ');
	if (space != NULL) {
		fprintf(stderr, "exec failed : No such file or directory\n");
		return 0;
	}
	return (cd_path(cmd) == BUILTIN_SUCCESS);
}

// returns true if 'pwd' was invoked
// in the command line
//
// (It has to be executed here and then
// 	return true)
int
pwd(char *cmd)
{
	if (matches(cmd, PWD_BUILTIN) != 0) {
		return BUILTIN_ERROR;
	}
	char dir[BUFLEN];
	char *res = getcwd(dir, BUFLEN);
	if (res) {
		printf("%s\n", dir);
		return BUILTIN_SUCCESS;
	}
	return BUILTIN_ERROR;
}

// returns true if `history` was invoked
// in the command line
//
// (It has to be executed here and then
// 	return true)
int
history(char *cmd)
{
	// Your code here
	(void) cmd;
	return 0;
}

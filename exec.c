#include "exec.h"

// sets "key" with the key part of "arg"
// and null-terminates it
//
// Example:
//  - KEY=value
//  arg = ['K', 'E', 'Y', '=', 'v', 'a', 'l', 'u', 'e', '\0']
//  key = "KEY"
//
static void
get_environ_key(char *arg, char *key)
{
	int i;
	for (i = 0; arg[i] != '='; i++)
		key[i] = arg[i];

	key[i] = END_STRING;
}

// sets "value" with the value part of "arg"
// and null-terminates it
// "idx" should be the index in "arg" where "=" char
// resides
//
// Example:
//  - KEY=value
//  arg = ['K', 'E', 'Y', '=', 'v', 'a', 'l', 'u', 'e', '\0']
//  value = "value"
//
static void
get_environ_value(char *arg, char *value, int idx)
{
	size_t i, j;
	for (i = (idx + 1), j = 0; i < strlen(arg); i++, j++)
		value[j] = arg[i];

	value[j] = END_STRING;
}

// sets the environment variables received
// in the command line
//
// Hints:
// - use 'block_contains()' to
// 	get the index where the '=' is
// - 'get_environ_*()' can be useful here

static void
set_environ_vars(char **eargv, int eargc)
{
	for (int i = 0; i < eargc; i++) {
		int index = block_contains(eargv[i], '=');

		if (index != -1) {
			char key[index + 1];
			char value[strlen(eargv[i]) - index];

			get_environ_key(eargv[i], key);
			get_environ_value(eargv[i], value, index);

			if (setenv(key, value, 1) == -1) {
#ifndef SHELL_NO_INTERACTIVE
				printf_debug(
				        "set_environ_vars: error al setear %s",
				        key);
#endif
			}
		}
	}
}


// opens the file in which the stdin/stdout/stderr
// flow will be redirected, and returns
// the file descriptor
//
// Find out what permissions it needs.
// Does it have to be closed after the execve(2) call?
//
// Hints:
// - if O_CREAT is used, add S_IWUSR and S_IRUSR
// 	to make it a readable normal file
static int
open_redir_fd(char *file, int flags)
{
	if (flags & O_CREAT) {
		return open(file, flags, S_IRUSR | S_IWUSR);
	} else {
		return open(file, flags);
	}
}

// Auxiliary function to keep exec_cmd clear and modular.
// Handles execution of a single command (EXEC or REDIR type),
// including error reporting and proper exit if execvp fails.
static void
auxiliary_exec(struct execcmd *e)
{
	execvp(e->argv[0], e->argv);
#ifndef SHELL_NO_INTERACTIVE
	perror("execvp failed");
#endif
	_exit(1);
}


// Auxiliary function to handle fork errors
static void
handle_fork_error(pid_t pid)
{
	if (pid == -1) {
#ifndef SHELL_NO_INTERACTIVE
		perror("fork failed");
#endif
		_exit(1);
	}
}

// Auxiliary function for pipe child process setup
// Configures redirection and executes command in pipe child process
static void
pipe_child_exec(int pipefd[2], int use_fd, int target_fd, struct cmd *cmd)
{
	close(pipefd[1 - use_fd]);
	dup2(pipefd[use_fd], target_fd);
	close(pipefd[use_fd]);
	exec_cmd(cmd);
}

// Auxiliary function to apply file redirection
// Opens the specified file and redirects it to the target file descriptor
static void
apply_redirection(char *filename, int flags, int redir_fd)
{
	int fd = open_redir_fd(filename, flags);
	if (fd < 0) {
#ifndef SHELL_NO_INTERACTIVE
		perror("open failed");
#endif
		_exit(1);
	}
	dup2(fd, redir_fd);
	close(fd);
}

// executes a command - does not return
//
// Hint:
// - check how the 'cmd' structs are defined
// 	in types.h
// - casting could be a good option
void
exec_cmd(struct cmd *cmd)
{
	// To be used in the different cases
	struct execcmd *e;
	struct backcmd *b;
	struct execcmd *r;
	struct pipecmd *p;

	switch (cmd->type) {
	case EXEC:

		// spawns a command
		//
		// Your code here
		e = (struct execcmd *) cmd;
		if (e->eargc > 0) {
			set_environ_vars(e->eargv, e->eargc);
		}
		auxiliary_exec(e);
		break;

	case BACK: {
		// runs a command in background
		//
		// Your code here
		b = (struct backcmd *) cmd;
		pid_t pid = fork();
		if (pid == 0) {
			exec_cmd(b->c);
		} else if (pid < 0) {
#ifndef SHELL_NO_INTERACTIVE
			printf("Error in BACK case");
#endif
			_exit(-1);
		}
		break;
	}

	case REDIR:
		r = (struct execcmd *) cmd;
		if (strlen(r->in_file) > 0) {
			apply_redirection(r->in_file, O_RDONLY, STDIN_FILENO);
		}
		if (strlen(r->out_file) > 0) {
			apply_redirection(r->out_file,
			                  O_WRONLY | O_CREAT | O_TRUNC,
			                  STDOUT_FILENO);
		}
		if (strlen(r->err_file) > 0) {
			if (strcmp(r->err_file, "&1") == 0) {
				dup2(STDOUT_FILENO, STDERR_FILENO);
			} else {
				apply_redirection(r->err_file,
				                  O_WRONLY | O_CREAT | O_TRUNC,
				                  STDERR_FILENO);
			}
		}
		auxiliary_exec(r);
		break;

	case PIPE:
		p = (struct pipecmd *) cmd;

		int pipefd[2];

		if (pipe(pipefd) == -1) {
#ifndef SHELL_NO_INTERACTIVE
			perror("pipe failed");
#endif
			_exit(1);
		}

		pid_t left_pid = fork();
		handle_fork_error(left_pid);

		if (left_pid == 0) {
			pipe_child_exec(pipefd, 1, STDOUT_FILENO, p->leftcmd);
		}

		pid_t right_pid = fork();
		handle_fork_error(right_pid);

		if (right_pid == 0) {
			pipe_child_exec(pipefd, 0, STDIN_FILENO, p->rightcmd);
		}

		close(pipefd[0]);
		close(pipefd[1]);
		waitpid(left_pid, NULL, 0);
		waitpid(right_pid, NULL, 0);
		free_command(parsed_pipe);
		_exit(0);
		break;
	}
}

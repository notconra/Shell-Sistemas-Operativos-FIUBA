#include "defs.h"
#include "types.h"
#include "readline.h"
#include "runcmd.h"
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

pid_t shell_pgid;
static void sigchld_handler(int sig);


// reaps all terminated child processes to prevent zombies.
// prints the PID of each terminated process.
static void
sigchld_handler(int sig)
{
	(void) sig;
	int saved_errno = errno;
	pid_t pid;
	int wstatus;


	while ((pid = waitpid(0, &wstatus, WNOHANG)) > 0) {
#ifndef SHELL_NO_INTERACTIVE
		if (isatty(STDOUT_FILENO)) {
			const char *prefix = "==> terminado: PID=";
			ssize_t written = write(STDOUT_FILENO, prefix, 19);
			(void) written;

			char pbuf[32];
			int plen = snprintf(pbuf, sizeof(pbuf), "%d\n", pid);
			ssize_t written_w = write(STDOUT_FILENO, pbuf, plen);
			(void) written_w;
		}
#endif
	}

	errno = saved_errno;
}


char prompt[PRMTLEN] = { 0 };

// runs a shell command
static void
run_shell()
{
	char *cmd;

	while ((cmd = read_line(prompt)) != NULL)
		if (run_cmd(cmd) == EXIT_SHELL)
			return;
}

// initializes the shell
// with the "HOME" directory
static void
init_shell()
{
	char buf[BUFLEN] = { 0 };
	char *home = getenv("HOME");

	if (chdir(home) < 0) {
		snprintf(buf, sizeof buf, "cannot cd to %s ", home);
		perror(buf);
	} else {
		snprintf(prompt, sizeof prompt, "(%s)", home);
	}

	shell_pgid = getpgrp();
	struct sigaction sa;
	sa.sa_handler = sigchld_handler;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;

	if (sigaction(SIGCHLD, &sa, NULL) == -1) {
#ifndef SHELL_NO_INTERACTIVE
		printf_debug("sigaction(SIGCHLD)");
#endif
	}
}

int
main(void)
{
	init_shell();

	run_shell();

	return 0;
}

// SPDX-License-Identifier: BSD-3-Clause

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/syscall.h>

#include <string.h>
#include <stdlib.h>

#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

#include "cmd.h"
#include "utils.h"

#define READ		0
#define WRITE		1

/**
 * Internal change-directory command.
 */
static bool shell_cd(word_t *dir)
{
	/* TODO: Execute cd. */
	// check the cd ~ or space case
	char * newPath = NULL;
	char * currentPath = getenv("PWD");

	if (dir == NULL || dir->string == NULL || dir->string[0] == '\0' || strcmp(dir->string, "~") == 0) {
		newPath = getenv("HOME");
		if (newPath == NULL)
			return false;

		int res = syscall(80, newPath); //chdir
		if (res < 0) {
			errno = -res;

			char * s = "no such file or directory";
			syscall(1, 1, s, strlen(s));
			syscall(1, 1, "\n", 1);

			return false;
		}

		setenv("OLDPWD", currentPath, 1);
		setenv("PWD", newPath, 1);

	} else if (strcmp(dir->string, "-") == 0) {
		newPath = getenv("OLDPWD");

		int res = syscall(80, newPath);
		if (res < 0) {
			errno = -res;

			char * s = "no such file or directory";
			syscall(1, 1, s, strlen(s));
			syscall(1, 1, "\n", 1);

			return false;
		} else {
			syscall(1, 1, newPath, strlen(newPath));
			syscall(1, 1, "\n", 1);
		}

		setenv("OLDPWD", currentPath, 1);
		setenv("PWD", newPath, 1);

	} else {
		newPath = dir->string;
		int res = syscall(80, dir->string);
		if (res < 0) {
			errno = -res;

			char * s = "no such file or directory";
			syscall(1, 1, s, strlen(s));
			syscall(1, 1, "\n", 1);

			return false;
		}

		setenv("OLDPWD", currentPath, 1);
		setenv("PWD", newPath, 1);
	}

	return true;
}

/**
 * Internal exit/quit command.
 */
static int shell_exit(void)
{
	/* TODO: Execute exit/quit. */
	exit(0);
	return 0; /* TODO: Replace with actual exit code. */
}

/**
 * Parse a simple command (internal, environment variable assignment,
 * external command).
 */
static int parse_simple(simple_command_t *s, int level, command_t *father)
{
	/* TODO: Sanity checks. */

	/* TODO: If builtin command, execute the command. */

	/* TODO: If variable assignment, execute the assignment and return
	 * the exit status.
	 */

	/* TODO: If external command:
	 *   1. Fork new process
	 *     2c. Perform redirections in child
	 *     3c. Load executable in child
	 *   2. Wait for child
	 *   3. Return exit status
	 */

	return 0; /* TODO: Replace with actual exit status. */
}

/**
 * Process two commands in parallel, by creating two children.
 */
static bool run_in_parallel(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Execute cmd1 and cmd2 simultaneously. */

	return true; /* TODO: Replace with actual exit status. */
}

/**
 * Run commands by creating an anonymous pipe (cmd1 | cmd2).
 */
static bool run_on_pipe(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Redirect the output of cmd1 to the input of cmd2. */

	return true; /* TODO: Replace with actual exit status. */
}

/**
 * Parse and execute a command.
 */
int parse_command(command_t *c, int level, command_t *father)
{
	/* TODO: sanity checks */

	if (c->op == OP_NONE) {
		/* TODO: Execute a simple command. */

		return 0; /* TODO: Replace with actual exit code of command. */
	}

	switch (c->op) {
	case OP_SEQUENTIAL:
		/* TODO: Execute the commands one after the other. */
		break;

	case OP_PARALLEL:
		/* TODO: Execute the commands simultaneously. */
		break;

	case OP_CONDITIONAL_NZERO:
		/* TODO: Execute the second command only if the first one
		 * returns non zero.
		 */
		break;

	case OP_CONDITIONAL_ZERO:
		/* TODO: Execute the second command only if the first one
		 * returns zero.
		 */
		break;

	case OP_PIPE:
		/* TODO: Redirect the output of the first command to the
		 * input of the second.
		 */
		break;

	default:
		return SHELL_EXIT;
	}

	return 0; /* TODO: Replace with actual exit code of command. */
}

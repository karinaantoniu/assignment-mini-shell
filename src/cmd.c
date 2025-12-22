// SPDX-License-Identifier: BSD-3-Clause

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/syscall.h>

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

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

	if (dir == NULL || dir->string == NULL || strcmp(dir->string, "~") == 0) {
		newPath = getenv("HOME");

		if (newPath == NULL)
			return false;

		int res = syscall(80, newPath); //chdir
		if (res < 0) {
			errno = -res;

			char * s = "no such file or directory\n";
			syscall(1, 2, s, strlen(s));

			return false;
		}

		setenv("OLDPWD", currentPath, 1);
		setenv("PWD", newPath, 1);

	} else if (strcmp(dir->string, "-") == 0) {
		newPath = getenv("OLDPWD");

		int res = syscall(80, newPath);
		if (res < 0) {
			errno = -res;

			char * s = "no such file or directory\n";
			syscall(1, 2, s, strlen(s));

			return false;
		} else {
			syscall(1, 1, newPath, strlen(newPath));
			syscall(1, 1, "\n", 1);
		}

		setenv("OLDPWD", currentPath, 1);
		setenv("PWD", newPath, 1);

	} else {
		newPath = (char *)dir->string;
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
	if (s == NULL) {
		char * msg = "Invalid arguments";
		fprintf(STDERR_FILENO, "%s", msg);
		return 22; //EINVAL the error for Invalid argument;
	}

	/* TODO: If builtin command, execute the command. */
	if (strcmp(s->verb->string, "cd") == 0) {
		shell_cd(s->params);

	} else if (strcmp(s->verb->string, "pwd") == 0) {
		char * path = NULL;
		path = getenv("PWD");
		syscall(1, 1, path, strlen(path));

	} else if (strcmp(s->verb->string, "exit") == 0 || strcmp(s->verb->string, "quit") == 0) {
		shell_exit();

	} else if(strchr(s->verb->string, '=')){
		/* TODO: If variable assignment, execute the assignment and return
		* the exit status.
		*/
		char *aux = strdup(s->verb->string);
		char *key = strtok(aux, "=");
		char *value = strtok(NULL, "=");
		if (key && value)
			setenv(key, value, 1); // setez variabila de mediu
		free(aux);

	} else {
		/* TODO: If external command:
		*   1. Fork new process
		*     2c. Perform redirections in child
		*     3c. Load executable in child
		*   2. Wait for child
		*   3. Return exit status
		*/

		pid_t pid = fork();
		if (pid == 0) {
			// sunt in copil
			if (s->in != NULL) {
				int fd = open(s->in->string, O_RDONLY);
				dup2(fd, STDIN_FILENO);
				close(fd);
			}

			if (s->out != NULL) {
				int flags = O_WRONLY | O_CREAT;
				if (s->io_flags & IO_OUT_APPEND)
					flags |= O_APPEND;
				else
					flags |= O_TRUNC;

				int fd = open(s->out->string, flags, 0644);
				dup2(fd, STDOUT_FILENO);
				close(fd);
			}

			if (s->err != NULL) {
				int flags = O_WRONLY | O_CREAT;
				if (s->io_flags & IO_ERR_APPEND)
					flags |= O_APPEND;
				else
					flags |= O_TRUNC;
				int fd = open(s->err->string, flags, 0644);
				dup2(fd, STDERR_FILENO);
				close(fd);
			}

			int cnt = 0;
			word_t *param = s->params;
			while (param != NULL) {
				cnt++;
				param = param->next_word;
			}

			char **argv = malloc((cnt + 2) * sizeof(char *));
			argv[0] = (char *)s->verb->string;
			param = s->params;
			int i = 1;
			while (param != NULL) {
				argv[i] = (char *)param->string;
				param = param->next_word;
				i++;
			}
			argv[i] = NULL;
			execvp(s->verb->string, argv);
			fprintf(stderr, "Execution failed for '%s'\n", s->verb->string);
			exit(127);

		} else {
			int status;
			int res;
			res = waitpid(pid, &status, 0);
			if (res == -1) {
				errno = -res;
				if (WIFEXITED(status)) {
					return WEXITSTATUS(status);
				}
			}
		}

	}
	return 0; /* TODO: Replace with actual exit status. */
}

/**
 * Process two commands in parallel, by creating two children.
 */
static bool run_in_parallel(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Execute cmd1 and cmd2 simultaneously. */
	pid_t pid = fork();
	if (pid == 0) {
		// sunt in copil
		int code = parse_command(cmd1, level, father);
		exit(code);
	} else {
		pid_t pid2 = fork();
		if (pid2 == 0) {
			int code = parse_command(cmd2, level, father);
			exit(code);
		}
		int status;
		waitpid(pid2, &status, 0);
		waitpid(pid, &status, 0);
	}

	return true; /* TODO: Replace with actual exit status. */
}

/**
 * Run commands by creating an anonymous pipe (cmd1 | cmd2).
 */
static bool run_on_pipe(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Redirect the output of cmd1 to the input of cmd2. */
	int fd[2];
	pipe(fd);

	// fd[0] - read end
	// fd[1] - write end

	pid_t pid1 = fork();
	if (pid1 == 0) {
		// sunt in copil
		close(fd[0]);
		dup2(fd[1], STDOUT_FILENO);
		close(fd[1]);
		int code = parse_command(cmd1, level, father);
		exit(code);
	} else {
		pid_t pid2 = fork();
		if (pid2 == 0) {
			close(fd[1]);
			dup2(fd[0], STDIN_FILENO);
			close(fd[0]);
			int code = parse_command(cmd2, level, father);
			exit(code);
		}

		close(fd[0]);
		close(fd[1]);
		int status;
		waitpid(pid1, &status, 0);
		waitpid(pid2, &status, 0);
	}

	return true; /* TODO: Replace with actual exit status. */
}

/**
 * Parse and execute a command.
 */
int parse_command(command_t *c, int level, command_t *father)
{
	/* TODO: sanity checks */
	int res;

	if (c->op == OP_NONE) {
		/* TODO: Execute a simple command. */
		parse_simple(c->scmd, level, father);

		return 0; /* TODO: Replace with actual exit code of command. */
	}

	switch (c->op) {
	case OP_SEQUENTIAL:
		/* TODO: Execute the commands one after the other. */
		parse_command(c->cmd1, level, father);
		parse_command(c->cmd2, level, father);
		break;

	case OP_PARALLEL:
		/* TODO: Execute the commands simultaneously. */
		run_in_parallel(c->cmd1, c->cmd2, level, father);
		break;

	case OP_CONDITIONAL_NZERO:
		/* TODO: Execute the second command only if the first one
		 * returns non zero.
		 */
		res = parse_command(c->cmd1, level, father);
		if (res != 0)
			parse_command(c->cmd2, level, father);
		break;

	case OP_CONDITIONAL_ZERO:
		/* TODO: Execute the second command only if the first one
		 * returns zero.
		 */
		res = parse_command(c->cmd1, level, father);
		if (res == 0)
			parse_command(c->cmd2, level, father);
		break;

	case OP_PIPE:
		/* TODO: Redirect the output of the first command to the
		 * input of the second.
		 */
		run_on_pipe(c->cmd1, c->cmd2, level, father);
		break;

	default:
		return SHELL_EXIT;
	}

	return res; /* TODO: Replace with actual exit code of command. */
}

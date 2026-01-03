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
	char *newPath = NULL;
	char *currentPath = getenv("PWD");
	char cwd[5000];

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
        getcwd(cwd, sizeof(cwd));
        setenv("PWD", cwd, 1);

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
        getcwd(cwd, sizeof(cwd));
        setenv("PWD", cwd, 1);

	} else {
		newPath = (char *)dir->string;
		int res = syscall(80, dir->string);

		if (res < 0) {
			errno = -res;

			char *s = "No such file or directory\n";

			syscall(1, 2, s, strlen(s));

			return false;
		}

		setenv("OLDPWD", currentPath, 1);
        getcwd(cwd, sizeof(cwd));
        setenv("PWD", cwd, 1);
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
		//char *msg = "Invalid arguments";
		//fprintf(STDERR_FILENO, "%s", msg);
		return 22; //EINVAL the error for Invalid argument;
	}

	char *verb = get_word(s->verb);

	/* TODO: If builtin command, execute the command. */
	if (strcmp(verb, "cd") == 0) {
		int saved_stdout = -1;
        int saved_stderr = -1;

		if (s->out != NULL) {
            saved_stdout = dup(STDOUT_FILENO); // salvez stdout original

            int flags = O_WRONLY | O_CREAT;

            if (s->io_flags & IO_OUT_APPEND)
                flags |= O_APPEND;
            else
                flags |= O_TRUNC;

			char *out_file = get_word(s->out);
			int fd = open(out_file, flags, 0644);

			free(out_file);
            if (fd < 0) {
                if (saved_stdout != -1)
					close(saved_stdout);
                return 1;
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        }

        if (s->err != NULL) {
            saved_stderr = dup(STDERR_FILENO); // salvez stderr original

            // special case &>
            if (s->out != NULL && strcmp(s->out->string, s->err->string) == 0) {
                dup2(STDOUT_FILENO, STDERR_FILENO);
            } else {
                int flags = O_WRONLY | O_CREAT;

                if (s->io_flags & IO_ERR_APPEND)
                    flags |= O_APPEND;
                else
                    flags |= O_TRUNC;

                int fd = open(s->err->string, flags, 0644);

                if (fd < 0) {
                    if (saved_stdout != -1) {
						dup2(saved_stdout, STDOUT_FILENO);
						close(saved_stdout);
					}
                    if (saved_stderr != -1)
						close(saved_stderr);
                    return 1;
                }
                dup2(fd, STDERR_FILENO);
                close(fd);
            }
        }

		bool res;

		res = shell_cd(s->params);
		dup2(saved_stdout, STDOUT_FILENO);
        dup2(saved_stderr, STDERR_FILENO);
        close(saved_stdout);
        close(saved_stderr);
		if (res == true)
			return 0;
		return 1;

	} else if (strcmp(verb, "pwd") == 0) {
		int saved_stdout = -1;
        int saved_stderr = -1;

		if (s->out != NULL) {
            saved_stdout = dup(STDOUT_FILENO); // save original stdout

            int flags = O_WRONLY | O_CREAT;

            if (s->io_flags & IO_OUT_APPEND)
                flags |= O_APPEND;
            else
                flags |= O_TRUNC;

			char *out_file = get_word(s->out);
			int fd = open(out_file, flags, 0644);

			free(out_file);
            if (fd < 0) {
                if (saved_stdout != -1) close(saved_stdout);
                return 1;
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        }

        if (s->err != NULL) {
            saved_stderr = dup(STDERR_FILENO);

            if (s->out != NULL && strcmp(s->out->string, s->err->string) == 0) {
                dup2(STDOUT_FILENO, STDERR_FILENO);
            } else {
                int flags = O_WRONLY | O_CREAT;
                if (s->io_flags & IO_ERR_APPEND)
                    flags |= O_APPEND;
                else
                    flags |= O_TRUNC;

                int fd = open(s->err->string, flags, 0644);

                if (fd < 0) {
                    if (saved_stdout != -1) {
						dup2(saved_stdout, STDOUT_FILENO);
						close(saved_stdout);
					}
                    if (saved_stderr != -1)
						close(saved_stderr);
                    return 1;
                }
                dup2(fd, STDERR_FILENO);
                close(fd);
            }
        }

		char *path = NULL;

		path = getenv("PWD");
		syscall(1, 1, path, strlen(path));
		syscall(1, 1, "\n", 1);

		dup2(saved_stdout, STDOUT_FILENO);
        dup2(saved_stderr, STDERR_FILENO);
        close(saved_stdout);
        close(saved_stderr);

	} else if (strcmp(verb, "exit") == 0 || strcmp(verb, "quit") == 0) {
		shell_exit();

	} else if(strchr(verb, '=')){
		/* TODO: If variable assignment, execute the assignment and return
		* the exit status.
		*/
		int saved_stdout = dup(STDOUT_FILENO);
        int saved_stderr = dup(STDERR_FILENO);

        if (s->out != NULL) {
            int flags = O_WRONLY | O_CREAT;

            if (s->io_flags & IO_OUT_APPEND)
				flags |= O_APPEND;
			else
				flags |= O_TRUNC;

			char *out_file = get_word(s->out);
			int fd = open(out_file, flags, 0644);

			free(out_file);

            if (fd < 0) {
                close(saved_stdout);
				close(saved_stderr);
                fprintf(stderr, "Error opening file\n");
                return 1;
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        }

        if (s->err != NULL) {
             if (s->out != NULL && strcmp(s->out->string, s->err->string) == 0) {
                dup2(STDOUT_FILENO, STDERR_FILENO);
            } else {
                int flags = O_WRONLY | O_CREAT;

                if (s->io_flags & IO_ERR_APPEND)
					flags |= O_APPEND;
                else
					flags |= O_TRUNC;

                int fd = open(s->err->string, flags, 0644);

                if (fd >= 0) {
                    dup2(fd, STDERR_FILENO);
                    close(fd);
                }
            }
        }

		char *aux = strdup(verb);
		char *key = strtok(aux, "=");
		char *value = strtok(NULL, "=");

		setenv(key, value, 1); // setez variabila de mediu

		dup2(saved_stdout, STDOUT_FILENO);
		dup2(saved_stderr, STDERR_FILENO);
		close(saved_stdout);
		close(saved_stderr);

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

			// check the special case &> where the files for out and err are the same
			if (s->out != NULL && s->err != NULL && strcmp(s->out->string, s->err->string) == 0) {
				int flags = O_WRONLY | O_CREAT;

                if ((s->io_flags & IO_OUT_APPEND) || (s->io_flags & IO_ERR_APPEND))
                    flags |= O_APPEND;
                else
                    flags |= O_TRUNC;

				char *out_file = get_word(s->out);
				int fd = open(out_file, flags, 0644);

				free(out_file);
				dup2(fd, STDOUT_FILENO);
				dup2(fd, STDERR_FILENO);
				close(fd);

			} else {
				if (s->in != NULL) {
					char *in_file = get_word(s->in);
					int fd = open(in_file, O_RDONLY);

					free(in_file);
					if (fd < 0)
						exit(1);
					dup2(fd, STDIN_FILENO);
					close(fd);
				}

				if (s->out != NULL) {
					char *out_file = get_word(s->out);
					int flags = O_WRONLY | O_CREAT;

					if (s->io_flags & IO_OUT_APPEND)
						flags |= O_APPEND;
					else
						flags |= O_TRUNC;

					int fd = open(out_file, flags, 0644);

					free(out_file);
					if (fd < 0)
						exit(1);
					dup2(fd, STDOUT_FILENO);

					if (s->err != NULL) {
						char *err_check = get_word(s->err);
						char *out_check = get_word(s->out);

						if (strcmp(out_check, err_check) == 0) {
							 dup2(fd, STDERR_FILENO);
						}
						free(err_check);
						free(out_check);
					}
					close(fd);
				}

				if (s->err != NULL) {
					char *err_file = get_word(s->err);
					char *out_file;

					if (s->out != NULL)
						out_file = get_word(s->out);
					else
						out_file = NULL;

					if (!out_file || strcmp(out_file, err_file) != 0) {
						int flags = O_WRONLY | O_CREAT;

						if (s->io_flags & IO_ERR_APPEND)
						 	flags |= O_APPEND;
						else
							flags |= O_TRUNC;

						int fd = open(err_file, flags, 0644);

						if (fd >= 0) {
							dup2(fd, STDERR_FILENO);
							close(fd);
						}
					}
					free(err_file);
					if (out_file)
						free(out_file);
				}

			}

			// int cnt = 0;
			// word_t *param = s->params;
			// while (param != NULL) {
			// 	cnt++;
			// 	param = param->next_word;
			// }

			// char **argv = malloc((cnt + 2) * sizeof(char *));
			// argv[0] = (char *)s->verb->string;
			// param = s->params;
			// int i = 1;
			// while (param != NULL) {
			// 	argv[i] = (char *)param->string;
			// 	param = param->next_word;
			// 	i++;
			// }
			// argv[i] = NULL;
			// execvp(s->verb->string, argv);
			// fprintf(stderr, "Execution failed for '%s'\n", s->verb->string);
			// exit(127);

			int size;
            char **argv = get_argv(s, &size);

            execvp(argv[0], argv);

            fprintf(stderr, "Execution failed for '%s'\n", argv[0]);
            exit(127);

		} else {
			free(verb);
			int status;
			int res;

			res = waitpid(pid, &status, 0);
			if (res == -1) {
				errno = -res;
			}

			if (WIFEXITED(status)) {
				return WEXITSTATUS(status);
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

	return 0; /* TODO: Replace with actual exit status. */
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

	int status;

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
		waitpid(pid1, &status, 0);
		waitpid(pid2, &status, 0);
	}

	/* TODO: Replace with actual exit status. */
	if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return 0;
}

/**
 * Parse and execute a command.
 */
int parse_command(command_t *c, int level, command_t *father)
{
	/* TODO: sanity checks */
	int res = 0;

	if (c->op == OP_NONE) {
		/* TODO: Execute a simple command. */
		res = parse_simple(c->scmd, level, father);

		return res; /* TODO: Replace with actual exit code of command. */
	}

	switch (c->op) {
	case OP_SEQUENTIAL:
		/* TODO: Execute the commands one after the other. */
		parse_command(c->cmd1, level, father);
		res = parse_command(c->cmd2, level, father);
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
			res = parse_command(c->cmd2, level, father);
		break;

	case OP_CONDITIONAL_ZERO:
		/* TODO: Execute the second command only if the first one
		 * returns zero.
		 */
		res = parse_command(c->cmd1, level, father);
		if (res == 0)
			res = parse_command(c->cmd2, level, father);
		break;

	case OP_PIPE:
		/* TODO: Redirect the output of the first command to the
		 * input of the second.
		 */
		res = run_on_pipe(c->cmd1, c->cmd2, level, father);
		break;

	default:
		return SHELL_EXIT;
	}

	return res; /* TODO: Replace with actual exit code of command. */
}

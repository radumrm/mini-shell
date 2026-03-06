// SPDX-License-Identifier: BSD-3-Clause

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>

#include <fcntl.h>
#include <unistd.h>

#include "cmd.h"
#include "utils.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#define READ		0
#define WRITE		1

/**
 * Internal change-directory command.
 */
static bool shell_cd(word_t *dir)
{
	/* TODO: Execute cd. */
	if (!dir)
		return false;
	char *path = get_word(dir);

	if (chdir(path) == 0)
		return true;
	return false;
}

/**
 * Internal exit/quit command.
 */
static int shell_exit(void)
{
	/* TODO: Execute exit/quit. */
	return SHELL_EXIT; /* TODO: Replace with actual exit code. */
}

/**
 * Parse a simple command (internal, environment variable assignment,
 * external command).
 */
static int parse_simple(simple_command_t *s, int level, command_t *father)
{
	/* TODO: Sanity checks. */
	if (!s || !s->verb)
		return 0;
	char *cmd = get_word(s->verb);
	/* TODO: If builtin command, execute the command. */
	if (strcmp(cmd, "exit") == 0)
		return shell_exit();
	if (strcmp(cmd, "quit") == 0)
		return shell_exit();
	if (strcmp(cmd, "cd") == 0) {
		if (shell_cd(s->params))
			return 0;
		return 1;
	}

	/* TODO: If variable assignment, execute the assignment and return
	 * the exit status.
	 */
	if (strchr(cmd, '=') && s->params == NULL) {
		char *eq = strchr(cmd, '=');
		*eq = 0;
		setenv(cmd, eq + 1, 1);
		free(cmd);
		return 0;
	}

	/* TODO: If external command:
	 *   1. Fork new process
	 *     2c. Perform redirections in child
	 *     3c. Load executable in child
	 *   2. Wait for child
	 *   3. Return exit status
	 */
	int argc;
	char **argv = get_argv(s, &argc);

	pid_t pid = fork();

	if (pid == 0) {
		/* 2c. Perform redirections in child */
		if (s->in) {
			word_t *w = s->in;

			while (w->next_word)
				w = w->next_word;

			char *fname = get_word(w);
			int fd = open(fname, O_RDONLY);

			if (fd >= 0) {
				dup2(fd, STDIN_FILENO);
				close(fd);
			}
			free(fname);
		}
		if (s->out) {
			word_t *w = s->out;

			while (w->next_word)
				w = w->next_word;

			char *fname = get_word(w);
			int fd;

			if (s->io_flags & IO_OUT_APPEND)
				fd = open(fname, O_WRONLY | O_CREAT | O_APPEND, 0644);
			else
				fd = open(fname, O_WRONLY | O_CREAT | O_TRUNC, 0644);

			if (fd >= 0) {
				dup2(fd, STDOUT_FILENO);
				close(fd);
			}
			free(fname);
		}
		if (s->err) {
			word_t *w = s->err;

			while (w->next_word)
				w = w->next_word;

			char *fname = get_word(w);
			int fd;

			if (s->io_flags & IO_ERR_APPEND)
				fd = open(fname, O_WRONLY | O_CREAT | O_APPEND, 0644);
			else
				fd = open(fname, O_WRONLY | O_CREAT | O_TRUNC, 0644);

			if (fd >= 0) {
				dup2(fd, STDERR_FILENO);
				close(fd);
			}
			free(fname);
		}
		/* 3c. Load executable in child */
		execvp(argv[0], argv);
		exit(127);
	}

	/* 2. Wait for child */
	int status;

	waitpid(pid, &status, 0);
	for (int i = 0; i < argc; i++)
		free(argv[i]);
	free(argv);
	free(cmd);

	/* 3. Return exit status */
	if (WIFEXITED(status))
		return WEXITSTATUS(status);
	return 1;
}

/**
 * Process two commands in parallel, by creating two children.
 */
static bool run_in_parallel(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Execute cmd1 and cmd2 simultaneously. */
	pid_t p1 = fork();

	if (p1 == 0)
		exit(parse_command(cmd1, level + 1, father));

	pid_t p2 = fork();

	if (p2 == 0)
		exit(parse_command(cmd2, level + 1, father));

	waitpid(p1, NULL, 0);
	waitpid(p2, NULL, 0);
	return true; /* TODO: Replace with actual exit status. */
}

/**
 * Run commands by creating an anonymous pipe (cmd1 | cmd2).
 */
static bool run_on_pipe(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Redirect the output of cmd1 to the input of cmd2. */
	int pipefd[2];

	pipe(pipefd);
	pid_t p1 = fork();

	if (p1 == 0) {
		dup2(pipefd[WRITE], STDOUT_FILENO);
		close(pipefd[READ]);
		close(pipefd[WRITE]);
		exit(parse_command(cmd1, level + 1, father));
	}

	pid_t p2 = fork();

	if (p2 == 0) {
		dup2(pipefd[READ], STDIN_FILENO);
		close(pipefd[WRITE]);
		close(pipefd[READ]);
		exit(parse_command(cmd2, level + 1, father));
	}

	close(pipefd[READ]);
	close(pipefd[WRITE]);

	int st1, st2;

	waitpid(p1, &st1, 0);
	waitpid(p2, &st2, 0);

	if (WIFEXITED(st2)) {
		int status = WEXITSTATUS(st2);

		if (status == 0)
			return true;
		return false;
	}
	return false; /* TODO: Replace with actual exit status. */
}

/**
 * Parse and execute a command.
 */
int parse_command(command_t *c, int level, command_t *father)
{
	/* TODO: sanity checks */
	if (!c)
		return 0;

	if (c->op == OP_NONE) {
		/* TODO: Execute a simple command. */
		return parse_simple(c->scmd, level, father); /* TODO: Replace with actual exit code of command. */
	}

	switch (c->op) {
	case OP_SEQUENTIAL:
		/* TODO: Execute the commands one after the other. */
		parse_command(c->cmd1, level + 1, c);
		return parse_command(c->cmd2, level + 1, c);

	case OP_PARALLEL:
		/* TODO: Execute the commands simultaneously. */
		run_in_parallel(c->cmd1, c->cmd2, level, c);
		return 0;

	case OP_CONDITIONAL_NZERO: {
		/* TODO: Execute the second command only if the first one
		 * returns non zero.
		 */
		int status = parse_command(c->cmd1, level + 1, c);

		if (status == 0)
			return 0;
		return parse_command(c->cmd2, level + 1, c);
	}

	case OP_CONDITIONAL_ZERO: {
		/* TODO: Execute the second command only if the first one
		 * returns zero.
		 */
		int status = parse_command(c->cmd1, level + 1, c);

		if (status != 0)
			return status;
		return parse_command(c->cmd2, level + 1, c);
	}

	case OP_PIPE:
		/* TODO: Redirect the output of the first command to the
		 * input of the second.
		 */
		if (run_on_pipe(c->cmd1, c->cmd2, level, c))
			return 0;
		return 1;

	default:
		return SHELL_EXIT;
	}

	return SHELL_EXIT; /* TODO: Replace with actual exit code of command. */
}

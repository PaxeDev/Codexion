/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parsing.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:28 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/16 18:27:48 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static bool	is_valid_digits(const char *str)
{
	size_t	i;

	i = 0;
	if (str == NULL || str[i] == '\0')
		return (false);
	if (str[i] == '+')
		i++;
	if (str[i] == '\0')
		return (false);
	while (str[i] != '\0')
	{
		if (str[i] < '0' || str[i] > '9')
			return (false);
		i++;
	}
	return (true);
}

static long	parse_number(const char *str, long max_val, bool *error)
{
	size_t	i;
	long	res;
	int		digit;

	i = 0;
	res = 0;
	if (str[i] == '+')
		i++;
	while (str[i] != '\0')
	{
		digit = str[i] - '0';
		if (res > (max_val - digit) / 10)
		{
			*error = true;
			return (0);
		}
		res = res * 10 + digit;
		i++;
	}
	return (res);
}

static bool	parse_scheduler(const char *str, t_scheduler *sched)
{
	if (str != NULL)
	{
		if (strcmp(str, "fifo") == 0)
		{
			*sched = CDX_FIFO;
			return (true);
		}
		else if (strcmp(str, "edf") == 0)
		{
			*sched = CDX_EDF;
			return (true);
		}
		else
			return (false);
	}
	return (false);
}

static bool	fill_sim_values(char **argv, t_sim *sim)
{
	size_t	i;
	bool	error;

	i = 1;
	error = false;
	while (i <= 7)
	{
		if (!is_valid_digits(argv[i]))
			return (false);
		i++;
	}
	sim->num_coders = parse_number(argv[1], INT_MAX, &error);
	sim->must_compile = parse_number(argv[6], INT_MAX, &error);
	sim->time_to_burnout = parse_number(argv[2], LONG_MAX, &error);
	sim->time_to_compile = parse_number(argv[3], LONG_MAX, &error);
	sim->time_to_debug = parse_number(argv[4], LONG_MAX, &error);
	sim->time_to_refactor = parse_number(argv[5], LONG_MAX, &error);
	sim->cooldown = parse_number(argv[7], LONG_MAX, &error);
	if (error || !parse_scheduler(argv[8], &sim->scheduler))
		return (false);
	return (true);
}

bool	parse_args(int argc, char **argv, t_sim *sim)
{
	if (argc != 9)
	{
		fprintf(stderr, "Incorrect input\n");
		return (false);
	}
	if (!fill_sim_values(argv, sim))
	{
		fprintf(stderr, "Incorrect input\n");
		return (false);
	}
	if (sim->num_coders < 1 || sim->must_compile < 1
		|| sim->time_to_burnout <= 0 || sim->time_to_compile <= 0
		|| sim->time_to_debug <= 0 || sim->time_to_refactor <= 0)
	{
		fprintf(stderr, "Incorrect input\n");
		return (false);
	}
	return (true);
}

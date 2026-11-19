/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:37 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/18 14:20:15 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	clean_up(t_sim *sim)
{
	size_t	i;

	i = 0;
	while (sim->dongles && i < sim->num_coders)
	{
		if (sim->dongles[i].wait_queue.nodes != NULL)
		{
			pthread_mutex_destroy(&sim->dongles[i].mutex);
			pthread_cond_destroy(&sim->dongles[i].cond);
			free(sim->dongles[i].wait_queue.nodes);
		}
		i++;
	}
	free(sim->dongles);
	i = 0;
	while (sim->coders && i < sim->num_coders)
	{
		pthread_mutex_destroy(&sim->coders[i].state_mutex);
		i++;
	}
	free(sim->coders);
	pthread_mutex_destroy(&sim->stop_mutex);
	pthread_mutex_destroy(&sim->log_mutex);
	pthread_mutex_destroy(&sim->seq_mutex);
}

static bool	init_dongles(t_sim *sim)
{
	size_t	i;

	sim->dongles = malloc(sizeof(t_dongle) * sim->num_coders);
	if (!sim->dongles)
		return (false);
	memset(sim->dongles, 0, sizeof(t_dongle) * sim->num_coders);
	i = 0;
	while (i < sim->num_coders)
	{
		sim->dongles[i].id = i;
		sim->dongles[i].wait_queue.capacity = sim->num_coders;
		sim->dongles[i].wait_queue.nodes = malloc(sizeof(
					t_heap_node) * sim->num_coders);
		if (!sim->dongles[i].wait_queue.nodes)
			return (false);
		pthread_mutex_init(&sim->dongles[i].mutex, NULL);
		pthread_cond_init(&sim->dongles[i].cond, NULL);
		i++;
	}
	return (true);
}

static bool	init_sim(t_sim *sim)
{
	size_t	i;

	pthread_mutex_init(&sim->stop_mutex, NULL);
	pthread_mutex_init(&sim->log_mutex, NULL);
	pthread_mutex_init(&sim->seq_mutex, NULL);
	if (!init_dongles(sim))
		return (false);
	sim->coders = malloc(sizeof(t_coder) * sim->num_coders);
	if (!sim->coders)
		return (false);
	memset(sim->coders, 0, sizeof(t_coder) * sim->num_coders);
	i = 0;
	while (i < sim->num_coders)
	{
		sim->coders[i].id = i + 1;
		sim->coders[i].sim = sim;
		sim->coders[i].left_dongle = &sim->dongles[i];
		sim->coders[i].right_dongle = &sim->dongles[(i + 1) % sim->num_coders];
		pthread_mutex_init(&sim->coders[i].state_mutex, NULL);
		i++;
	}
	return (true);
}

static void	run_simulation(t_sim *sim)
{
	pthread_t	monitor;
	size_t		i;

	sim->start_time = get_time_ms();
	i = 0;
	while (i < sim->num_coders)
	{
		sim->coders[i].last_compile_start = sim->start_time;
		pthread_create(&sim->coders[i].thread, NULL,
			coder_routine, &sim->coders[i]);
		i++;
	}
	pthread_create(&monitor, NULL, monitor_routine, sim);
	i = 0;
	while (i < sim->num_coders)
	{
		pthread_join(sim->coders[i].thread, NULL);
		i++;
	}
	pthread_join(monitor, NULL);
}

int	main(int argc, char **argv)
{
	t_sim	sim;

	memset(&sim, 0, sizeof(t_sim));
	if (!parse_args(argc, argv, &sim))
		return (1);
	if (!init_sim(&sim))
	{
		clean_up(&sim);
		return (1);
	}
	run_simulation(&sim);
	clean_up(&sim);
	return (0);
}

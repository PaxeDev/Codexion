/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:37 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/23 16:07:27 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	clean_up(t_sim *sim)
{
	size_t	i;

	i = 0;
	while (sim->dongles && i < sim->num_coders)
	{
		if (sim->dongles[i].ready >= 1)
			pthread_mutex_destroy(&sim->dongles[i].mutex);
		if (sim->dongles[i].ready >= 2)
			pthread_cond_destroy(&sim->dongles[i].cond);
		free(sim->dongles[i++].wait_queue.nodes);
	}
	free(sim->dongles);
	i = 0;
	while (sim->coders && i < sim->num_coders)
	{
		if (sim->coders[i++].ready)
			pthread_mutex_destroy(&sim->coders[i - 1].state_mutex);
	}
	free(sim->coders);
	if (sim->mutexes_ready >= 1)
		pthread_mutex_destroy(&sim->stop_mutex);
	if (sim->mutexes_ready >= 2)
		pthread_mutex_destroy(&sim->log_mutex);
	if (sim->mutexes_ready >= 3)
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
		sim->dongles[i].wait_queue.nodes = malloc(
				sizeof(t_heap_node) * sim->num_coders);
		if (!sim->dongles[i].wait_queue.nodes)
			return (false);
		if (pthread_mutex_init(&sim->dongles[i].mutex, NULL) != 0)
			return (false);
		sim->dongles[i].ready = 1;
		if (pthread_cond_init(&sim->dongles[i].cond, NULL) != 0)
			return (false);
		sim->dongles[i].ready = 2;
		i++;
	}
	return (true);
}

static bool	init_coders(t_sim *sim)
{
	size_t	i;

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
		sim->coders[i].right_dongle = &sim->dongles[(i + 1)
			% sim->num_coders];
		if (pthread_mutex_init(&sim->coders[i].state_mutex, NULL) != 0)
			return (false);
		sim->coders[i].ready = 1;
		i++;
	}
	return (true);
}

static bool	run_simulation(t_sim *sim)
{
	pthread_t	monitor;
	size_t		i;
	bool		ok;

	sim->start_time = get_time_ms();
	i = 0;
	while (i < sim->num_coders)
	{
		sim->coders[i].last_compile_start = sim->start_time;
		if (pthread_create(&sim->coders[i].thread, NULL,
				coder_routine, &sim->coders[i]) != 0)
			break ;
		i++;
	}
	ok = (i == sim->num_coders
			&& pthread_create(&monitor, NULL, monitor_routine, sim) == 0);
	if (ok)
		pthread_join(monitor, NULL);
	else
		set_sim_stopped(sim);
	if (!ok)
		wake_all_dongles(sim);
	while (i > 0)
		pthread_join(sim->coders[--i].thread, NULL);
	return (ok);
}

int	main(int argc, char **argv)
{
	t_sim	sim;

	memset(&sim, 0, sizeof(t_sim));
	if (!parse_args(argc, argv, &sim))
		return (1);
	if (pthread_mutex_init(&sim.stop_mutex, NULL) == 0)
		sim.mutexes_ready = 1;
	if (sim.mutexes_ready == 1
		&& pthread_mutex_init(&sim.log_mutex, NULL) == 0)
		sim.mutexes_ready = 2;
	if (sim.mutexes_ready == 2
		&& pthread_mutex_init(&sim.seq_mutex, NULL) == 0)
		sim.mutexes_ready = 3;
	if (sim.mutexes_ready < 3 || !init_dongles(&sim)
		|| !init_coders(&sim) || !run_simulation(&sim))
	{
		clean_up(&sim);
		return (1);
	}
	clean_up(&sim);
	return (0);
}

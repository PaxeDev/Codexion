/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:33 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/18 14:21:10 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	wake_all_dongles(t_sim *sim)
{
	size_t	i;

	i = 0;
	while (i < sim->num_coders)
	{
		pthread_mutex_lock(&sim->dongles[i].mutex);
		pthread_cond_broadcast(&sim->dongles[i].cond);
		pthread_mutex_unlock(&sim->dongles[i].mutex);
		i++;
	}
}

static bool	check_coder_burnout(t_coder *coder)
{
	long	elapsed;

	pthread_mutex_lock(&coder->state_mutex);
	elapsed = get_time_ms() - coder->last_compile_start;
	pthread_mutex_unlock(&coder->state_mutex);
	if (elapsed >= coder->sim->time_to_burnout)
	{
		print_status(coder, "burned out", true);
		return (true);
	}
	return (false);
}

static bool	check_all_compiled(t_sim *sim)
{
	size_t	i;
	size_t	done;

	if (sim->must_compile == -1)
		return (false);
	i = 0;
	done = 0;
	while (i < sim->num_coders)
	{
		pthread_mutex_lock(&sim->coders[i].state_mutex);
		if (sim->coders[i].compile_count >= sim->must_compile)
			done++;
		pthread_mutex_unlock(&sim->coders[i].state_mutex);
		i++;
	}
	if (done == sim->num_coders)
	{
		set_sim_stopped(sim);
		return (true);
	}
	return (false);
}

void	*monitor_routine(void *arg)
{
	t_sim	*sim;
	size_t	i;

	sim = (t_sim *)arg;
	while (!is_sim_stopped(sim))
	{
		i = 0;
		while (i < sim->num_coders)
		{
			if (check_coder_burnout(&sim->coders[i]))
				break ;
			i++;
		}
		if (!is_sim_stopped(sim))
		{
			check_all_compiled(sim);
			usleep(500);
		}
	}
	wake_all_dongles(sim);
	return (NULL);
}

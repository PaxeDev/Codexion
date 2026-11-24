/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:22 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/23 16:06:22 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	get_time_ms(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return ((tv.tv_sec * 1000L) + (tv.tv_usec / 1000L));
}

bool	is_sim_stopped(t_sim *sim)
{
	bool	stopped;

	pthread_mutex_lock(&sim->stop_mutex);
	stopped = sim->is_stopped;
	pthread_mutex_unlock(&sim->stop_mutex);
	return (stopped);
}

void	set_sim_stopped(t_sim *sim)
{
	pthread_mutex_lock(&sim->stop_mutex);
	sim->is_stopped = true;
	pthread_mutex_unlock(&sim->stop_mutex);
}

void	precise_usleep(long duration_ms, t_sim *sim)
{
	long	start;

	start = get_time_ms();
	while (!is_sim_stopped(sim))
	{
		if ((get_time_ms() - start) >= duration_ms)
			break ;
		usleep(500);
	}
}

long	print_status(t_coder *coder, const char *status, bool is_burnout)
{
	long	timestamp;

	pthread_mutex_lock(&coder->sim->log_mutex);
	if (is_sim_stopped(coder->sim) && !is_burnout)
	{
		pthread_mutex_unlock(&coder->sim->log_mutex);
		return (-1);
	}
	timestamp = get_time_ms();
	printf("%ld %zu %s\n", timestamp - coder->sim->start_time,
		coder->id, status);
	pthread_mutex_unlock(&coder->sim->log_mutex);
	return (timestamp);
}

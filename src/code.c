/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   code.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:45 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/17 16:43:38 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	select_dongles(t_coder *coder, t_dongle **first, t_dongle **second)
{
	if (coder->left_dongle->id < coder->right_dongle->id)
	{
		*first = coder->left_dongle;
		*second = coder->right_dongle;
	}
	else
	{
		*first = coder->right_dongle;
		*second = coder->left_dongle;
	}
}

static bool	acquire_both_dongles(t_coder *coder)
{
	t_dongle	*first;
	t_dongle	*second;

	select_dongles(coder, &first, &second);
	if (!take_dongle(coder, first))
		return (false);
	if (coder->sim->num_coders == 1)
	{
		precise_usleep(coder->sim->time_to_burnout, coder->sim);
		release_dongle(first, 0);
		return (false);
	}
	if (!take_dongle(coder, second))
	{
		release_dongle(first, 0);
		return (false);
	}
	return (true);
}

static void	compile_phase(t_coder *coder)
{
	pthread_mutex_lock(&coder->state_mutex);
	coder->last_compile_start = get_time_ms();
	pthread_mutex_unlock(&coder->state_mutex);
	print_status(coder, "is compiling", false);
	precise_usleep(coder->sim->time_to_compile, coder->sim);
	pthread_mutex_lock(&coder->state_mutex);
	coder->compile_count++;
	pthread_mutex_unlock(&coder->state_mutex);
	print_status(coder, "is debugging", false);
	release_dongle(coder->left_dongle, coder->sim->cooldown);
	release_dongle(coder->right_dongle, coder->sim->cooldown);
}

static void	rest_phases(t_coder *coder)
{
	if (is_sim_stopped(coder->sim))
		return ;
	precise_usleep(coder->sim->time_to_debug, coder->sim);
	if (is_sim_stopped(coder->sim))
		return ;
	print_status(coder, "is refactoring", false);
	precise_usleep(coder->sim->time_to_refactor, coder->sim);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;

	coder = (t_coder *)arg;
	while (!is_sim_stopped(coder->sim))
	{
		if (!acquire_both_dongles(coder))
			break ;
		compile_phase(coder);
		rest_phases(coder);
	}
	return (NULL);
}

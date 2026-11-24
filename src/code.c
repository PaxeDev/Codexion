/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   code.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:45 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/24 13:26:54 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	single_coder_routine(t_coder *coder)
{
	pthread_mutex_lock(&coder->left_dongle->mutex);
	coder->left_dongle->is_taken = true;
	pthread_mutex_unlock(&coder->left_dongle->mutex);
	print_status(coder, "has taken a dongle", false);
	precise_usleep(coder->sim->time_to_burnout, coder->sim);
	release_dongle(coder->left_dongle, 0);
}

static t_heap_node	make_request_node(t_coder *coder)
{
	t_heap_node	node;

	node.coder_id = coder->id;
	pthread_mutex_lock(&coder->sim->seq_mutex);
	node.arrival_seq = coder->sim->next_seq++;
	pthread_mutex_unlock(&coder->sim->seq_mutex);
	node.priority = node.arrival_seq;
	if (coder->sim->scheduler == CDX_EDF)
	{
		pthread_mutex_lock(&coder->state_mutex);
		node.priority = coder->last_compile_start
			+ coder->sim->time_to_burnout;
		pthread_mutex_unlock(&coder->state_mutex);
	}
	node.paired_dongle = NULL;
	return (node);
}

static void	compile_phase(t_coder *coder)
{
	long	start;
	long	elapsed;

	pthread_mutex_lock(&coder->state_mutex);
	coder->last_compile_start = get_time_ms();
	pthread_mutex_unlock(&coder->state_mutex);
	print_status(coder, "has taken a dongle", false);
	print_status(coder, "has taken a dongle", false);
	start = print_status(coder, "is compiling", false);
	if (start >= 0)
	{
		pthread_mutex_lock(&coder->state_mutex);
		coder->last_compile_start = start;
		pthread_mutex_unlock(&coder->state_mutex);
	}
	elapsed = get_time_ms() - start;
	if (start >= 0 && elapsed < coder->sim->time_to_compile)
		precise_usleep(coder->sim->time_to_compile - elapsed, coder->sim);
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
	if (coder->sim->num_coders == 1)
	{
		single_coder_routine(coder);
		return (NULL);
	}
	if (coder->id % 2 == 0 && coder->sim->time_to_compile >= 10)
		precise_usleep(1, coder->sim);
	while (!is_sim_stopped(coder->sim))
	{
		if (!acquire_both_dongles(coder, make_request_node(coder)))
			break ;
		compile_phase(coder);
		rest_phases(coder);
	}
	return (NULL);
}

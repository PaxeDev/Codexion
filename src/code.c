/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   code.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:45 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/19 16:27:59 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

// static void	select_dongles(t_coder *coder,
// t_dongle **first, t_dongle **second)
// {
// 	if (coder->left_dongle->id < coder->right_dongle->id)
// 	{
// 		*first = coder->left_dongle;
// 		*second = coder->right_dongle;
// 	}
// 	else
// 	{
// 		*first = coder->right_dongle;
// 		*second = coder->left_dongle;
// 	}
// }

// static bool	acquire_both_dongles(t_coder *coder)
// {
// 	t_dongle	*first;
// 	t_dongle	*second;

// 	select_dongles(coder, &first, &second);
// 	if (!take_dongle(coder, first))
// 		return (false);
// 	if (coder->sim->num_coders == 1)
// 	{
// 		precise_usleep(coder->sim->time_to_burnout, coder->sim);
// 		release_dongle(first, 0);
// 		return (false);
// 	}
// 	if (!take_dongle(coder, second))
// 	{
// 		release_dongle(first, 0);
// 		return (false);
// 	}
// 	return (true);
// }
static void	single_coder_routine(t_coder *coder)
{
	pthread_mutex_lock(&coder->left_dongle->mutex);
	coder->left_dongle->is_taken = true;
	pthread_mutex_unlock(&coder->left_dongle->mutex);
	print_status(coder, "has taken a dongle", false);
	precise_usleep(coder->sim->time_to_burnout, coder->sim);
	release_dongle(coder->left_dongle, 0);
}

static void	compile_phase(t_coder *coder)
{
	print_status(coder, "has taken a dongle", false);
	print_status(coder, "has taken a dongle", false);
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

static t_heap_node	make_request_node(t_coder *coder)
{
	t_heap_node	node;

	node.coder_id = coder->id;
	pthread_mutex_lock(&coder->sim->seq_mutex);
	node.arrival_seq = coder->sim->next_seq++;
	pthread_mutex_unlock(&coder->sim->seq_mutex);
	if (coder->sim->scheduler == CDX_FIFO)
		node.priority = node.arrival_seq;
	else
	{
		pthread_mutex_lock(&coder->state_mutex);
		node.priority = coder->last_compile_start
			+ coder->sim->time_to_burnout;
		pthread_mutex_unlock(&coder->state_mutex);
	}
	return (node);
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
	while (!is_sim_stopped(coder->sim))
	{
		if (!acquire_both_dongles(coder, make_request_node(coder)))
			break ;
		compile_phase(coder);
		rest_phases(coder);
	}
	return (NULL);
}

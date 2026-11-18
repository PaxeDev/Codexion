/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:42 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/17 16:18:37 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	release_dongle(t_dongle *dongle, long cooldown)
{
	pthread_mutex_lock(&dongle->mutex);
	dongle->is_taken = false;
	dongle->available_at = get_time_ms() + cooldown;
	pthread_cond_broadcast(&dongle->cond);
	pthread_mutex_unlock(&dongle->mutex);
}

static t_heap_node	make_request_node(t_coder *coder, t_dongle *dongle)
{
	t_heap_node	node;

	node.coder_id = coder->id;
	node.arrival_seq = dongle->next_seq++;
	if (coder->sim->scheduler == CDX_FIFO)
		node.priority = node.arrival_seq;
	if (coder->sim->scheduler == CDX_EDF)
	{
		pthread_mutex_lock(&coder->state_mutex);
		node.priority = coder->last_compile_start
			+ coder->sim->time_to_burnout;
		pthread_mutex_unlock(&coder->state_mutex);
	}
	return (node);
}

static void	wait_dongle_turn(t_coder *coder, t_dongle *dongle)
{
	while (!is_sim_stopped(coder->sim) && (dongle->is_taken
			|| dongle->wait_queue.nodes[0].coder_id != coder->id))
		pthread_cond_wait(&dongle->cond, &dongle->mutex);
}

bool	take_dongle(t_coder *coder, t_dongle *dongle)
{
	long	wait_ms;

	if (is_sim_stopped(coder->sim))
		return (false);
	pthread_mutex_lock(&dongle->mutex);
	heap_push(&dongle->wait_queue, make_request_node(coder, dongle));
	wait_dongle_turn(coder, dongle);
	if (is_sim_stopped(coder->sim))
	{
		pthread_mutex_unlock(&dongle->mutex);
		return (false);
	}
	heap_pop(&dongle->wait_queue, NULL);
	dongle->is_taken = true;
	wait_ms = dongle->available_at - get_time_ms();
	pthread_mutex_unlock(&dongle->mutex);
	if (wait_ms > 0)
		precise_usleep(wait_ms, coder->sim);
	if (is_sim_stopped(coder->sim))
		return (false);
	print_status(coder, "has taken a dongle", false);
	return (true);
}
